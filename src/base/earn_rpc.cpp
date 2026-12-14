module;

#include <array>
#include <chrono>
#include <cstdint>
#include <expected>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>

module onchain.base.earn.rpc;

import onchain.core;
import onchain.base.earn;
import onchain.base.finality;
import onchain.encoding.abi;
import onchain.evm.contract;
import onchain.evm.contract.erc20;
import onchain.evm.events;
import onchain.evm.events.rpc;
import onchain.rpc.client;
import onchain.rpc.codec;
import onchain.transport;

namespace onchain::base::earn::rpc {

namespace {

namespace client = onchain::rpc::client;

namespace codec = onchain::rpc::codec;

namespace events = onchain::evm::events;

auto stringResult(std::string_view json) -> std::optional<std::string_view>
{
    if (json.size() < 2 || json.front() != '"' || json.back() != '"') {
        return std::nullopt;
    }
    return json.substr(1, json.size() - 2);
}

auto callParams(const evm::contract::Call& call, const base::finality::BlockPosition& block)
    -> std::string
{
    constexpr std::string_view digits{"0123456789abcdef"};
    std::string params = R"([{"to":")" + call.target.address.toHex() + R"(","data":"0x)";
    for (const auto byte : call.calldata) {
        params += digits[byte >> 4u];
        params += digits[byte & 0x0fu];
    }
    params += R"("},{"blockHash":")" + block.hash.toHex() + R"(","requireCanonical":true}])";
    return params;
}

}

VaultReadSession::VaultReadSession(
    client::Client& client,
    const VaultPolicy& policy,
    Plan plan,
    transport::Options options)
    : m_client{client}, m_id{policy.id}, m_policy{policy}, m_plan(std::move(plan)),
      m_options(options)
{
    m_policy.id = m_id;
}

auto VaultReadSession::create(
    client::Client& client,
    const VaultPolicy& policy,
    const base::finality::BlockPosition& block,
    transport::Options options)
    -> std::expected<std::unique_ptr<VaultReadSession>, VaultReadFailure>
{
    auto plan = prepareVaultRead(policy, block);
    if (!plan) {
        return std::unexpected{plan.error()};
    }
    return std::unique_ptr<VaultReadSession>{
        new VaultReadSession{client, policy, std::move(*plan), options}};
}

auto VaultReadSession::createComparison(
    client::Client& client,
    std::uint16_t status,
    std::string_view body,
    const VaultPolicy& policy,
    const base::finality::BlockPosition& block,
    transport::Options options)
    -> std::expected<std::unique_ptr<VaultReadSession>, VaultReadFailure>
{
    auto session = create(client, policy, block, options);
    if (!session) {
        return std::unexpected{session.error()};
    }
    const auto decoded = decodeVault(status, body, policy);
    if (!decoded) {
        return std::unexpected{VaultReadFailure{decoded.error()}};
    }
    (*session)->m_body.emplace(body);
    (*session)->m_status = status;
    return session;
}

auto VaultReadSession::createPosition(
    client::Client& client,
    const core::Address& wallet,
    const VaultPolicy& policy,
    const base::finality::BlockPosition& block,
    transport::Options options)
    -> std::expected<std::unique_ptr<VaultReadSession>, VaultReadFailure>
{
    if (wallet == core::Address{core::Address::Bytes{}}) {
        return std::unexpected{VaultReadFailure{VaultReadError::InvalidPolicy}};
    }
    auto session = create(client, policy, block, options);
    if (!session) {
        return std::unexpected{session.error()};
    }
    auto call = evm::contract::erc20::balanceOf({block.chainId, policy.vault}, wallet);
    if (!call) {
        return std::unexpected{VaultReadFailure{call.error()}};
    }
    (*session)->m_wallet = wallet;
    (*session)->m_positionCall.emplace(std::move(*call));
    return session;
}

auto VaultReadSession::createPositionComparison(
    client::Client& client,
    std::uint16_t status,
    std::string_view body,
    const core::Address& wallet,
    const VaultPolicy& policy,
    const base::finality::BlockPosition& block,
    transport::Options options)
    -> std::expected<std::unique_ptr<VaultReadSession>, VaultReadFailure>
{
    auto session = createPosition(client, wallet, policy, block, options);
    if (!session) {
        return std::unexpected{session.error()};
    }
    auto reported = decodePositionObservation(status, body, wallet, policy);
    if (!reported) {
        return std::unexpected{VaultReadFailure{reported.error()}};
    }
    (*session)->m_reportedPosition.emplace(std::move(*reported));
    return session;
}

auto VaultReadSession::createQueue(
    client::Client& client,
    const VaultPolicy& policy,
    const base::finality::BlockPosition& block,
    transport::Options options)
    -> std::expected<std::unique_ptr<VaultReadSession>, VaultReadFailure>
{
    auto plan = prepareQueueRead(policy, block);
    if (!plan) {
        return std::unexpected{plan.error()};
    }
    return std::unique_ptr<VaultReadSession>{
        new VaultReadSession{client, policy, std::move(*plan), options}};
}

auto VaultReadSession::createQueueComparison(
    client::Client& client,
    std::uint16_t status,
    std::string_view body,
    const VaultPolicy& policy,
    const base::finality::BlockPosition& block,
    transport::Options options)
    -> std::expected<std::unique_ptr<VaultReadSession>, VaultReadFailure>
{
    auto session = createQueue(client, policy, block, options);
    if (!session) {
        return std::unexpected{session.error()};
    }
    const auto decoded = decodeVault(status, body, policy);
    if (!decoded) {
        return std::unexpected{VaultReadFailure{decoded.error()}};
    }
    (*session)->m_body.emplace(body);
    (*session)->m_status = status;
    return session;
}

auto VaultReadSession::dispatch(std::string_view method, std::string_view params, Phase next)
    -> Result
{
    m_phase = Phase::Failed;
    auto pending = std::make_shared<Pending>();
    static_assert(std::is_nothrow_move_constructible_v<client::Result>);
    const auto accepted =
        m_client.submit(method, params, m_options, [pending](client::Result result) noexcept {
            pending->result.emplace(std::move(result));
        });
    if (!accepted) {
        return std::unexpected{Failure{accepted.error()}};
    }
    m_pending = std::move(pending);
    m_phase = next;
    return std::nullopt;
}

auto VaultReadSession::selectedBlock() const noexcept -> const base::finality::BlockPosition&
{
    return std::visit(
        [](const auto& plan) -> const base::finality::BlockPosition& {
            return plan.front().block;
        },
        m_plan);
}

auto VaultReadSession::readCount() const noexcept -> std::size_t
{
    return std::visit(
        [](const auto& plan) {
            return plan.size();
        },
        m_plan);
}

auto VaultReadSession::readHeader(Phase next) -> Result
{
    const auto height = core::UInt256::fromDecimal(std::to_string(selectedBlock().number));
    return dispatch("eth_getBlockByNumber", "[\"" + height->toQuantity() + "\",false]", next);
}

auto VaultReadSession::readCall() -> Result
{
    const auto params = std::visit(
        [this](const auto& plan) {
            return callParams(plan[m_index].call, plan[m_index].block);
        },
        m_plan);
    return dispatch("eth_call", params, Phase::CallPending);
}

auto VaultReadSession::readPosition() -> Result
{
    return dispatch("eth_call", callParams(*m_positionCall, selectedBlock()), Phase::CallPending);
}

auto VaultReadSession::finishQueue(const QueueReadPlan& plan) -> Result
{
    const std::array replies{
        QueueReadReply{plan[0], m_words[0]},
        QueueReadReply{plan[1], m_words[1]},
        QueueReadReply{plan[2], m_words[2]},
        QueueReadReply{plan[3], m_words[3]},
        QueueReadReply{plan[4], m_words[4]},
        QueueReadReply{plan[5], m_words[5]},
        QueueReadReply{plan[6], m_words[6]}};
    if (m_body) {
        auto compared = compareQueueRead(m_status, *m_body, m_policy, selectedBlock(), replies);
        if (!compared) {
            return std::unexpected{Failure{compared.error()}};
        }
        m_phase = Phase::Complete;
        return Observation{std::move(*compared)};
    }
    const auto observed = confirmQueueRead(m_policy, selectedBlock(), replies);
    if (!observed) {
        return std::unexpected{Failure{observed.error()}};
    }
    m_phase = Phase::Complete;
    return Observation{*observed};
}

auto VaultReadSession::finish() -> Result
{
    if (const auto* queue = std::get_if<QueueReadPlan>(&m_plan)) {
        return finishQueue(*queue);
    }
    const auto& plan = std::get<VaultReadPlan>(m_plan);
    const std::array replies{
        VaultReadReply{plan[0], m_words[0]},
        VaultReadReply{plan[1], m_words[1]},
        VaultReadReply{plan[2], m_words[2]},
        VaultReadReply{plan[3], m_words[3]},
        VaultReadReply{plan[4], m_words[4]},
        VaultReadReply{plan[5], m_words[5]}};
    if (m_body) {
        auto comparison = compareVaultRead(m_status, *m_body, m_policy, selectedBlock(), replies);
        if (!comparison) {
            return std::unexpected{Failure{comparison.error()}};
        }
        m_phase = Phase::Complete;
        return Observation{std::move(*comparison)};
    }
    const auto observed = confirmVaultRead(m_policy, selectedBlock(), replies);
    if (!observed) {
        return std::unexpected{Failure{observed.error()}};
    }
    if (m_wallet) {
        const PositionChainObservation position{
            *observed, *m_wallet, *m_shares, *m_convertedAssets};
        if (m_reportedPosition) {
            const auto shares = m_reportedPosition->position.shares == position.shares
                                    ? ValueComparison::Equal
                                    : ValueComparison::Different;
            const auto assets = m_reportedPosition->position.assets == position.convertedAssets
                                    ? ValueComparison::Equal
                                    : ValueComparison::Different;
            m_phase = Phase::Complete;
            return Observation{
                PositionComparison{std::move(*m_reportedPosition), position, shares, assets}};
        }
        m_phase = Phase::Complete;
        return Observation{position};
    }
    m_phase = Phase::Complete;
    return Observation{*observed};
}

auto VaultReadSession::advance() -> Result
{
    if (m_phase == Phase::Ready) {
        return dispatch("eth_chainId", "[]", Phase::ChainPending);
    }
    if (m_phase == Phase::Complete || m_phase == Phase::Failed) {
        return std::unexpected{Failure{Error::InvalidState}};
    }
    if (!m_pending->result) {
        return std::nullopt;
    }
    const auto previous = std::exchange(m_phase, Phase::Failed);
    auto result = std::move(*m_pending->result);
    m_pending.reset();
    if (!result) {
        return std::unexpected{Failure{std::move(result.error())}};
    }
    const auto stop = m_options.cancellation.stop_requested()
                          ? std::optional{transport::Error::Cancelled}
                      : transport::Clock::now() >= m_options.deadline
                          ? std::optional{transport::Error::DeadlineExceeded}
                          : std::nullopt;
    if (stop) {
        return std::unexpected{Failure{
            client::Failure{.cause = *stop, .delivery = transport::Delivery::ReplyReceived}}};
    }
    if (auto* remote = std::get_if<codec::RemoteError>(&*result)) {
        return std::unexpected{Failure{std::move(*remote)}};
    }
    const auto& reply = std::get<codec::Success>(*result);
    const auto& block = selectedBlock();
    switch (previous) {
    case Phase::ChainPending: {
        const auto text = stringResult(reply.json);
        if (!text) {
            return std::unexpected{Failure{Error::InvalidChainReply}};
        }
        const auto chain = core::UInt256::fromQuantity(*text);
        if (!chain) {
            return std::unexpected{Failure{Error::InvalidChainReply}};
        }
        if (*chain != block.chainId) {
            return std::unexpected{Failure{Error::ChainMismatch}};
        }
        return readHeader(Phase::HeaderPending);
    }
    case Phase::HeaderPending:
    case Phase::RecheckPending: {
        const auto header = events::rpc::decodeHeader(block.chainId, reply);
        if (!header) {
            return std::unexpected{Failure{header.error()}};
        }
        if (header->position != block ||
            (previous == Phase::RecheckPending && *header != *m_header)) {
            return std::unexpected{Failure{Error::ChangedBlock}};
        }
        if (previous == Phase::HeaderPending) {
            m_header = *header;
            return readCall();
        }
        return finish();
    }
    case Phase::CallPending: {
        const auto text = stringResult(reply.json);
        if (!text) {
            return std::unexpected{Failure{Error::InvalidWord}};
        }
        const auto word = core::Hash256::fromHex(*text);
        if (!word) {
            return std::unexpected{Failure{Error::InvalidWord}};
        }
        if (m_index < readCount()) {
            m_words[m_index] = word->bytes();
            if (++m_index < readCount()) {
                return readCall();
            }
            return m_wallet ? readPosition() : readHeader(Phase::RecheckPending);
        }
        const auto amount = evm::contract::erc20::decodeAmount(word->bytes());
        if (!amount) {
            return std::unexpected{Failure{VaultReadFailure{amount.error()}}};
        }
        if (!m_shares) {
            // Share balance cannot exceed the total supply observed at the same block.
            const core::UInt256 supply{m_words[4]};
            if (!supply.checkedSubtract(*amount)) {
                return std::unexpected{Failure{Error::InconsistentPosition}};
            }
            m_shares = *amount;
            namespace abi = encoding::abi;
            const std::array<abi::Value, 1> argument{*amount};
            const auto encoded = abi::encode(argument);
            if (!encoded) {
                return std::unexpected{Failure{VaultReadFailure{encoded.error()}}};
            }
            constexpr std::array<std::uint8_t, 4> selector{0x07, 0xa2, 0xd1, 0x3a};
            auto call =
                evm::contract::bindCall({block.chainId, m_policy.vault}, selector, *encoded);
            if (!call) {
                return std::unexpected{Failure{VaultReadFailure{call.error()}}};
            }
            m_positionCall.emplace(std::move(*call));
            return readPosition();
        }
        if (*m_shares == core::UInt256{} && *amount != core::UInt256{}) {
            return std::unexpected{Failure{Error::InconsistentPosition}};
        }
        m_convertedAssets = *amount;
        return readHeader(Phase::RecheckPending);
    }
    default:
        return std::unexpected{Failure{Error::InvalidState}};
    }
}

auto VaultReadSession::phase() const noexcept -> Phase
{
    return m_phase;
}

}
