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

auto callParams(const VaultRead& read) -> std::string
{
    constexpr std::string_view digits{"0123456789abcdef"};
    std::string params = R"([{"to":")" + read.call.target.address.toHex() + R"(","data":"0x)";
    for (const auto byte : read.call.calldata) {
        params += digits[byte >> 4u];
        params += digits[byte & 0x0fu];
    }
    params += R"("},{"blockHash":")" + read.block.hash.toHex() + R"(","requireCanonical":true}])";
    return params;
}

}

VaultReadSession::VaultReadSession(
    client::Client& client,
    const VaultPolicy& policy,
    VaultReadPlan plan,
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

auto VaultReadSession::readHeader(Phase next) -> Result
{
    const auto height = core::UInt256::fromDecimal(std::to_string(m_plan.front().block.number));
    return dispatch("eth_getBlockByNumber", "[\"" + height->toQuantity() + "\",false]", next);
}

auto VaultReadSession::readCall() -> Result
{
    return dispatch("eth_call", callParams(m_plan[m_index]), Phase::CallPending);
}

auto VaultReadSession::finish() -> Result
{
    const std::array replies{
        VaultReadReply{m_plan[0], m_words[0]},
        VaultReadReply{m_plan[1], m_words[1]},
        VaultReadReply{m_plan[2], m_words[2]},
        VaultReadReply{m_plan[3], m_words[3]},
        VaultReadReply{m_plan[4], m_words[4]},
        VaultReadReply{m_plan[5], m_words[5]}};
    if (m_body) {
        auto comparison =
            compareVaultRead(m_status, *m_body, m_policy, m_plan.front().block, replies);
        if (!comparison) {
            return std::unexpected{Failure{comparison.error()}};
        }
        m_phase = Phase::Complete;
        return Observation{std::move(*comparison)};
    }
    const auto observed = confirmVaultRead(m_policy, m_plan.front().block, replies);
    if (!observed) {
        return std::unexpected{Failure{observed.error()}};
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
    const auto& block = m_plan.front().block;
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
        m_words[m_index] = word->bytes();
        if (++m_index == m_words.size()) {
            return readHeader(Phase::RecheckPending);
        }
        return readCall();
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
