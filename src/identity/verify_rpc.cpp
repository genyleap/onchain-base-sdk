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

module onchain.identity.verify.rpc;

import onchain.core;
import onchain.identity.verify;
import onchain.evm.contract;
import onchain.base.finality;
import onchain.evm.events;
import onchain.evm.events.rpc;
import onchain.rpc.client;
import onchain.rpc.codec;
import onchain.transport;

namespace onchain::identity::verify::rpc {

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

auto timestamp(const codec::Success& reply) -> std::expected<std::uint64_t, Error>
{
    constexpr std::array<std::string_view, 1> keys{"timestamp"};
    const auto fields = codec::projectStrings(reply, keys);
    if (!fields || !core::UInt256::fromQuantity(fields->front())) {
        return std::unexpected{Error::InvalidTimestamp};
    }
    const auto digits = std::string_view{fields->front()}.substr(2);
    std::uint64_t seconds{};
    const auto [end, ec] =
        std::from_chars(digits.data(), digits.data() + digits.size(), seconds, 16);
    if (ec != std::errc{} || end != digits.data() + digits.size() || seconds == 0) {
        return std::unexpected{Error::InvalidTimestamp};
    }
    return seconds;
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

auto callParams(const RegistryRead& read) -> std::string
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

RegistryReadSession::RegistryReadSession(
    client::Client& client,
    std::uint16_t status,
    std::string body,
    RegistryPolicy policy,
    base::finality::Heads heads,
    std::optional<RegistryRead> read,
    transport::Options options) noexcept
    : m_client{client}, m_status{status}, m_body(std::move(body)), m_policy{policy}, m_heads{heads},
      m_read(std::move(read)), m_options(options)
{
}

auto RegistryReadSession::create(
    client::Client& client,
    std::uint16_t status,
    std::string_view body,
    const RegistryPolicy& policy,
    const base::finality::Heads& heads,
    transport::Options options)
    -> std::expected<std::unique_ptr<RegistryReadSession>, RegistryFailure>
{
    auto read = prepareRegistryRead(status, body, policy, heads);
    if (!read) {
        return std::unexpected{read.error()};
    }
    return std::unique_ptr<RegistryReadSession>{new RegistryReadSession{
        client, status, std::string{body}, policy, heads, std::move(*read), options}};
}

auto RegistryReadSession::createCurrent(
    client::Client& client,
    std::uint16_t status,
    std::string_view body,
    const CurrentRegistryPolicy& policy,
    transport::Options options)
    -> std::expected<std::unique_ptr<RegistryReadSession>, RegistryFailure>
{
    constexpr core::Address zero{core::Address::Bytes{}};
    if (policy.registry.chainId != *core::UInt256::fromQuantity("0x14a34") ||
        policy.registry.address == zero || policy.consumer == zero || policy.wallet == zero ||
        policy.maximumBlockAgeSeconds == 0 || policy.maximumBlockAgeSeconds > 3600) {
        return std::unexpected{RegistryFailure{RegistryError::InvalidPolicy}};
    }
    const auto checked = inspectOnchainResponse(status, body, policy.response);
    if (!checked) {
        return std::unexpected{RegistryFailure{checked.error()}};
    }
    // The placeholder is internal only; no read can use it until actual headers arrive.
    const base::finality::BlockPosition unobserved{
        policy.registry.chainId, 0, core::Hash256{core::Hash256::Bytes{}}};
    const RegistryPolicy context{
        policy.response,
        policy.registry,
        policy.consumer,
        policy.wallet,
        unobserved,
        0,
        policy.maximumBlockAgeSeconds};
    return std::unique_ptr<RegistryReadSession>{new RegistryReadSession{
        client,
        status,
        std::string{body},
        context,
        {unobserved, unobserved, unobserved},
        std::nullopt,
        options}};
}

auto RegistryReadSession::dispatch(std::string_view method, std::string_view params, Phase next)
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

auto RegistryReadSession::advance(std::uint64_t nowUnixSeconds) -> Result
{
    if (m_phase == Phase::Complete || m_phase == Phase::Failed) {
        return std::unexpected{Failure{Error::InvalidState}};
    }
    if (nowUnixSeconds < m_policy.response.nowUnixSeconds) {
        m_phase = Phase::Failed;
        return std::unexpected{Failure{Error::ClockRollback}};
    }
    m_policy.response.nowUnixSeconds = nowUnixSeconds;
    const auto checked = inspectOnchainResponse(m_status, m_body, m_policy.response);
    if (!checked) {
        m_phase = Phase::Failed;
        return std::unexpected{Failure{RegistryFailure{checked.error()}}};
    }
    if (m_read && nowUnixSeconds - m_policy.blockUnixSeconds > m_policy.maximumBlockAgeSeconds) {
        m_phase = Phase::Failed;
        return std::unexpected{Failure{RegistryFailure{RegistryError::InvalidBlockTime}}};
    }
    if (m_phase == Phase::Ready) {
        return dispatch("eth_chainId", "[]", Phase::ChainPending);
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
        const auto text = stringResult(reply.json);
        const auto chain = text ? core::UInt256::fromQuantity(*text)
                                : std::expected<core::UInt256, core::HexError>{
                                      std::unexpected{core::HexError::InvalidLength}};
        if (!chain) {
            return std::unexpected{Failure{Error::InvalidChainReply}};
        }
        if (*chain != m_policy.registry.chainId) {
            return std::unexpected{Failure{Error::ChainMismatch}};
        }
        if (!m_read) {
            return dispatch(
                "eth_getBlockByNumber", R"(["finalized",false])", Phase::FinalizedPending);
        }
        return dispatch("eth_getBlockByNumber", R"(["latest",false])", Phase::HeadPending);
    }
    if (previous == Phase::CallPending) {
        const auto text = stringResult(reply.json);
        if (!text) {
            return std::unexpected{Failure{Error::InvalidResult}};
        }
        const auto word = core::Hash256::fromHex(*text);
        if (!word) {
            return std::unexpected{Failure{Error::InvalidResult}};
        }
        const auto bytes = word->bytes();
        const auto confirmed =
            confirmRegistryRead(m_status, m_body, m_policy, m_heads, {*m_read, bytes});
        if (!confirmed) {
            return std::unexpected{Failure{confirmed.error()}};
        }
        m_word = *word;
        return dispatch("eth_getBlockByNumber", R"(["latest",false])", Phase::RecheckPending);
    }
    const auto header = events::rpc::decodeHeader(m_policy.registry.chainId, reply);
    if (!header) {
        return std::unexpected{Failure{header.error()}};
    }
    if (previous == Phase::FinalizedPending) {
        m_finalized = *header;
        return dispatch("eth_getBlockByNumber", R"(["safe",false])", Phase::SafePending);
    }
    if (previous == Phase::SafePending) {
        m_safe = *header;
        return dispatch("eth_getBlockByNumber", R"(["latest",false])", Phase::HeadPending);
    }
    const auto time = timestamp(reply);
    if (!time) {
        return std::unexpected{Failure{time.error()}};
    }
    if (previous == Phase::HeadPending && !m_read) {
        if (!consistent(*m_finalized, *m_safe) || !consistent(*m_safe, *header)) {
            return std::unexpected{Failure{Error::InconsistentAncestry}};
        }
        m_heads = {header->position, m_safe->position, m_finalized->position};
        m_policy.block = header->position;
        m_policy.blockUnixSeconds = *time;
        auto read = prepareRegistryRead(m_status, m_body, m_policy, m_heads);
        if (!read) {
            return std::unexpected{Failure{read.error()}};
        }
        m_read.emplace(std::move(*read));
    }
    if (header->position != m_policy.block || *time != m_policy.blockUnixSeconds) {
        return std::unexpected{Failure{Error::ChangedHead}};
    }
    if (previous == Phase::HeadPending) {
        m_header = *header;
        return dispatch("eth_call", callParams(*m_read), Phase::CallPending);
    }
    if (previous != Phase::RecheckPending || *header != *m_header) {
        return std::unexpected{Failure{Error::ChangedHead}};
    }
    const auto bytes = m_word->bytes();
    const auto confirmed =
        confirmRegistryRead(m_status, m_body, m_policy, m_heads, {*m_read, bytes});
    if (!confirmed) {
        return std::unexpected{Failure{confirmed.error()}};
    }
    m_phase = Phase::Complete;
    return *confirmed;
}

auto RegistryReadSession::phase() const noexcept -> Phase
{
    return m_phase;
}

}
