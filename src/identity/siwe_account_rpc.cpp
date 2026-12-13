module;

#include <array>
#include <charconv>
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

module onchain.identity.siwe.account.rpc;

import onchain.core;
import onchain.identity.siwe.account;
import onchain.base.finality;
import onchain.evm.events;
import onchain.evm.events.rpc;
import onchain.rpc.client;
import onchain.rpc.codec;
import onchain.transport;

namespace onchain::identity::siwe::account::rpc {

namespace {

namespace client = onchain::rpc::client;

namespace codec = onchain::rpc::codec;

namespace finality = onchain::base::finality;

namespace events = onchain::evm::events;

auto timestamp(const codec::Success& reply) -> std::expected<std::chrono::sys_seconds, Error>
{
    constexpr std::array<std::string_view, 1> keys{"timestamp"};
    const auto fields = codec::projectStrings(reply, keys);
    if (!fields || !core::UInt256::fromQuantity(fields->front())) {
        return std::unexpected{Error::InvalidTimestamp};
    }
    const auto digits = std::string_view{fields->front()}.substr(2);
    std::int64_t seconds{};
    const auto [end, ec] =
        std::from_chars(digits.data(), digits.data() + digits.size(), seconds, 16);
    if (ec != std::errc{} || end != digits.data() + digits.size() || seconds <= 0) {
        return std::unexpected{Error::InvalidTimestamp};
    }
    return std::chrono::sys_seconds{std::chrono::seconds{seconds}};
}

bool consistent(const events::BlockHeader& older, const events::BlockHeader& newer) noexcept
{
    if (older.position.number == newer.position.number) {
        return older == newer;
    }
    return older.position.number < newer.position.number &&
           (newer.position.number - older.position.number != 1 ||
            newer.parentHash == older.position.hash);
}

}

auto Evidence::observation() const noexcept -> account::Observation
{
    return {address, heads.unsafe, blockTime, "0x"};
}

ReadSession::ReadSession(
    client::Client& client,
    core::UInt256 chain,
    core::Address address,
    transport::Options options) noexcept
    : m_client{client}, m_chain{chain}, m_address{address}, m_options(options)
{
}

auto ReadSession::dispatch(std::string_view method, std::string_view params, Phase next) -> Result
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

auto ReadSession::advance() -> Result
{
    if (m_phase == Phase::Ready) {
        m_phase = Phase::Failed;
        if (m_address == core::Address{core::Address::Bytes{}}) {
            return std::unexpected{Failure{Error::InvalidAccount}};
        }
        if (m_chain != *core::UInt256::fromQuantity("0x2105") &&
            m_chain != *core::UInt256::fromQuantity("0x14a34")) {
            return std::unexpected{Failure{finality::Error::UnsupportedChain}};
        }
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
    if (previous == Phase::ChainPending) {
        const std::string_view value{reply.json};
        if (value.size() < 2 || value.front() != '"' || value.back() != '"') {
            return std::unexpected{Failure{Error::InvalidChainReply}};
        }
        const auto chain = core::UInt256::fromQuantity(value.substr(1, value.size() - 2));
        if (!chain) {
            return std::unexpected{Failure{Error::InvalidChainReply}};
        }
        if (*chain != m_chain) {
            return std::unexpected{Failure{Error::ChainMismatch}};
        }
        return dispatch("eth_getBlockByNumber", R"(["finalized",false])", Phase::FinalizedPending);
    }
    if (previous == Phase::CodePending) {
        if (reply.json != R"("0x")") {
            return std::unexpected{Failure{Error::InvalidCode}};
        }
        return dispatch("eth_getBlockByNumber", R"(["latest",false])", Phase::RecheckPending);
    }
    const auto header = events::rpc::decodeHeader(m_chain, reply);
    if (!header) {
        return std::unexpected{Failure{header.error()}};
    }
    switch (previous) {
    case Phase::FinalizedPending:
        m_heads[0] = *header;
        return dispatch("eth_getBlockByNumber", R"(["safe",false])", Phase::SafePending);
    case Phase::SafePending:
        m_heads[1] = *header;
        return dispatch("eth_getBlockByNumber", R"(["latest",false])", Phase::LatestPending);
    case Phase::LatestPending: {
        m_heads[2] = *header;
        const finality::Heads heads{header->position, m_heads[1]->position, m_heads[0]->position};
        if (const auto valid = finality::classify(heads, heads.unsafe); !valid) {
            return std::unexpected{Failure{valid.error()}};
        }
        if (!consistent(*m_heads[0], *m_heads[1]) || !consistent(*m_heads[1], *header)) {
            return std::unexpected{Failure{Error::InconsistentAncestry}};
        }
        const auto time = timestamp(reply);
        if (!time) {
            return std::unexpected{Failure{time.error()}};
        }
        m_time = *time;
        const auto params = R"([")" + m_address.toHex() + R"(",{"blockHash":")" +
                            header->position.hash.toHex() + R"(","requireCanonical":true}])";
        return dispatch("eth_getCode", params, Phase::CodePending);
    }
    case Phase::RecheckPending: {
        const auto time = timestamp(reply);
        if (!time) {
            return std::unexpected{Failure{time.error()}};
        }
        if (*header != *m_heads[2] || *time != m_time) {
            return std::unexpected{Failure{Error::ChangedHead}};
        }
        m_phase = Phase::Complete;
        return Evidence{
            m_address, {header->position, m_heads[1]->position, m_heads[0]->position}, m_time};
    }
    default:
        return std::unexpected{Failure{Error::InvalidState}};
    }
}

auto ReadSession::phase() const noexcept -> Phase
{
    return m_phase;
}

}
