#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <limits>
#include <optional>
#include <string_view>

import onchain.core;
import onchain.evm.events;

namespace {

using onchain::core::Hash256;
using onchain::core::UInt256;
using onchain::evm::events::BlockCursor;
using onchain::evm::events::BlockHeader;
using onchain::evm::events::CursorError;
using onchain::evm::events::LogPosition;
using onchain::evm::events::maximumBlockHistory;
using onchain::evm::events::Observation;

auto hash(std::uint64_t value) noexcept -> Hash256
{
    Hash256::Bytes bytes{};
    for (std::size_t index{}; index < 8; ++index) {
        bytes[bytes.size() - 1 - index] = static_cast<std::uint8_t>(value);
        value >>= 8;
    }
    return Hash256{bytes};
}

auto chain(std::uint8_t value) noexcept -> UInt256
{
    UInt256::Bytes bytes{};
    bytes.back() = value;
    return UInt256{bytes};
}

auto header(
    std::uint64_t height,
    std::uint64_t identity,
    std::uint64_t parent,
    std::uint8_t chainId = 1) noexcept -> BlockHeader
{
    return {{chain(chainId), height, hash(identity)}, hash(parent)};
}

template <typename T>
bool failed(const std::expected<T, CursorError>& result, CursorError cause)
{
    return !result && result.error() == cause;
}

int continuity()
{
    const auto anchor = header(10, 100, 99);
    if (!failed(BlockCursor::start(header(10, 100, 99, 0)), CursorError::InvalidChain)) {
        return 1;
    }
    auto cursor = BlockCursor::start(anchor);
    if (!cursor || cursor->tip() != anchor || cursor->oldest() != anchor.position ||
        cursor->size() != 1 || cursor->failure() ||
        cursor->observe(anchor) != Observation::Duplicate) {
        return 2;
    }
    const auto next = header(11, 101, 100);
    if (cursor->observe(next) != Observation::Advanced ||
        cursor->observe(anchor) != Observation::Duplicate || cursor->tip() != next ||
        cursor->size() != 2) {
        return 3;
    }
    if (!failed(cursor->observe(header(13, 103, 102)), CursorError::Gap) ||
        cursor->failure() != CursorError::Gap ||
        !failed(cursor->observe(header(12, 102, 101)), CursorError::RecoveryRequired) ||
        cursor->tip() != next) {
        return 4;
    }
    if (!failed(cursor->rewind(header(11, 101, 100, 2).position), CursorError::ChainMismatch) ||
        !failed(cursor->rewind(header(11, 999, 100).position), CursorError::HistoryUnavailable) ||
        cursor->failure() != CursorError::Gap || cursor->rewind(next.position) != std::size_t{0} ||
        cursor->failure()) {
        return 5;
    }
    const auto third = header(12, 102, 101);
    if (cursor->observe(third) != Observation::Advanced ||
        !failed(cursor->observe(header(12, 202, 101)), CursorError::Fork) ||
        cursor->tip() != third || cursor->rewind(next.position) != std::size_t{1}) {
        return 6;
    }
    const auto replacement = header(12, 202, 101);
    if (cursor->observe(replacement) != Observation::Advanced ||
        !failed(cursor->observe(header(13, 203, 102)), CursorError::Fork) ||
        cursor->tip() != replacement || cursor->rewind(replacement.position) != std::size_t{0}) {
        return 7;
    }
    if (!failed(cursor->observe(header(12, 202, 777)), CursorError::ConflictingHeader) ||
        cursor->rewind(replacement.position) != std::size_t{0} ||
        !failed(cursor->observe(header(13, 202, 202)), CursorError::ConflictingHeader) ||
        cursor->rewind(replacement.position) != std::size_t{0} ||
        !failed(cursor->observe(header(13, 203, 202, 2)), CursorError::ChainMismatch)) {
        return 8;
    }
    if (cursor->tip() != replacement || cursor->size() != 3 ||
        cursor->failure() != CursorError::ChainMismatch) {
        return 9;
    }
    const LogPosition log{replacement.position, hash(300), 2};
    if (log != LogPosition{replacement.position, hash(300), 2} ||
        log == LogPosition{third.position, hash(300), 2} ||
        log == LogPosition{replacement.position, hash(301), 2} ||
        log == LogPosition{replacement.position, hash(300), 3}) {
        return 10;
    }
    return 0;
}

int history()
{
    auto cursor = BlockCursor::start(header(0, 1, 0));
    if (!cursor) {
        return 20;
    }
    for (std::uint64_t height{1}; height <= maximumBlockHistory + 5; ++height) {
        if (cursor->observe(header(height, height + 1, height)) != Observation::Advanced) {
            return 21;
        }
    }
    constexpr auto newest = static_cast<std::uint64_t>(maximumBlockHistory + 5);
    constexpr auto oldest = newest - maximumBlockHistory + 1;
    if (cursor->size() != maximumBlockHistory ||
        cursor->oldest() != header(oldest, oldest + 1, oldest).position ||
        cursor->tip() != header(newest, newest + 1, newest)) {
        return 22;
    }
    if (!failed(
            cursor->observe(header(oldest - 1, oldest, oldest - 1)),
            CursorError::HistoryUnavailable) ||
        !failed(cursor->rewind(header(0, 1, 0).position), CursorError::HistoryUnavailable) ||
        cursor->failure() != CursorError::HistoryUnavailable ||
        cursor->rewind(cursor->oldest()) != maximumBlockHistory - 1 || cursor->failure() ||
        cursor->size() != 1 ||
        cursor->observe(header(oldest + 1, 1000, oldest + 1)) != Observation::Advanced) {
        return 23;
    }
    constexpr auto max = std::numeric_limits<std::uint64_t>::max();
    auto boundary = BlockCursor::start(header(max - 1, 100, 99));
    if (!boundary || boundary->observe(header(max, 101, 100)) != Observation::Advanced ||
        boundary->observe(header(max, 101, 100)) != Observation::Duplicate ||
        !failed(boundary->observe(header(0, 102, 101)), CursorError::HistoryUnavailable) ||
        boundary->tip() != header(max, 101, 100) ||
        boundary->rewind(header(max - 1, 100, 99).position) != std::size_t{1} ||
        boundary->observe(header(max, 201, 100)) != Observation::Advanced) {
        return 24;
    }
    return 0;
}

}

int main(int argc, char** argv)
{
    if (argc != 2) {
        return 100;
    }
    const std::string_view name{argv[1]};
    if (name == "continuity") {
        return continuity();
    }
    if (name == "history") {
        return history();
    }
    return 101;
}
