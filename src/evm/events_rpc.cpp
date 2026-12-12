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
#include <system_error>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

module onchain.evm.events.rpc;

import onchain.core;
import onchain.evm.events;
import onchain.rpc.client;
import onchain.rpc.codec;
import onchain.transport;

namespace onchain::evm::events::rpc {

namespace {

namespace codec = onchain::rpc::codec;
namespace client = onchain::rpc::client;

using core::Hash256;
using core::UInt256;

constexpr std::array headerFields{
    std::string_view{"number"},
    std::string_view{"hash"},
    std::string_view{"parentHash"}};

constexpr std::array logFields{
    codec::ProjectionField{"blockNumber", codec::ProjectionKind::String},
    codec::ProjectionField{"blockHash", codec::ProjectionKind::String},
    codec::ProjectionField{"transactionHash", codec::ProjectionKind::String},
    codec::ProjectionField{"logIndex", codec::ProjectionKind::String},
    codec::ProjectionField{"removed", codec::ProjectionKind::Boolean}};

// The event position stores uint64 quantities, so reject overflow without narrowing.
[[nodiscard]] auto quantity64(std::string_view text) noexcept -> std::optional<std::uint64_t>
{
    if (!text.starts_with("0x")) {
        return std::nullopt;
    }
    text.remove_prefix(2);
    if (text.empty() || text.size() > 16 || (text.size() > 1 && text.front() == '0')) {
        return std::nullopt;
    }
    std::uint64_t value{};
    const auto* last = text.data() + text.size();
    const auto [end, error] = std::from_chars(text.data(), last, value, 16);
    if (error != std::errc{} || end != last) {
        return std::nullopt;
    }
    return value;
}

// Only called with rows produced by the fixed, exact-type projection above.
[[nodiscard]] auto parseLog(const UInt256& chain, const codec::ProjectedRow& row)
    -> std::expected<LogObservation, Failure>
{
    const auto number = quantity64(std::get<std::string>(row[0]));
    const auto block = Hash256::fromHex(std::get<std::string>(row[1]));
    const auto transaction = Hash256::fromHex(std::get<std::string>(row[2]));
    const auto index = quantity64(std::get<std::string>(row[3]));
    if (!number || !block || !transaction || !index) {
        return std::unexpected{Failure{Error::InvalidLog}};
    }
    return LogObservation{
        .position = LogPosition{BlockPosition{chain, *number, *block}, *transaction, *index},
        .removed = std::get<bool>(row[4])};
}

}

auto decodeHeader(const UInt256& chain, const codec::Success& result)
    -> std::expected<BlockHeader, Failure>
{
    if (chain == UInt256{}) {
        return std::unexpected{Failure{Error::InvalidChain}};
    }
    const auto fields = codec::projectStrings(result, headerFields);
    if (!fields) {
        return std::unexpected{Failure{fields.error()}};
    }
    const auto number = quantity64((*fields)[0]);
    const auto hash = Hash256::fromHex((*fields)[1]);
    const auto parent = Hash256::fromHex((*fields)[2]);
    if (!number || !hash || !parent) {
        return std::unexpected{Failure{Error::InvalidHeader}};
    }
    return BlockHeader{BlockPosition{chain, *number, *hash}, *parent};
}

auto decodeLog(const UInt256& chain, const codec::Success& result)
    -> std::expected<LogObservation, Failure>
{
    if (chain == UInt256{}) {
        return std::unexpected{Failure{Error::InvalidChain}};
    }
    const auto row = codec::projectFields(result, logFields);
    if (!row) {
        return std::unexpected{Failure{row.error()}};
    }
    return parseLog(chain, *row);
}

auto decodeBlockLogs(const BlockPosition& block, const codec::Success& result)
    -> std::expected<std::vector<LogPosition>, Failure>
{
    if (block.chainId == UInt256{}) {
        return std::unexpected{Failure{Error::InvalidChain}};
    }
    const auto rows = codec::projectRows(result, logFields);
    if (!rows) {
        return std::unexpected{Failure{rows.error()}};
    }
    if (rows->size() > maximumLogsPerBlock) {
        return std::unexpected{Failure{Error::LogLimit}};
    }
    std::vector<LogPosition> logs;
    logs.reserve(rows->size());
    for (const auto& row : *rows) {
        const auto log = parseLog(block.chainId, row);
        if (!log) {
            return std::unexpected{log.error()};
        }
        if (log->removed) {
            return std::unexpected{Failure{Error::RemovedLog}};
        }
        if (log->position.block != block) {
            return std::unexpected{Failure{Error::BlockMismatch}};
        }
        if (!logs.empty() && log->position.logIndex <= logs.back().logIndex) {
            return std::unexpected{Failure{Error::LogOrder}};
        }
        logs.push_back(log->position);
    }
    return logs;
}

BlockReadSession::BlockReadSession(
    client::Client& client,
    const core::UInt256& chain,
    const core::Hash256& blockHash,
    transport::Options options) noexcept
    : m_client{client}, m_chain{chain}, m_blockHash{blockHash}, m_options{options}
{
}

auto BlockReadSession::dispatch(std::string_view method, std::string_view params, ReadPhase next)
    -> std::expected<void, ReadFailure>
{
    m_phase = ReadPhase::Failed;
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
    return {};
}

auto BlockReadSession::advance() -> std::expected<std::optional<BlockBatch>, ReadFailure>
{
    const auto send = [this](std::string_view method, std::string_view params, ReadPhase next)
        -> std::expected<std::optional<BlockBatch>, ReadFailure> {
        if (const auto accepted = dispatch(method, params, next); !accepted) {
            return std::unexpected{accepted.error()};
        }
        return std::nullopt;
    };
    if (m_phase == ReadPhase::Ready) {
        if (m_chain == core::UInt256{}) {
            m_phase = ReadPhase::Failed;
            return std::unexpected{ReadFailure{Failure{Error::InvalidChain}}};
        }
        return send("eth_chainId", "[]", ReadPhase::ChainPending);
    }
    if (m_phase == ReadPhase::Complete || m_phase == ReadPhase::Failed) {
        return std::unexpected{ReadFailure{ReadError::InvalidState}};
    }
    if (!m_pending->result) {
        return std::nullopt;
    }
    const auto previous = std::exchange(m_phase, ReadPhase::Failed);
    auto result = std::move(*m_pending->result);
    m_pending.reset();
    if (!result) {
        return std::unexpected{ReadFailure{std::move(result.error())}};
    }
    const auto controls = [this]() -> std::optional<ReadFailure> {
        const auto cause = m_options.cancellation.stop_requested()
                               ? std::optional{transport::Error::Cancelled}
                           : transport::Clock::now() >= m_options.deadline
                               ? std::optional{transport::Error::DeadlineExceeded}
                               : std::nullopt;
        if (!cause) {
            return std::nullopt;
        }
        return ReadFailure{
            client::Failure{.cause = *cause, .delivery = transport::Delivery::ReplyReceived}};
    };
    if (const auto stopped = controls()) {
        return std::unexpected{*stopped};
    }
    if (auto* remote = std::get_if<codec::RemoteError>(&*result)) {
        return std::unexpected{ReadFailure{std::move(*remote)}};
    }
    const auto& success = std::get<codec::Success>(*result);
    switch (previous) {
    case ReadPhase::ChainPending: {
        // Client already decoded and normalized this correlated JSON scalar.
        const std::string_view json{success.json};
        if (json.size() < 2 || json.front() != '"' || json.back() != '"') {
            return std::unexpected{ReadFailure{ReadError::InvalidChainReply}};
        }
        const auto chain = core::UInt256::fromQuantity(json.substr(1, json.size() - 2));
        if (!chain) {
            return std::unexpected{ReadFailure{ReadError::InvalidChainReply}};
        }
        if (*chain != m_chain) {
            return std::unexpected{ReadFailure{ReadError::ChainMismatch}};
        }
        return send(
            "eth_getBlockByHash",
            "[\"" + m_blockHash.toHex() + "\",false]",
            ReadPhase::HeaderPending);
    }
    case ReadPhase::HeaderPending: {
        const auto header = decodeHeader(m_chain, success);
        if (!header) {
            return std::unexpected{ReadFailure{header.error()}};
        }
        if (header->position.hash != m_blockHash) {
            return std::unexpected{ReadFailure{ReadError::UnexpectedHeader}};
        }
        m_header = *header;
        return send(
            "eth_getLogs",
            "[{\"blockHash\":\"" + m_blockHash.toHex() + "\"}]",
            ReadPhase::LogsPending);
    }
    case ReadPhase::LogsPending: {
        auto logs = decodeBlockLogs(m_header->position, success);
        if (!logs) {
            return std::unexpected{ReadFailure{logs.error()}};
        }
        m_logs = std::move(*logs);
        std::array<char, 16> digits{};
        const auto converted = std::to_chars(
            digits.data(), digits.data() + digits.size(), m_header->position.number, 16);
        // A uint64 in base 16 has at most 16 digits.
        if (converted.ec != std::errc{}) {
            return std::unexpected{ReadFailure{ReadError::InvalidState}};
        }
        std::string params{"[\"0x"};
        params.append(digits.data(), converted.ptr);
        params += "\",false]";
        return send("eth_getBlockByNumber", params, ReadPhase::CanonicalPending);
    }
    case ReadPhase::CanonicalPending: {
        const auto header = decodeHeader(m_chain, success);
        if (!header) {
            return std::unexpected{ReadFailure{header.error()}};
        }
        if (*header != *m_header) {
            return std::unexpected{ReadFailure{ReadError::NoncanonicalBlock}};
        }
        if (const auto stopped = controls()) {
            return std::unexpected{*stopped};
        }
        m_phase = ReadPhase::Complete;
        return BlockBatch{*m_header, std::move(m_logs)};
    }
    case ReadPhase::Ready:
    case ReadPhase::Complete:
    case ReadPhase::Failed:
        return std::unexpected{ReadFailure{ReadError::InvalidState}};
    }
    return std::unexpected{ReadFailure{ReadError::InvalidState}};
}

ReadPhase BlockReadSession::phase() const noexcept
{
    return m_phase;
}

}
