module;

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

module onchain.base.denim;

import onchain.core;
import onchain.evm.events;
import onchain.evm.events.rpc;
import onchain.rpc.codec;

namespace onchain::base::denim {

namespace {

namespace codec = onchain::rpc::codec;
constexpr core::Hash256 zeroHash{core::Hash256::Bytes{}};
constexpr std::uint64_t millisecondsPerSecond{1000};
constexpr std::uint64_t blockInterval{200};

auto supported(const core::UInt256& chain) -> bool
{
    return chain == core::UInt256::fromQuantity("0x2105").value() ||
        chain == core::UInt256::fromQuantity("0x14a34").value();
}

auto quantity64(std::string_view text) -> std::optional<std::uint64_t>
{
    const auto quantity = core::UInt256::fromQuantity(text);
    if (!quantity) {
        return std::nullopt;
    }
    const auto bytes = quantity->bytes();
    for (std::size_t i = 0; i < 24; ++i) {
        if (bytes[i] != 0) {
            return std::nullopt;
        }
    }
    std::uint64_t result{};
    for (std::size_t i = 24; i < bytes.size(); ++i) {
        result = (result << 8u) | bytes[i];
    }
    return result;
}

auto validTime(const TimedHeader& header) noexcept -> bool
{
    if (!header.timestampMilliseconds) {
        return true;
    }
    const auto milliseconds = *header.timestampMilliseconds;
    return milliseconds / millisecondsPerSecond == header.timestampSeconds &&
        milliseconds % blockInterval == 0;
}

}

auto decodeHeader(const core::UInt256& chain, const codec::Success& result)
    -> std::expected<TimedHeader, Failure>
{
    if (!supported(chain)) {
        return std::unexpected{Failure{Error::UnsupportedChain}};
    }
    const auto header = evm::events::rpc::decodeHeader(chain, result);
    if (!header) {
        return std::unexpected{Failure{header.error()}};
    }
    if (header->position.hash == zeroHash ||
        (header->position.number != 0 && header->parentHash == zeroHash)) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    constexpr std::array secondsKey{std::string_view{"timestamp"}};
    constexpr std::array millisecondsKey{std::string_view{"timestampMs"}};
    const auto seconds = codec::projectStrings(result, secondsKey);
    const auto milliseconds = codec::projectOptionalStrings(result, millisecondsKey);
    if (!seconds) {
        return std::unexpected{Failure{seconds.error()}};
    }
    if (!milliseconds) {
        return std::unexpected{Failure{milliseconds.error()}};
    }
    const auto whole = quantity64(seconds->front());
    if (!whole) {
        return std::unexpected{Failure{Error::InvalidTimestamp}};
    }
    std::optional<std::uint64_t> full;
    if (milliseconds->front()) {
        full = quantity64(*milliseconds->front());
        if (!full) {
            return std::unexpected{Failure{Error::InvalidTimestamp}};
        }
    }
    const TimedHeader observed{*header, *whole, full};
    if (!validTime(observed)) {
        return std::unexpected{Failure{Error::InvalidTimestamp}};
    }
    return observed;
}

auto validateAdjacent(const TimedHeader& parent, const TimedHeader& child)
    noexcept -> std::expected<void, Error>
{
    const auto& a = parent.header.position;
    const auto& b = child.header.position;
    if (!supported(a.chainId) || a.chainId != b.chainId ||
        a.hash == zeroHash || b.hash == zeroHash || a.hash == b.hash) {
        return std::unexpected{Error::InvalidIdentity};
    }
    if (b.number <= a.number || b.number - a.number != 1 ||
        child.header.parentHash != a.hash) {
        return std::unexpected{Error::NonAdjacent};
    }
    if (!validTime(parent) || !validTime(child)) {
        return std::unexpected{Error::InvalidTimestamp};
    }
    if (!parent.timestampMilliseconds || !child.timestampMilliseconds) {
        return std::unexpected{Error::MissingMilliseconds};
    }
    const auto first = *parent.timestampMilliseconds;
    const auto second = *child.timestampMilliseconds;
    if (second <= first || second - first != blockInterval) {
        return std::unexpected{Error::InvalidCadence};
    }
    return {};
}

auto subscribeHeads() -> Request
{
    return {"eth_subscribe", "[\"newHeads\"]"};
}

auto latestBlock() -> Request
{
    return {"eth_getBlockByNumber", "[\"latest\",false]"};
}

auto blockByHash(const core::Hash256& hash) -> std::expected<Request, Error>
{
    if (hash == zeroHash) {
        return std::unexpected{Error::InvalidIdentity};
    }
    return Request{"eth_getBlockByHash", "[\"" + hash.toHex() + "\",false]"};
}

namespace {

auto validHeader(const TimedHeader& header) noexcept -> bool
{
    const auto& position = header.header.position;
    return supported(position.chainId) && position.hash != zeroHash &&
        (position.number == 0 || header.header.parentHash != zeroHash);
}

auto timeSlot(std::uint64_t height) noexcept -> std::size_t
{
    return static_cast<std::size_t>(height % evm::events::maximumBlockHistory);
}

}

TimedCursor::TimedCursor(const TimedHeader& anchor, evm::events::BlockCursor cursor) noexcept
    : m_cursor{cursor}
{
    m_times[timeSlot(anchor.header.position.number)] = *anchor.timestampMilliseconds;
}

auto TimedCursor::start(const TimedHeader& anchor) noexcept
    -> std::expected<TimedCursor, StreamFailure>
{
    if (!validHeader(anchor)) {
        return std::unexpected{StreamFailure{Error::InvalidIdentity}};
    }
    if (!validTime(anchor)) {
        return std::unexpected{StreamFailure{Error::InvalidTimestamp}};
    }
    if (!anchor.timestampMilliseconds) {
        return std::unexpected{StreamFailure{Error::MissingMilliseconds}};
    }
    const auto cursor = evm::events::BlockCursor::start(anchor.header);
    if (!cursor) {
        return std::unexpected{StreamFailure{cursor.error()}};
    }
    return TimedCursor{anchor, *cursor};
}

auto TimedCursor::fail(StreamFailure error) noexcept
    -> std::expected<evm::events::Observation, StreamFailure>
{
    m_failure = error;
    return std::unexpected{error};
}

auto TimedCursor::observe(const TimedHeader& header) noexcept
    -> std::expected<evm::events::Observation, StreamFailure>
{
    if (m_failure) {
        return std::unexpected{StreamFailure{Error::RecoveryRequired}};
    }
    if (!validHeader(header)) {
        return fail(Error::InvalidIdentity);
    }
    if (!validTime(header)) {
        return fail(Error::InvalidTimestamp);
    }
    if (!header.timestampMilliseconds) {
        return fail(Error::MissingMilliseconds);
    }

    auto candidate = m_cursor;
    const auto observed = candidate.observe(header.header);
    if (!observed) {
        return fail(observed.error());
    }
    const auto slot = timeSlot(header.header.position.number);
    if (*observed == evm::events::Observation::Duplicate) {
        if (m_times[slot] != *header.timestampMilliseconds) {
            return fail(Error::ConflictingTimestamp);
        }
        return *observed;
    }
    const auto adjacency = validateAdjacent(tip(), header);
    if (!adjacency) {
        return fail(adjacency.error());
    }
    m_cursor = candidate;
    m_times[slot] = *header.timestampMilliseconds;
    return *observed;
}

auto TimedCursor::observe(const codec::Success& result)
    -> std::expected<evm::events::Observation, StreamFailure>
{
    if (m_failure) {
        return std::unexpected{StreamFailure{Error::RecoveryRequired}};
    }
    const auto decoded = decodeHeader(m_cursor.tip().position.chainId, result);
    if (!decoded) {
        return fail(decoded.error());
    }
    return observe(*decoded);
}

void TimedCursor::interrupt() noexcept
{
    if (!m_failure) {
        m_failure = StreamFailure{Error::RecoveryRequired};
    }
}

auto TimedCursor::rewind(const evm::events::BlockPosition& ancestor) noexcept
    -> std::expected<std::size_t, StreamFailure>
{
    const auto removed = m_cursor.rewind(ancestor);
    if (!removed) {
        return std::unexpected{StreamFailure{removed.error()}};
    }
    m_failure.reset();
    return *removed;
}

auto TimedCursor::tip() const noexcept -> TimedHeader
{
    const auto header = m_cursor.tip();
    const auto milliseconds = m_times[timeSlot(header.position.number)];
    return {header, milliseconds / millisecondsPerSecond, milliseconds};
}

auto TimedCursor::failure() const noexcept -> std::optional<StreamFailure>
{
    return m_failure;
}

auto decodeTransaction(const TimedHeader& block, const core::Hash256& expected,
    const codec::Success& result) -> std::expected<TimedTransaction, Failure>
{
    if (!validHeader(block) || expected == zeroHash) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    if (!validTime(block)) {
        return std::unexpected{Failure{Error::InvalidTimestamp}};
    }
    constexpr std::array keys{std::string_view{"hash"}, std::string_view{"blockHash"},
        std::string_view{"blockNumber"}, std::string_view{"transactionIndex"}};
    const auto fields = codec::projectStrings(result, keys);
    if (!fields) {
        return std::unexpected{Failure{fields.error()}};
    }
    const auto hash = core::Hash256::fromHex((*fields)[0]);
    const auto blockHash = core::Hash256::fromHex((*fields)[1]);
    const auto number = quantity64((*fields)[2]);
    const auto index = quantity64((*fields)[3]);
    if (!hash || !blockHash || !number || !index || *hash == zeroHash) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    if (*hash != expected) {
        return std::unexpected{Failure{Error::TransactionMismatch}};
    }
    if (*blockHash != block.header.position.hash || *number != block.header.position.number) {
        return std::unexpected{Failure{Error::BlockMismatch}};
    }
    return TimedTransaction{block, *hash, *index};
}

auto decodeLog(const TimedHeader& block, const codec::Success& result)
    -> std::expected<TimedLog, Failure>
{
    if (!validHeader(block)) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    if (!validTime(block)) {
        return std::unexpected{Failure{Error::InvalidTimestamp}};
    }
    const auto log = evm::events::rpc::decodeLog(block.header.position.chainId, result);
    if (!log) {
        return std::unexpected{Failure{log.error()}};
    }
    if (log->position.block != block.header.position) {
        return std::unexpected{Failure{Error::BlockMismatch}};
    }
    if (log->position.transactionHash == zeroHash) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    return TimedLog{block, *log};
}

auto decodeBlockLogs(const TimedHeader& block, const codec::Success& result)
    -> std::expected<std::vector<TimedLog>, Failure>
{
    if (!validHeader(block)) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    if (!validTime(block)) {
        return std::unexpected{Failure{Error::InvalidTimestamp}};
    }
    const auto logs = evm::events::rpc::decodeBlockLogs(block.header.position, result);
    if (!logs) {
        return std::unexpected{Failure{logs.error()}};
    }
    std::vector<TimedLog> timed;
    timed.reserve(logs->size());
    for (const auto& log : *logs) {
        if (log.transactionHash == zeroHash) {
            return std::unexpected{Failure{Error::InvalidIdentity}};
        }
        timed.push_back(TimedLog{block, {log, false}});
    }
    return timed;
}

}
