module;

#include <array>
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <expected>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

module onchain.base.execution_review.rpc;

import onchain.core;
import onchain.base.execution_review;
import onchain.base.gas_price_oracle;
import onchain.base.gas_price_oracle.rpc;
import onchain.evm.transaction.signing;
import onchain.evm.transaction.rpc;
import onchain.rpc.client;
import onchain.rpc.codec;
import onchain.transport;

namespace onchain::base::execution_review::rpc {

namespace {

namespace client = onchain::rpc::client;
namespace codec = onchain::rpc::codec;

auto quantity(std::string_view text) -> std::optional<core::UInt256>
{
    if (text.size() < 2 || text.front() != '"' || text.back() != '"') {
        return std::nullopt;
    }
    const auto result = core::UInt256::fromQuantity(text.substr(1, text.size() - 2));
    return result ? std::optional{*result} : std::nullopt;
}

auto number(std::uint64_t value) noexcept -> core::UInt256
{
    core::UInt256::Bytes bytes{};
    for (auto it = bytes.rbegin(); it != bytes.rend(); ++it) {
        *it = static_cast<std::uint8_t>(value & 0xffu);
        value >>= 8u;
    }
    return core::UInt256{bytes};
}

auto narrow64(const core::UInt256& value) noexcept -> std::optional<std::uint64_t>
{
    const auto bytes = value.bytes();
    constexpr std::size_t width{8};
    const auto prefix = std::span{bytes}.first(bytes.size() - width);
    if (std::ranges::any_of(prefix, [](std::uint8_t byte) {
            return byte != 0;
        })) {
        return std::nullopt;
    }
    std::uint64_t result{};
    for (const auto byte : std::span{bytes}.last<width>()) {
        result = (result << 8u) | byte;
    }
    return result;
}

std::string accountParams(const core::Address& sender, const core::Hash256& hash)
{
    return "[\"" + sender.toHex() + R"(",{"blockHash":")" + hash.toHex() + R"(","requireCanonical":true}])";
}

bool sameOracle(const oracle::rpc::Observation& observed, const oracle::PreparedCall& expected,
    const signing::BlockObservation& block)
{
    return expected && observed.profile == oracle::Profile::Isthmus &&
           observed.call.target.chainId == expected->target.chainId &&
           observed.call.target.address == expected->target.address &&
           std::ranges::equal(observed.call.calldata, expected->calldata) &&
           observed.block.hash == block.hash && observed.block.number == number(block.number);
}

}

AccountReadSession::AccountReadSession(client::Client& client, signing::BlockObservation block,
    core::Address sender, transport::Options options) noexcept
    : m_client{client}, m_block{block}, m_sender{sender}, m_options{options}
{
}

auto AccountReadSession::create(client::Client& client, signing::BlockObservation block, core::Address sender,
    transport::Options options) -> std::expected<std::unique_ptr<AccountReadSession>, Error>
{
    if ((block.chainId != number(8453) && block.chainId != number(84532)) ||
        block.hash == core::Hash256{core::Hash256::Bytes{}} ||
        sender == core::Address{core::Address::Bytes{}}) {
        return std::unexpected{Error::InvalidIdentity};
    }
    return std::unique_ptr<AccountReadSession>{new AccountReadSession{client, block, sender, options}};
}

auto AccountReadSession::dispatch(std::string_view method, std::string_view params,
    Phase next) -> std::expected<std::optional<AccountObservation>, ReadFailure>
{
    m_phase = Phase::Failed;
    auto pending = std::make_shared<Pending>();
    static_assert(std::is_nothrow_move_constructible_v<client::Result>);
    const auto accepted =
        m_client.submit(method, params, m_options, [pending](client::Result result) noexcept {
            pending->result.emplace(std::move(result));
        });
    if (!accepted) {
        return std::unexpected{ReadFailure{accepted.error()}};
    }
    m_pending = std::move(pending);
    m_phase = next;
    return std::nullopt;
}

auto AccountReadSession::advance() -> std::expected<std::optional<AccountObservation>, ReadFailure>
{
    if (m_phase == Phase::Ready) {
        return dispatch("eth_chainId", "[]", Phase::ChainPending);
    }
    if (m_phase == Phase::Complete || m_phase == Phase::Failed) {
        return std::unexpected{ReadFailure{Error::InvalidState}};
    }
    if (!m_pending->result) {
        return std::nullopt;
    }
    const auto previous = std::exchange(m_phase, Phase::Failed);
    auto result = std::move(*m_pending->result);
    m_pending.reset();
    if (!result) {
        return std::unexpected{ReadFailure{std::move(result.error())}};
    }
    const auto stop = m_options.cancellation.stop_requested() ? std::optional{transport::Error::Cancelled}
                      : transport::Clock::now() >= m_options.deadline
                          ? std::optional{transport::Error::DeadlineExceeded}
                          : std::nullopt;
    if (stop) {
        return std::unexpected{
            ReadFailure{client::Failure{.cause = *stop, .delivery = transport::Delivery::ReplyReceived}}};
    }
    if (auto* remote = std::get_if<codec::RemoteError>(&*result)) {
        return std::unexpected{ReadFailure{std::move(*remote)}};
    }
    const auto& success = std::get<codec::Success>(*result);
    switch (previous) {
    case Phase::ChainPending: {
        const auto chain = quantity(success.json);
        if (!chain || *chain != m_block.chainId) {
            return std::unexpected{ReadFailure{Error::InvalidIdentity}};
        }
        return dispatch("eth_getBalance", accountParams(m_sender, m_block.hash), Phase::BalancePending);
    }
    case Phase::BalancePending: {
        const auto balance = quantity(success.json);
        if (!balance) {
            return std::unexpected{ReadFailure{Error::InvalidReply}};
        }
        m_balance = *balance;
        return dispatch("eth_getTransactionCount", accountParams(m_sender, m_block.hash), Phase::NoncePending);
    }
    case Phase::NoncePending: {
        const auto value = quantity(success.json);
        const auto nonce = value ? narrow64(*value) : std::nullopt;
        if (!nonce) {
            return std::unexpected{ReadFailure{Error::InvalidReply}};
        }
        m_nonce = *nonce;
        return dispatch("eth_getBlockByNumber", "[\"" + number(m_block.number).toQuantity() + "\",false]",
            Phase::HeaderPending);
    }
    case Phase::HeaderPending: {
        constexpr std::array keys{std::string_view{"number"}, std::string_view{"hash"},
            std::string_view{"timestamp"}, std::string_view{"baseFeePerGas"}};
        const auto fields = codec::projectStrings(success, keys);
        if (!fields) {
            return std::unexpected{ReadFailure{fields.error()}};
        }
        const auto height = core::UInt256::fromQuantity((*fields)[0]);
        const auto hash = core::Hash256::fromHex((*fields)[1]);
        const auto timestamp = core::UInt256::fromQuantity((*fields)[2]);
        const auto seconds = timestamp ? narrow64(*timestamp) : std::nullopt;
        const auto fee = core::UInt256::fromQuantity((*fields)[3]);
        if (!height || !hash || !seconds || !fee) {
            return std::unexpected{ReadFailure{Error::InvalidReply}};
        }
        if (*height != number(m_block.number) || *hash != m_block.hash) {
            return std::unexpected{ReadFailure{Error::NoncanonicalBlock}};
        }
        m_phase = Phase::Complete;
        return AccountObservation{m_block, m_sender, m_nonce, m_balance, *seconds, *fee};
    }
    default:
        return std::unexpected{ReadFailure{Error::InvalidState}};
    }
}

auto AccountReadSession::phase() const noexcept -> Phase
{
    return m_phase;
}

auto capture(const Terms& terms, const txrpc::SimulationResult& simulated, const AccountObservation& account,
    const oracle::rpc::Observation& l1, const oracle::rpc::Observation& operatorFee,
    const SupplementalEvidence& supplemental, std::uint64_t now) -> std::expected<Review, CaptureFailure>
{
    const auto prepared = simulated.evidence.prepared();
    const auto block = simulated.evidence.block();
    if (block != account.block || block != supplemental.simulation.block() ||
        !prepared.sameCapture(supplemental.simulation.prepared()) ||
        prepared.expectedSigner() != terms.sender || account.sender != terms.sender ||
        account.nonce != terms.nonce || block.chainId != terms.call.target.chainId ||
        supplemental.effects.size() > maximumAssetLimits || supplemental.estimatedGas == 0 ||
        supplemental.estimatedGas > terms.gasLimit) {
        return std::unexpected{CaptureFailure{Error::EvidenceMismatch}};
    }
    auto preimage = prepared.preimage();
    const auto l1Call = oracle::getL1Fee(block.chainId, oracle::Profile::Isthmus, preimage);
    if (!l1Call) {
        return std::unexpected{CaptureFailure{l1Call.error()}};
    }
    const auto operatorCall =
        oracle::getOperatorFee(block.chainId, oracle::Profile::Isthmus, number(supplemental.estimatedGas));
    if (!operatorCall) {
        return std::unexpected{CaptureFailure{operatorCall.error()}};
    }
    if (!sameOracle(l1, l1Call, block) || !sameOracle(operatorFee, operatorCall, block)) {
        return std::unexpected{CaptureFailure{Error::EvidenceMismatch}};
    }
    // Cap the priority fee by the remaining fee headroom before adding.
    const auto headroom = terms.maxFeePerGas.checkedSubtract(account.baseFeePerGas);
    if (!headroom) {
        return std::unexpected{CaptureFailure{Error::FeeBudgetExceeded}};
    }
    const auto tip =
        headroom->checkedSubtract(terms.maxPriorityFeePerGas) ? terms.maxPriorityFeePerGas : *headroom;
    const auto effective = account.baseFeePerGas.checkedAdd(tip);
    if (!effective) {
        return std::unexpected{CaptureFailure{Error::FeeBudgetExceeded}};
    }
    const Observation observation{block.chainId, block.hash, block.number, account.timestampSeconds,
        account.sender, account.nonce, std::move(preimage), SimulationOutcome::Succeeded,
        supplemental.estimatedGas, *effective, l1.fee, operatorFee.fee, account.balanceWei,
        {supplemental.effects.begin(), supplemental.effects.end()}};
    auto review = Review::capture(terms, observation, now);
    if (!review) {
        return std::unexpected{CaptureFailure{review.error()}};
    }
    return *review;
}

}
