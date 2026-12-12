#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <limits>
#include <optional>
#include <span>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

import onchain.core;
import onchain.evm.events;

namespace {

using onchain::core::Hash256;
using onchain::core::UInt256;
using onchain::evm::events::BlockCursor;
using onchain::evm::events::BlockHeader;
using onchain::evm::events::BlockLogCursor;
using onchain::evm::events::CursorError;
using onchain::evm::events::LogPosition;
using onchain::evm::events::maximumBlockHistory;
using onchain::evm::events::maximumLogsPerBlock;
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

int replay()
{
    const auto anchor = header(10, 100, 99);
    const auto next = header(11, 101, 100);
    const auto fork = header(11, 201, 100);
    const std::array anchorLogs{
        LogPosition{anchor.position, hash(1), 0}, LogPosition{anchor.position, hash(1), 4}};
    const std::array nextLogs{LogPosition{next.position, hash(2), 1}};
    const std::array forkLogs{LogPosition{fork.position, hash(2), 1}};
    auto cursor = BlockLogCursor::start(anchor, anchorLogs);
    if (!cursor || cursor->size() != 1 || cursor->tip() != anchor || cursor->failure() ||
        cursor->observe(anchor, anchorLogs) != Observation::Duplicate ||
        cursor->observe(next, nextLogs) != Observation::Advanced ||
        cursor->observe(anchor, anchorLogs) != Observation::Duplicate) {
        return 30;
    }
    if (!failed(cursor->observe(next, {}), CursorError::ConflictingLogs) ||
        cursor->failure() != CursorError::ConflictingLogs || cursor->tip() != next ||
        !failed(cursor->observe(next, nextLogs), CursorError::RecoveryRequired) ||
        !failed(cursor->rewind(fork.position), CursorError::HistoryUnavailable) ||
        cursor->failure() != CursorError::ConflictingLogs ||
        cursor->rewind(next.position) != std::size_t{0} || cursor->failure() ||
        cursor->observe(next, nextLogs) != Observation::Duplicate) {
        return 31;
    }
    const std::array changed{LogPosition{next.position, hash(3), 1}};
    if (!failed(cursor->observe(next, changed), CursorError::ConflictingLogs) ||
        cursor->rewind(anchor.position) != std::size_t{1} ||
        cursor->observe(next, nextLogs) != Observation::Advanced ||
        !failed(cursor->observe(fork, forkLogs), CursorError::Fork) || cursor->tip() != next ||
        cursor->rewind(anchor.position) != std::size_t{1} ||
        cursor->observe(fork, forkLogs) != Observation::Advanced ||
        cursor->observe(fork, forkLogs) != Observation::Duplicate) {
        return 32;
    }
    const auto empty = header(12, 202, 201);
    if (cursor->observe(empty, {}) != Observation::Advanced ||
        cursor->observe(empty, {}) != Observation::Duplicate || cursor->size() != 3 ||
        cursor->failure()) {
        return 33;
    }
    auto moved = std::move(*cursor);
    if (cursor->tip() || cursor->size() != 0 ||
        cursor->failure() != CursorError::RecoveryRequired ||
        !failed(cursor->observe(empty, {}), CursorError::RecoveryRequired) ||
        !failed(cursor->rewind(anchor.position), CursorError::RecoveryRequired) ||
        moved.observe(empty, {}) != Observation::Duplicate || moved.tip() != empty) {
        return 34;
    }
    *cursor = std::move(moved);
    if (moved.tip() || cursor->observe(empty, {}) != Observation::Duplicate) {
        return 35;
    }
    return 0;
}

int replayLimits()
{
    const auto anchor = header(0, 1, 0);
    const auto next = header(1, 2, 1);
    const std::array wrong{LogPosition{next.position, hash(3), 0}};
    const std::array duplicate{
        LogPosition{anchor.position, hash(4), 2}, LogPosition{anchor.position, hash(5), 2}};
    const std::array descending{
        LogPosition{anchor.position, hash(4), 3}, LogPosition{anchor.position, hash(4), 2}};
    std::vector<LogPosition> full;
    full.reserve(maximumLogsPerBlock + 1);
    for (std::size_t index{}; index <= maximumLogsPerBlock; ++index) {
        full.push_back({anchor.position, hash(6), static_cast<std::uint64_t>(index)});
    }
    if (!failed(BlockLogCursor::start(anchor, wrong), CursorError::InvalidLogPosition) ||
        !failed(BlockLogCursor::start(anchor, duplicate), CursorError::LogOrder) ||
        !failed(BlockLogCursor::start(anchor, descending), CursorError::LogOrder) ||
        !failed(BlockLogCursor::start(anchor, full), CursorError::LogLimit) ||
        !failed(BlockLogCursor::start(header(0, 1, 0, 0), {}), CursorError::InvalidChain)) {
        return 40;
    }
    full.pop_back();
    auto cursor = BlockLogCursor::start(anchor, full);
    if (!cursor || cursor->observe(anchor, full) != Observation::Duplicate ||
        !failed(cursor->observe(next, full), CursorError::InvalidLogPosition) ||
        cursor->tip() != anchor || cursor->size() != 1 ||
        cursor->rewind(anchor.position) != std::size_t{0}) {
        return 41;
    }
    // Input is owned by the cursor, not retained as a borrowed span.
    full.front().transactionHash = hash(7);
    if (!failed(cursor->observe(anchor, full), CursorError::ConflictingLogs) ||
        cursor->rewind(anchor.position) != std::size_t{0}) {
        return 42;
    }
    for (std::uint64_t height{1}; height <= maximumBlockHistory + 2; ++height) {
        const auto block = header(height, height + 1, height);
        const std::array logs{LogPosition{block.position, hash(height), height}};
        if (cursor->observe(block, logs) != Observation::Advanced) {
            return 43;
        }
    }
    constexpr auto newest = static_cast<std::uint64_t>(maximumBlockHistory + 2);
    constexpr auto oldest = newest - maximumBlockHistory + 1;
    const auto retained = header(oldest, oldest + 1, oldest);
    const std::array retainedLogs{LogPosition{retained.position, hash(oldest), oldest}};
    if (cursor->size() != maximumBlockHistory ||
        cursor->observe(retained, retainedLogs) != Observation::Duplicate ||
        !failed(cursor->observe(anchor, {}), CursorError::HistoryUnavailable) ||
        !failed(cursor->rewind(anchor.position), CursorError::HistoryUnavailable) ||
        cursor->rewind(retained.position) != maximumBlockHistory - 1 || cursor->size() != 1 ||
        cursor->tip() != retained ||
        cursor->observe(retained, retainedLogs) != Observation::Duplicate) {
        return 44;
    }
    const auto replacement = header(oldest + 1, 1000, oldest + 1);
    const std::array replacementLogs{LogPosition{replacement.position, hash(9), 0}};
    return cursor->observe(replacement, replacementLogs) == Observation::Advanced ? 0 : 45;
}

int recovery()
{
    const auto anchor = header(10, 100, 99);
    const auto middle = header(11, 101, 100);
    const auto tip = header(12, 102, 101);
    const auto replacement = header(11, 201, 100);
    const auto replacementTip = header(12, 202, 201);
    const std::array replacementPath{replacementTip, replacement, anchor};
    const std::array currentPath{tip};
    auto cursor = BlockLogCursor::start(anchor, {});
    if (!cursor || cursor->observe(middle, {}) != Observation::Advanced ||
        cursor->observe(tip, {}) != Observation::Advanced ||
        !failed(cursor->planRecovery(12, currentPath), CursorError::RecoveryRequired)) {
        return 50;
    }
    cursor->interrupt();
    cursor->interrupt();
    if (cursor->failure() != CursorError::RecoveryRequired ||
        !failed(cursor->observe(tip, {}), CursorError::RecoveryRequired)) {
        return 51;
    }
    const auto unchanged = cursor->planRecovery(15, currentPath);
    const std::array shorterPath{middle};
    const auto shorter = cursor->planRecovery(11, shorterPath);
    const auto plan = cursor->planRecovery(12, replacementPath);
    if (!unchanged || unchanged->ancestor != tip.position || unchanged->discardedBlocks != 0 ||
        !shorter || shorter->ancestor != middle.position || shorter->discardedBlocks != 1 ||
        !plan || plan->ancestor != anchor.position || plan->discardedBlocks != 2 ||
        cursor->tip() != tip || cursor->size() != 3 ||
        cursor->failure() != CursorError::RecoveryRequired) {
        return 52;
    }
    const std::array broken{replacementTip, header(11, 999, 100), anchor};
    const std::array skipped{replacementTip, anchor};
    const std::array wrongChain{header(12, 202, 201, 2), replacement, anchor};
    const std::array conflicting{header(12, 102, 999)};
    const std::array invalidTail{tip, header(11, 101, 999)};
    const std::array entirelyDifferent{
        header(12, 302, 301), header(11, 301, 300), header(10, 300, 299)};
    if (!failed(cursor->planRecovery(12, {}), CursorError::InvalidRecoveryPath) ||
        !failed(cursor->planRecovery(12, shorterPath), CursorError::InvalidRecoveryPath) ||
        !failed(cursor->planRecovery(12, broken), CursorError::InvalidRecoveryPath) ||
        !failed(cursor->planRecovery(12, skipped), CursorError::InvalidRecoveryPath) ||
        !failed(cursor->planRecovery(12, wrongChain), CursorError::ChainMismatch) ||
        !failed(cursor->planRecovery(12, conflicting), CursorError::ConflictingHeader) ||
        !failed(cursor->planRecovery(12, invalidTail), CursorError::ConflictingHeader) ||
        !failed(cursor->planRecovery(12, entirelyDifferent), CursorError::HistoryUnavailable) ||
        !failed(cursor->planRecovery(9, {}), CursorError::HistoryUnavailable) ||
        !failed(cursor->planRecovery(12, std::span{replacementPath}.first(2)),
                CursorError::RecoveryPathIncomplete) ||
        cursor->tip() != tip || cursor->failure() != CursorError::RecoveryRequired) {
        return 53;
    }
    // The application has now rolled back its effects. Planning itself changed nothing.
    if (cursor->rewind(plan->ancestor) != plan->discardedBlocks || cursor->failure() ||
        cursor->observe(replacement, {}) != Observation::Advanced ||
        cursor->observe(replacementTip, {}) != Observation::Advanced ||
        !failed(cursor->observe(tip, {}), CursorError::Fork)) {
        return 54;
    }
    cursor->interrupt();
    if (cursor->failure() != CursorError::Fork) {
        return 55;
    }

    constexpr auto max = std::numeric_limits<std::uint64_t>::max();
    const auto last = header(max, 2, 1);
    const std::array lastPath{last};
    auto boundary = BlockLogCursor::start(last, {});
    if (!boundary) {
        return 56;
    }
    boundary->interrupt();
    const auto atMaximum = boundary->planRecovery(max, lastPath);
    if (!atMaximum || atMaximum->discardedBlocks != 0 || atMaximum->ancestor != last.position) {
        return 57;
    }

    auto history = BlockCursor::start(anchor);
    if (!history || history->observe(middle) != Observation::Advanced ||
        history->observe(tip) != Observation::Advanced || history->retainedHeader(9) ||
        history->retainedHeader(13) || history->retainedHeader(max) ||
        history->retainedHeader(10) != anchor || history->retainedHeader(12) != tip ||
        history->rewind(middle.position) != std::size_t{1} || history->retainedHeader(12)) {
        return 58;
    }
    return 0;
}

int checkpoint()
{
    using onchain::evm::events::CheckpointBlock;
    const auto anchor = header(10, 100, 99);
    const auto next = header(11, 101, 100);
    const auto last = header(12, 102, 101);
    const std::array logs{LogPosition{next.position, hash(1), 0},
                          LogPosition{next.position, hash(2), 4}};
    auto cursor = BlockLogCursor::start(anchor, {});
    if (!cursor || cursor->observe(next, logs) != Observation::Advanced ||
        cursor->observe(last, {}) != Observation::Advanced) {
        return 60;
    }
    auto saved = cursor->checkpoint();
    if (!saved || saved->size() != 3 || saved->front().header != anchor ||
        !saved->front().logs.empty() || (*saved)[1].header != next ||
        (*saved)[1].logs.size() != 2 || (*saved)[1].logs[0] != logs[0] ||
        (*saved)[1].logs[1] != logs[1] || saved->back().header != last ||
        !saved->back().logs.empty()) {
        return 61;
    }
    auto restored = BlockLogCursor::restore(chain(1), *saved);
    if (!restored || restored->tip() != last || restored->size() != 3 ||
        restored->failure() != CursorError::RecoveryRequired ||
        !failed(restored->checkpoint(), CursorError::RecoveryRequired) ||
        !failed(restored->observe(next, logs), CursorError::RecoveryRequired)) {
        return 62;
    }
    // The snapshot and restored state own their contents independently.
    (*saved)[1].logs[0].transactionHash = hash(999);
    const std::array path{last, next, anchor};
    const auto plan = restored->planRecovery(12, path);
    if (!plan || plan->ancestor != last.position || plan->discardedBlocks != 0 ||
        restored->rewind(plan->ancestor) != std::size_t{0} ||
        restored->observe(next, logs) != Observation::Duplicate ||
        cursor->observe(next, logs) != Observation::Duplicate) {
        return 63;
    }
    auto valid = cursor->checkpoint();
    if (!valid) {
        return 64;
    }
    const std::vector<CheckpointBlock> tooMany(maximumBlockHistory + 1, valid->front());
    if (!failed(BlockLogCursor::restore(chain(0), *valid), CursorError::InvalidChain) ||
        !failed(BlockLogCursor::restore(chain(2), *valid), CursorError::ChainMismatch) ||
        !failed(BlockLogCursor::restore(chain(1), {}), CursorError::InvalidCheckpoint) ||
        !failed(BlockLogCursor::restore(chain(1), tooMany), CursorError::InvalidCheckpoint)) {
        return 65;
    }
    const std::array duplicates{valid->front(), valid->front()};
    const std::array gap{valid->front(), valid->back()};
    auto bad = *valid;
    bad[1].header.position.chainId = chain(2);
    if (!failed(BlockLogCursor::restore(chain(1), duplicates), CursorError::InvalidCheckpoint) ||
        !failed(BlockLogCursor::restore(chain(1), gap), CursorError::Gap) ||
        !failed(BlockLogCursor::restore(chain(1), bad), CursorError::ChainMismatch)) {
        return 66;
    }
    bad = *valid;
    bad[1].logs[0].block = anchor.position;
    if (!failed(BlockLogCursor::restore(chain(1), bad), CursorError::InvalidLogPosition)) {
        return 67;
    }
    bad = *valid;
    bad[1].logs[1].logIndex = 0;
    if (!failed(BlockLogCursor::restore(chain(1), bad), CursorError::LogOrder)) {
        return 68;
    }
    bad = *valid;
    bad[1].logs.resize(maximumLogsPerBlock + 1, logs[0]);
    if (!failed(BlockLogCursor::restore(chain(1), bad), CursorError::LogLimit)) {
        return 69;
    }
    bad = *valid;
    bad[2].header.parentHash = hash(999);
    if (!failed(BlockLogCursor::restore(chain(1), bad), CursorError::Fork)) {
        return 70;
    }
    cursor->interrupt();
    if (!failed(cursor->checkpoint(), CursorError::RecoveryRequired)) {
        return 71;
    }
    auto moved = std::move(*restored);
    if (!failed(restored->checkpoint(), CursorError::RecoveryRequired) ||
        !moved.checkpoint()) {
        return 72;
    }

    auto window = BlockLogCursor::start(header(0, 1, 0), {});
    if (!window) {
        return 73;
    }
    for (std::uint64_t height{1}; height <= maximumBlockHistory + 3; ++height) {
        if (window->observe(header(height, height + 1, height), {}) != Observation::Advanced) {
            return 74;
        }
    }
    const auto retained = window->checkpoint();
    if (!retained || retained->size() != maximumBlockHistory ||
        retained->front().header.position.number != 4 ||
        retained->back().header.position.number != maximumBlockHistory + 3) {
        return 75;
    }
    const auto max = std::numeric_limits<std::uint64_t>::max();
    auto boundary = BlockLogCursor::start(header(max - 1, 1, 0), {});
    if (!boundary || boundary->observe(header(max, 2, 1), {}) != Observation::Advanced) {
        return 76;
    }
    const auto boundarySaved = boundary->checkpoint();
    if (!boundarySaved || boundarySaved->size() != 2 ||
        boundarySaved->back().header.position.number != max ||
        !BlockLogCursor::restore(chain(1), *boundarySaved)) {
        return 77;
    }
    return 0;
}

using onchain::evm::events::CheckpointBlock;
using onchain::evm::events::CheckpointChange;
using onchain::evm::events::CheckpointStore;
using onchain::evm::events::CommitError;
using onchain::evm::events::CommitOutcome;
using onchain::evm::events::ReplayCommitter;
using onchain::evm::events::ReplayFailure;

bool sameCheckpoint(
    std::span<const CheckpointBlock> left, std::span<const CheckpointBlock> right)
{
    if (left.size() != right.size()) {
        return false;
    }
    for (std::size_t index{}; index < left.size(); ++index) {
        if (left[index].header != right[index].header ||
            left[index].logs.size() != right[index].logs.size()) {
            return false;
        }
        for (std::size_t logIndex{}; logIndex < left[index].logs.size(); ++logIndex) {
            if (left[index].logs[logIndex] != right[index].logs[logIndex]) {
                return false;
            }
        }
    }
    return true;
}

// In-memory test double only: models all-or-nothing effect and checkpoint publication.
class MemoryStore final : public CheckpointStore {
public:
    explicit MemoryStore(const BlockHeader& anchor) : blocks{{anchor, {}}}, effects{anchor}
    {
    }

    auto commit(
        CheckpointChange change,
        std::span<const CheckpointBlock> expected,
        std::span<const CheckpointBlock> replacement) noexcept -> CommitOutcome override
    {
        ++calls;
        if (!sameCheckpoint(blocks, expected)) {
            return CommitOutcome::Conflict;
        }
        if (replacement.empty() || expected.empty()) {
            return CommitOutcome::NotCommitted;
        }
        const auto result = nextOutcome;
        nextOutcome = CommitOutcome::Committed;
        if (result == CommitOutcome::NotCommitted || result == CommitOutcome::Conflict ||
            (result == CommitOutcome::Unknown && !commitOnUnknown)) {
            return result;
        }
        if (result != CommitOutcome::Committed && result != CommitOutcome::Unknown) {
            return result;
        }
        try {
            auto stagedEffects = effects;
            std::vector<CheckpointBlock> stagedBlocks(replacement.begin(), replacement.end());
            if (change == CheckpointChange::Advance) {
                stagedEffects.push_back(replacement.back().header);
            } else {
                const auto height = replacement.back().header.position.number;
                while (!stagedEffects.empty() &&
                       stagedEffects.back().position.number > height) {
                    stagedEffects.pop_back();
                }
                if (stagedEffects.empty() ||
                    stagedEffects.back() != replacement.back().header) {
                    return CommitOutcome::NotCommitted;
                }
            }
            blocks.swap(stagedBlocks);
            effects.swap(stagedEffects);
            return result;
        } catch (...) {
            return CommitOutcome::NotCommitted;
        }
    }

    std::vector<CheckpointBlock> blocks;
    std::vector<BlockHeader> effects;
    std::size_t calls{};
    CommitOutcome nextOutcome{CommitOutcome::Committed};
    bool commitOnUnknown{};
};

template <typename T, typename E>
bool commitFailed(const std::expected<T, ReplayFailure>& result, E error)
{
    return !result && result.error() == ReplayFailure{error};
}

int atomicReplay()
{
    const auto anchor = header(10, 100, 99);
    const auto next = header(11, 101, 100);
    const auto replacement = header(11, 201, 100);
    const auto last = header(12, 202, 201);
    const std::array logs{LogPosition{next.position, hash(1), 0}};
    const std::array replacementLogs{LogPosition{replacement.position, hash(2), 0}};
    MemoryStore store{anchor};
    auto cursor = BlockLogCursor::start(anchor, {});
    if (!cursor) {
        return 80;
    }
    ReplayCommitter replay{std::move(*cursor), store};
    if (replay.apply(anchor, {}) != Observation::Duplicate || store.calls != 0) {
        return 81;
    }
    store.nextOutcome = CommitOutcome::NotCommitted;
    if (!commitFailed(replay.apply(next, logs), CommitError::NotCommitted) ||
        replay.tip() != anchor || store.effects.size() != 1 || store.blocks.size() != 1 ||
        replay.requiresReload() || store.calls != 1) {
        return 82;
    }
    if (replay.apply(next, logs) != Observation::Advanced || replay.tip() != next ||
        store.calls != 2 || store.effects.size() != 2 || store.blocks.size() != 2 ||
        store.blocks.back().logs.size() != 1 || store.blocks.back().logs.front() != logs.front() ||
        replay.apply(next, logs) != Observation::Duplicate || store.calls != 2) {
        return 83;
    }
    if (!commitFailed(replay.apply(replacement, replacementLogs), CursorError::Fork) ||
        replay.tip() != next || store.calls != 2 ||
        !commitFailed(replay.apply(next, logs), CursorError::RecoveryRequired)) {
        return 84;
    }
    const std::array path{replacement, anchor};
    store.nextOutcome = CommitOutcome::NotCommitted;
    if (!commitFailed(replay.recover(11, path), CommitError::NotCommitted) ||
        replay.tip() != next || store.effects.size() != 2 || store.calls != 3 ||
        !commitFailed(replay.apply(next, logs), CursorError::RecoveryRequired)) {
        return 85;
    }
    if (replay.recover(11, path) != std::size_t{1} || replay.tip() != anchor ||
        store.effects.size() != 1 || store.blocks.size() != 1 || store.calls != 4 ||
        replay.apply(replacement, replacementLogs) != Observation::Advanced ||
        store.effects.back() != replacement || store.calls != 5) {
        return 86;
    }
    replay.interrupt();
    const std::array current{replacement};
    if (replay.recover(11, current) != std::size_t{0} || store.calls != 6 ||
        store.effects.size() != 2 || store.blocks.back().header != replacement) {
        return 87;
    }

    // Simulate losing the acknowledgement after the atomic transaction committed.
    store.nextOutcome = CommitOutcome::Unknown;
    store.commitOnUnknown = true;
    if (!commitFailed(replay.apply(last, {}), CommitError::Unknown) ||
        !replay.requiresReload() || replay.tip() != replacement || store.effects.back() != last ||
        store.blocks.back().header != last || store.calls != 7 ||
        !commitFailed(replay.apply(last, {}), CommitError::ReloadRequired) ||
        !commitFailed(replay.recover(11, current), CommitError::ReloadRequired) ||
        store.calls != 7) {
        return 88;
    }
    auto restored = BlockLogCursor::restore(chain(1), store.blocks);
    if (!restored) {
        return 89;
    }
    ReplayCommitter restarted{std::move(*restored), store};
    const std::array recoveredPath{last};
    if (restarted.recover(12, recoveredPath) != std::size_t{0} || store.calls != 8 ||
        restarted.apply(last, {}) != Observation::Duplicate || store.effects.size() != 3 ||
        store.calls != 8) {
        return 90;
    }
    // Store compare fails if the expected state does not match, including log identities.
    store.blocks[1].logs.front().transactionHash = hash(999);
    const auto newer = header(13, 203, 202);
    if (!commitFailed(restarted.apply(newer, {}), CommitError::Conflict) ||
        !restarted.requiresReload() || restarted.tip() != last || store.calls != 9 ||
        !commitFailed(restarted.apply(newer, {}), CommitError::ReloadRequired) ||
        store.effects.size() != 3 || store.calls != 9) {
        return 91;
    }

    MemoryStore windowStore{anchor};
    auto window = BlockLogCursor::start(anchor, {});
    if (!window) {
        return 92;
    }
    ReplayCommitter bounded{std::move(*window), windowStore};
    for (std::uint64_t offset{1}; offset <= maximumBlockHistory + 1; ++offset) {
        if (bounded.apply(header(10 + offset, 100 + offset, 99 + offset), {}) !=
            Observation::Advanced) {
            return 93;
        }
    }
    if (windowStore.blocks.size() != maximumBlockHistory ||
        windowStore.effects.size() != maximumBlockHistory + 2 ||
        windowStore.effects.front() != anchor ||
        windowStore.blocks.front().header.position.number != 12) {
        return 94;
    }
    bounded.interrupt();
    const std::array oldest{windowStore.blocks.front().header};
    if (bounded.recover(12, oldest) != maximumBlockHistory - 1 ||
        windowStore.effects.size() != 3 || windowStore.effects.front() != anchor ||
        windowStore.blocks.size() != 1) {
        return 95;
    }
    windowStore.nextOutcome = static_cast<CommitOutcome>(99);
    if (!commitFailed(bounded.apply(header(13, 103, 102), {}), CommitError::Unknown) ||
        !bounded.requiresReload() || windowStore.effects.size() != 3) {
        return 96;
    }
    return 0;
}

int checkpointEncoding()
{
    using onchain::evm::events::CheckpointEncodingError;
    using onchain::evm::events::CheckpointEncodingFailure;
    using onchain::evm::events::decodeCheckpoint;
    using onchain::evm::events::encodeCheckpoint;
    using onchain::evm::events::maximumCheckpointBytes;

    const auto selectedChain = chain(1);
    const auto stream = hash(0x42);
    const auto first = header(0x102, 0x21, 0x20);
    const auto second = header(0x103, 0x22, 0x21);
    const auto max = std::numeric_limits<std::uint64_t>::max();
    const std::array blocks{
        CheckpointBlock{first, {{first.position, hash(0x33), max}}},
        CheckpointBlock{second, {}}};
    const auto encoded = encodeCheckpoint(selectedChain, stream, blocks);
    // Independent v1 golden fixture: explicit offsets and exact big-endian bytes.
    std::array<std::uint8_t, 258> expected{};
    expected[0] = 0x4f;
    expected[1] = 0x42;
    expected[2] = 0x45;
    expected[3] = 0x43;
    expected[4] = 1;
    expected[36] = 1;
    expected[68] = 0x42;
    expected[69] = 2;
    expected[76] = 1;
    expected[77] = 2;
    expected[109] = 0x21;
    expected[141] = 0x20;
    expected[143] = 1;
    expected[175] = 0x33;
    for (std::size_t index{176}; index < 184; ++index) {
        expected[index] = 0xff;
    }
    expected[190] = 1;
    expected[191] = 3;
    expected[223] = 0x22;
    expected[255] = 0x21;
    if (!encoded || encoded->size() != expected.size()) {
        return 100;
    }
    for (std::size_t index{}; index < expected.size(); ++index) {
        if ((*encoded)[index] != expected[index]) {
            return 101;
        }
    }
    const auto decoded = decodeCheckpoint(selectedChain, stream, expected);
    if (!decoded || !sameCheckpoint(*decoded, blocks)) {
        return 102;
    }
    const auto reencoded = encodeCheckpoint(selectedChain, stream, *decoded);
    if (!reencoded || *reencoded != *encoded) {
        return 103;
    }
    auto restored = BlockLogCursor::restore(selectedChain, *decoded);
    const std::array path{second};
    if (!restored || restored->failure() != CursorError::RecoveryRequired ||
        !restored->planRecovery(second.position.number, path) ||
        restored->rewind(second.position) != std::size_t{0} ||
        restored->observe(first, blocks.front().logs) != Observation::Duplicate) {
        return 104;
    }
    const auto invalid = [](const auto& result, auto error) {
        return !result && result.error() == CheckpointEncodingFailure{error};
    };
    if (!invalid(decodeCheckpoint(chain(0), stream, expected), CursorError::InvalidChain) ||
        !invalid(decodeCheckpoint(chain(2), stream, expected), CursorError::ChainMismatch) ||
        !invalid(decodeCheckpoint(selectedChain, hash(0x43), expected),
                 CheckpointEncodingError::StreamMismatch) ||
        !invalid(encodeCheckpoint(selectedChain, stream, {}), CursorError::InvalidCheckpoint) ||
        !invalid(encodeCheckpoint(chain(2), stream, blocks), CursorError::ChainMismatch)) {
        return 105;
    }
    for (std::size_t size{}; size < expected.size(); ++size) {
        if (!invalid(decodeCheckpoint(selectedChain, stream, std::span{expected}.first(size)),
                     CheckpointEncodingError::InvalidSize)) {
            return 106;
        }
    }
    auto bad = expected;
    bad[0] = 0;
    if (!invalid(decodeCheckpoint(selectedChain, stream, bad), CheckpointEncodingError::InvalidHeader)) {
        return 107;
    }
    bad = expected;
    bad[4] = 2;
    if (!invalid(decodeCheckpoint(selectedChain, stream, bad),
                 CheckpointEncodingError::UnsupportedVersion)) {
        return 108;
    }
    bad = expected;
    bad[69] = 65;
    if (!invalid(decodeCheckpoint(selectedChain, stream, bad), CursorError::InvalidCheckpoint)) {
        return 109;
    }
    bad = expected;
    bad[142] = 4;
    bad[143] = 1;
    if (!invalid(decodeCheckpoint(selectedChain, stream, bad), CursorError::LogLimit)) {
        return 110;
    }
    bad = expected;
    bad[255] = 0x44;
    if (!invalid(decodeCheckpoint(selectedChain, stream, bad), CursorError::Fork)) {
        return 111;
    }
    auto trailing = *encoded;
    trailing.push_back(0);
    if (!invalid(decodeCheckpoint(selectedChain, stream, trailing),
                 CheckpointEncodingError::TrailingBytes)) {
        return 112;
    }
    auto wrongLog = blocks;
    wrongLog.front().logs.front().block = second.position;
    if (!invalid(encodeCheckpoint(selectedChain, stream, wrongLog), CursorError::InvalidLogPosition)) {
        return 113;
    }

    // Exercise the complete supported window and its exact wire-size ceiling.
    std::vector<CheckpointBlock> maximum;
    maximum.reserve(maximumBlockHistory);
    for (std::size_t index{}; index < maximumBlockHistory; ++index) {
        const auto block = header(index, index + 1, index);
        CheckpointBlock batch{block, {}};
        batch.logs.reserve(maximumLogsPerBlock);
        for (std::size_t logIndex{}; logIndex < maximumLogsPerBlock; ++logIndex) {
            batch.logs.push_back({block.position, hash(7), logIndex});
        }
        maximum.push_back(std::move(batch));
    }
    auto full = encodeCheckpoint(selectedChain, stream, maximum);
    if (!full || full->size() != maximumCheckpointBytes) {
        return 114;
    }
    const auto roundtrip = decodeCheckpoint(selectedChain, stream, *full);
    if (!roundtrip || !sameCheckpoint(*roundtrip, maximum)) {
        return 115;
    }
    full->push_back(0);
    if (!invalid(decodeCheckpoint(selectedChain, stream, *full),
                 CheckpointEncodingError::InvalidSize)) {
        return 116;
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
    if (name == "replay") {
        return replay();
    }
    if (name == "replay_limits") {
        return replayLimits();
    }
    if (name == "recovery") {
        return recovery();
    }
    if (name == "checkpoint") {
        return checkpoint();
    }
    if (name == "atomic_replay") {
        return atomicReplay();
    }
    if (name == "checkpoint_encoding") {
        return checkpointEncoding();
    }
    return 101;
}
