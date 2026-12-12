module;

#include <array>
#include <charconv>
#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <variant>
#include <vector>

module onchain.evm.events.rpc;

import onchain.core;
import onchain.evm.events;
import onchain.rpc.codec;

namespace onchain::evm::events::rpc {

namespace {

namespace codec = onchain::rpc::codec;

using core::Hash256;
using core::UInt256;

constexpr std::array headerFields{
    std::string_view{"number"}, std::string_view{"hash"}, std::string_view{"parentHash"}};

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

}
