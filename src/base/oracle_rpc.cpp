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

module onchain.base.gas_price_oracle.rpc;

import onchain.core;
import onchain.evm.contract;
import onchain.base.gas_price_oracle;
import onchain.rpc.client;
import onchain.rpc.codec;
import onchain.transport;

namespace onchain::base::gas_price_oracle::rpc {

namespace {

namespace client = onchain::rpc::client;
namespace codec = onchain::rpc::codec;

auto stringResult(std::string_view json) -> std::optional<std::string_view>
{
    if (json.size() < 2 || json.front() != '"' || json.back() != '"') {
        return std::nullopt;
    }
    return json.substr(1, json.size() - 2);
}

auto callParams(const evm::contract::Call& call, const Block& block) -> std::string
{
    constexpr std::string_view digits{"0123456789abcdef"};
    std::string params = R"([{"to":")" + call.target.address.toHex() + R"(","data":"0x)";
    for (const auto byte : call.calldata) {
        params.push_back(digits[byte >> 4u]);
        params.push_back(digits[byte & 0x0fu]);
    }
    params += R"("},{"blockHash":")" + block.hash.toHex() + R"(","requireCanonical":true}])";
    return params;
}

}

ReadSession::ReadSession(
    client::Client& client, evm::contract::Call call, Profile profile, Block block,
    transport::Options options) noexcept
    : m_client{client}, m_call{std::move(call)}, m_profile{profile},
      m_block{block}, m_options{options}
{
}

auto ReadSession::create(
    client::Client& client, const core::UInt256& chain, Profile profile, Block block,
    const Query& query, transport::Options options)
    -> std::expected<std::unique_ptr<ReadSession>, gas_price_oracle::Failure>
{
    const auto prepare = [&](const auto& request) -> PreparedCall {
        using T = std::decay_t<decltype(request)>;
        if constexpr (std::is_same_v<T, L1Fee>) {
            return getL1Fee(chain, profile, request.unsignedTransaction);
        } else if constexpr (std::is_same_v<T, L1UpperBound>) {
            return getL1FeeUpperBound(chain, profile, request.unsignedSize);
        } else {
            return getOperatorFee(chain, profile, request.gas);
        }
    };
    auto call = std::visit(prepare, query);
    if (!call) {
        return std::unexpected{call.error()};
    }
    return std::unique_ptr<ReadSession>{
        new ReadSession{client, std::move(*call), profile, block, options}};
}

auto ReadSession::dispatch(std::string_view method, std::string_view params, Phase next)
    -> std::expected<std::optional<Observation>, ReadFailure>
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

auto ReadSession::advance() -> std::expected<std::optional<Observation>, ReadFailure>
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
    const auto stop = m_options.cancellation.stop_requested()
                          ? std::optional{transport::Error::Cancelled}
                          : transport::Clock::now() >= m_options.deadline
                                ? std::optional{transport::Error::DeadlineExceeded}
                                : std::nullopt;
    if (stop) {
        return std::unexpected{ReadFailure{client::Failure{
            .cause = *stop, .delivery = transport::Delivery::ReplyReceived}}};
    }
    if (auto* remote = std::get_if<codec::RemoteError>(&*result)) {
        return std::unexpected{ReadFailure{std::move(*remote)}};
    }
    const auto& success = std::get<codec::Success>(*result);
    switch (previous) {
    case Phase::ChainPending: {
        const auto text = stringResult(success.json);
        if (!text) {
            return std::unexpected{ReadFailure{Error::InvalidChainReply}};
        }
        const auto chain = core::UInt256::fromQuantity(*text);
        if (!chain) {
            return std::unexpected{ReadFailure{Error::InvalidChainReply}};
        }
        if (*chain != m_call.target.chainId) {
            return std::unexpected{ReadFailure{Error::ChainMismatch}};
        }
        return dispatch("eth_call", callParams(m_call, m_block), Phase::CallPending);
    }
    case Phase::CallPending: {
        const auto text = stringResult(success.json);
        if (!text) {
            return std::unexpected{ReadFailure{Error::InvalidFeeReply}};
        }
        // A single canonical uint256 word has the same wire width as Hash256.
        const auto word = core::Hash256::fromHex(*text);
        if (!word) {
            return std::unexpected{ReadFailure{Error::InvalidFeeReply}};
        }
        const auto fee = decodeFee(word->bytes());
        if (!fee) {
            return std::unexpected{ReadFailure{Error::InvalidFeeReply}};
        }
        m_fee = *fee;
        return dispatch("eth_getBlockByNumber",
                        "[\"" + m_block.number.toQuantity() + "\",false]", Phase::HeaderPending);
    }
    case Phase::HeaderPending: {
        constexpr std::array fields{std::string_view{"number"}, std::string_view{"hash"}};
        const auto projected = codec::projectStrings(success, fields);
        if (!projected) {
            return std::unexpected{ReadFailure{projected.error()}};
        }
        const auto number = core::UInt256::fromQuantity((*projected)[0]);
        const auto hash = core::Hash256::fromHex((*projected)[1]);
        if (!number || !hash) {
            return std::unexpected{ReadFailure{Error::InvalidHeader}};
        }
        if (*number != m_block.number || *hash != m_block.hash) {
            return std::unexpected{ReadFailure{Error::NoncanonicalBlock}};
        }
        m_phase = Phase::Complete;
        return Observation{std::move(m_call), m_profile, m_block, m_fee};
    }
    default:
        return std::unexpected{ReadFailure{Error::InvalidState}};
    }
}

auto ReadSession::phase() const noexcept -> Phase
{
    return m_phase;
}

}
