module;

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <memory>
#include <optional>
#include <span>
#include <utility>
#include <variant>
#include <vector>

module onchain.evm.events;

import onchain.core;

namespace onchain::evm::events {

BlockCursor::BlockCursor(const BlockHeader& anchor) noexcept
{
    m_history.front() = anchor;
}

auto BlockCursor::start(const BlockHeader& anchor) noexcept
    -> std::expected<BlockCursor, CursorError>
{
    if (anchor.position.chainId == core::UInt256{}) {
        return std::unexpected{CursorError::InvalidChain};
    }
    return BlockCursor{anchor};
}

auto BlockCursor::observe(const BlockHeader& header) noexcept
    -> std::expected<Observation, CursorError>
{
    if (m_failure) {
        return std::unexpected{CursorError::RecoveryRequired};
    }
    const auto fail = [this](CursorError error) -> std::expected<Observation, CursorError> {
        m_failure = error;
        return std::unexpected{error};
    };
    const auto& current = *m_history[m_size - 1];
    if (header.position.chainId != current.position.chainId) {
        return fail(CursorError::ChainMismatch);
    }
    if (header.position.number < m_history.front()->position.number) {
        return fail(CursorError::HistoryUnavailable);
    }
    for (std::size_t index{}; index < m_size; ++index) {
        const auto& known = *m_history[index];
        if (header.position.number == known.position.number) {
            if (header == known) {
                return Observation::Duplicate;
            }
            return fail(
                header.position.hash == known.position.hash ? CursorError::ConflictingHeader
                                                            : CursorError::Fork);
        }
        if (header.position.hash == known.position.hash) {
            return fail(CursorError::ConflictingHeader);
        }
    }
    // All retained heights are contiguous, and older heights were rejected.
    // Subtraction after the ordering check avoids overflow at UINT64_MAX.
    if (header.position.number <= current.position.number ||
        header.position.number - current.position.number != 1) {
        return fail(CursorError::Gap);
    }
    if (header.parentHash != current.position.hash) {
        return fail(CursorError::Fork);
    }
    if (m_size == m_history.size()) {
        for (std::size_t index{1}; index < m_size; ++index) {
            m_history[index - 1] = m_history[index];
        }
        --m_size;
    }
    m_history[m_size++] = header;
    return Observation::Advanced;
}

auto BlockCursor::rewind(const BlockPosition& ancestor) noexcept
    -> std::expected<std::size_t, CursorError>
{
    if (ancestor.chainId != m_history.front()->position.chainId) {
        return std::unexpected{CursorError::ChainMismatch};
    }
    for (std::size_t index{}; index < m_size; ++index) {
        if (m_history[index]->position == ancestor) {
            const auto removed = m_size - index - 1;
            for (std::size_t discarded = index + 1; discarded < m_size; ++discarded) {
                m_history[discarded].reset();
            }
            m_size = index + 1;
            m_failure.reset();
            return removed;
        }
    }
    return std::unexpected{CursorError::HistoryUnavailable};
}

auto BlockCursor::tip() const noexcept -> BlockHeader
{
    return *m_history[m_size - 1];
}

auto BlockCursor::oldest() const noexcept -> BlockPosition
{
    return m_history.front()->position;
}

auto BlockCursor::retainedHeader(std::uint64_t height) const noexcept
    -> std::optional<BlockHeader>
{
    const auto first = oldest().number;
    if (height < first || height - first >= m_size) {
        return std::nullopt;
    }
    return m_history[static_cast<std::size_t>(height - first)];
}

auto BlockCursor::size() const noexcept -> std::size_t
{
    return m_size;
}

auto BlockCursor::failure() const noexcept -> std::optional<CursorError>
{
    return m_failure;
}

namespace {

auto validateLogs(const BlockHeader& header, std::span<const LogPosition> logs) noexcept
    -> std::expected<void, CursorError>
{
    if (logs.size() > maximumLogsPerBlock) {
        return std::unexpected{CursorError::LogLimit};
    }
    std::optional<std::uint64_t> previous;
    for (const auto& log : logs) {
        if (log.block != header.position) {
            return std::unexpected{CursorError::InvalidLogPosition};
        }
        if (previous && log.logIndex <= *previous) {
            return std::unexpected{CursorError::LogOrder};
        }
        previous = log.logIndex;
    }
    return {};
}

}

struct BlockLogCursor::State final {
    BlockCursor cursor;
    std::array<std::vector<LogPosition>, maximumBlockHistory> batches{};
    std::optional<CursorError> fault{};
};

BlockLogCursor::BlockLogCursor(std::unique_ptr<State> state) noexcept : m_state{std::move(state)}
{
}

BlockLogCursor::~BlockLogCursor() = default;

BlockLogCursor::BlockLogCursor(BlockLogCursor&& other) noexcept = default;

auto BlockLogCursor::operator=(BlockLogCursor&& other) noexcept -> BlockLogCursor& = default;

auto BlockLogCursor::start(const BlockHeader& anchor, std::span<const LogPosition> logs)
    -> std::expected<BlockLogCursor, CursorError>
{
    const auto cursor = BlockCursor::start(anchor);
    if (!cursor) {
        return std::unexpected{cursor.error()};
    }
    const auto valid = validateLogs(anchor, logs);
    if (!valid) {
        return std::unexpected{valid.error()};
    }
    auto state = std::make_unique<State>(State{*cursor});
    state->batches.front().assign(logs.begin(), logs.end());
    return BlockLogCursor{std::move(state)};
}

auto BlockLogCursor::restore(
    const core::UInt256& chain, std::span<const CheckpointBlock> blocks)
    -> std::expected<BlockLogCursor, CursorError>
{
    if (chain == core::UInt256{}) {
        return std::unexpected{CursorError::InvalidChain};
    }
    if (blocks.empty() || blocks.size() > maximumBlockHistory) {
        return std::unexpected{CursorError::InvalidCheckpoint};
    }
    if (blocks.front().header.position.chainId != chain) {
        return std::unexpected{CursorError::ChainMismatch};
    }
    auto cursor = start(blocks.front().header, blocks.front().logs);
    if (!cursor) {
        return std::unexpected{cursor.error()};
    }
    for (const auto& block : blocks.subspan(1)) {
        const auto observed = cursor->observe(block.header, block.logs);
        if (!observed) {
            return std::unexpected{observed.error()};
        }
        if (*observed != Observation::Advanced) {
            return std::unexpected{CursorError::InvalidCheckpoint};
        }
    }
    cursor->interrupt();
    return cursor;
}

auto BlockLogCursor::checkpoint() const
    -> std::expected<std::vector<CheckpointBlock>, CursorError>
{
    if (!m_state || m_state->fault) {
        return std::unexpected{CursorError::RecoveryRequired};
    }
    return snapshot();
}

auto BlockLogCursor::snapshot() const
    -> std::expected<std::vector<CheckpointBlock>, CursorError>
{
    if (!m_state) {
        return std::unexpected{CursorError::RecoveryRequired};
    }
    const auto& cursor = m_state->cursor;
    const auto first = cursor.oldest().number;
    std::vector<CheckpointBlock> blocks;
    blocks.reserve(cursor.size());
    for (std::size_t index{}; index < cursor.size(); ++index) {
        // Retained heights are contiguous; first + index is bounded by tip.
        const auto header = cursor.retainedHeader(first + index);
        if (!header) {
            return std::unexpected{CursorError::InvalidCheckpoint};
        }
        blocks.push_back(CheckpointBlock{*header, m_state->batches[index]});
    }
    return blocks;
}

auto BlockLogCursor::observe(const BlockHeader& header, std::span<const LogPosition> logs)
    -> std::expected<Observation, CursorError>
{
    if (!m_state || m_state->fault) {
        return std::unexpected{CursorError::RecoveryRequired};
    }
    const auto fail = [this](CursorError error) -> std::expected<Observation, CursorError> {
        m_state->fault = error;
        return std::unexpected{error};
    };

    // The existing continuity contract is the sole authority for retained headers.
    // Mutate a copy so a rejected batch cannot advance the accepted tip.
    auto candidate = m_state->cursor;
    const auto observed = candidate.observe(header);
    if (!observed) {
        return fail(observed.error());
    }
    const auto valid = validateLogs(header, logs);
    if (!valid) {
        return fail(valid.error());
    }
    if (*observed == Observation::Duplicate) {
        // A retained duplicate is inside the contiguous 64-header window.
        const auto index =
            static_cast<std::size_t>(header.position.number - candidate.oldest().number);
        const auto& known = m_state->batches[index];
        if (known.size() != logs.size()) {
            return fail(CursorError::ConflictingLogs);
        }
        for (std::size_t i{}; i < logs.size(); ++i) {
            if (known[i] != logs[i]) {
                return fail(CursorError::ConflictingLogs);
            }
        }
        return Observation::Duplicate;
    }

    // Complete all potentially throwing allocations before changing either history.
    std::vector<LogPosition> owned(logs.begin(), logs.end());
    auto& batches = m_state->batches;
    if (m_state->cursor.size() == maximumBlockHistory) {
        for (std::size_t index{1}; index < batches.size(); ++index) {
            batches[index - 1] = std::move(batches[index]);
        }
    }
    batches[candidate.size() - 1] = std::move(owned);
    m_state->cursor = candidate;
    return Observation::Advanced;
}

auto BlockLogCursor::rewind(const BlockPosition& ancestor) noexcept
    -> std::expected<std::size_t, CursorError>
{
    if (!m_state) {
        return std::unexpected{CursorError::RecoveryRequired};
    }
    const auto previousSize = m_state->cursor.size();
    const auto result = m_state->cursor.rewind(ancestor);
    if (!result) {
        return std::unexpected{result.error()};
    }
    for (std::size_t index = m_state->cursor.size(); index < previousSize; ++index) {
        m_state->batches[index] = std::vector<LogPosition>{};
    }
    m_state->fault.reset();
    return *result;
}

void BlockLogCursor::interrupt() noexcept
{
    if (m_state && !m_state->fault) {
        m_state->fault = CursorError::RecoveryRequired;
    }
}

auto BlockLogCursor::planRecovery(
    std::uint64_t canonicalTipHeight,
    std::span<const BlockHeader> descending) const noexcept
    -> std::expected<RecoveryPlan, CursorError>
{
    if (!m_state || !m_state->fault) {
        return std::unexpected{CursorError::RecoveryRequired};
    }
    const auto& cursor = m_state->cursor;
    const auto current = cursor.tip().position;
    const auto oldestHeight = cursor.oldest().number;
    const auto firstHeight = std::min(canonicalTipHeight, current.number);
    if (firstHeight < oldestHeight) {
        return std::unexpected{CursorError::HistoryUnavailable};
    }
    if (descending.empty() || descending.size() > cursor.size() ||
        descending.front().position.number != firstHeight) {
        return std::unexpected{CursorError::InvalidRecoveryPath};
    }

    std::optional<RecoveryPlan> result;
    for (std::size_t index{}; index < descending.size(); ++index) {
        const auto& header = descending[index];
        if (header.position.chainId != current.chainId) {
            return std::unexpected{CursorError::ChainMismatch};
        }
        if (index != 0) {
            const auto& child = descending[index - 1];
            if (header.position.number >= child.position.number ||
                child.position.number - header.position.number != 1 ||
                child.parentHash != header.position.hash) {
                return std::unexpected{CursorError::InvalidRecoveryPath};
            }
        }
        const auto known = cursor.retainedHeader(header.position.number);
        if (!known) {
            return std::unexpected{CursorError::InvalidRecoveryPath};
        }
        if (known->position == header.position && *known != header) {
            return std::unexpected{CursorError::ConflictingHeader};
        }
        if (*known == header) {
            if (!result) {
                result = RecoveryPlan{
                    header.position,
                    static_cast<std::size_t>(current.number - header.position.number)};
            }
        } else if (result) {
            // Once a common header is found, every supplied earlier header
            // must also agree with the retained chain.
            return std::unexpected{CursorError::InvalidRecoveryPath};
        }
    }
    if (!result) {
        return std::unexpected{descending.back().position.number == oldestHeight
                                   ? CursorError::HistoryUnavailable
                                   : CursorError::RecoveryPathIncomplete};
    }
    return *result;
}

auto BlockLogCursor::tip() const noexcept -> std::optional<BlockHeader>
{
    return m_state ? std::optional{m_state->cursor.tip()} : std::nullopt;
}

std::size_t BlockLogCursor::size() const noexcept
{
    return m_state ? m_state->cursor.size() : 0;
}

auto BlockLogCursor::failure() const noexcept -> std::optional<CursorError>
{
    return m_state ? m_state->fault : std::optional{CursorError::RecoveryRequired};
}

namespace {

// The on-disk format uses exact big-endian widths, independent of object layout.
constexpr std::array<std::uint8_t, 4> checkpointMagic{0x4f, 0x42, 0x45, 0x43};
constexpr std::uint8_t checkpointVersion{1};
constexpr std::size_t checkpointHeaderSize{70};
constexpr std::size_t checkpointBlockSize{74};
constexpr std::size_t checkpointLogSize{40};

void appendInteger(std::vector<std::uint8_t>& bytes, std::uint64_t value, unsigned width)
{
    for (unsigned shift = width * 8; shift != 0;) {
        shift -= 8;
        bytes.push_back(static_cast<std::uint8_t>((value >> shift) & 0xffU));
    }
}

void appendBytes(std::vector<std::uint8_t>& bytes, std::span<const std::uint8_t> value)
{
    bytes.insert(bytes.end(), value.begin(), value.end());
}

auto readInteger(std::span<const std::uint8_t> bytes) noexcept -> std::uint64_t
{
    std::uint64_t value{};
    for (const auto byte : bytes) {
        value = (value << 8U) | byte;
    }
    return value;
}

auto readHash(std::span<const std::uint8_t, 32> bytes) noexcept -> core::Hash256
{
    core::Hash256::Bytes hash{};
    std::ranges::copy(bytes, hash.begin());
    return core::Hash256{hash};
}

}

auto encodeCheckpoint(
    const core::UInt256& chain,
    const core::Hash256& stream,
    std::span<const CheckpointBlock> blocks)
    -> std::expected<std::vector<std::uint8_t>, CheckpointEncodingFailure>
{
    // Reuse the existing canonical cursor validator rather than duplicating its rules.
    const auto validated = BlockLogCursor::restore(chain, blocks);
    if (!validated) {
        return std::unexpected{CheckpointEncodingFailure{validated.error()}};
    }
    std::size_t size{checkpointHeaderSize};
    for (const auto& block : blocks) {
        size += checkpointBlockSize + block.logs.size() * checkpointLogSize;
    }
    std::vector<std::uint8_t> bytes;
    bytes.reserve(size);
    appendBytes(bytes, checkpointMagic);
    bytes.push_back(checkpointVersion);
    appendBytes(bytes, chain.bytes());
    appendBytes(bytes, stream.bytes());
    bytes.push_back(static_cast<std::uint8_t>(blocks.size()));
    for (const auto& block : blocks) {
        appendInteger(bytes, block.header.position.number, 8);
        appendBytes(bytes, block.header.position.hash.bytes());
        appendBytes(bytes, block.header.parentHash.bytes());
        appendInteger(bytes, block.logs.size(), 2);
        for (const auto& log : block.logs) {
            appendBytes(bytes, log.transactionHash.bytes());
            appendInteger(bytes, log.logIndex, 8);
        }
    }
    return bytes;
}

auto decodeCheckpoint(
    const core::UInt256& chain,
    const core::Hash256& stream,
    std::span<const std::uint8_t> bytes)
    -> std::expected<std::vector<CheckpointBlock>, CheckpointEncodingFailure>
{
    if (chain == core::UInt256{}) {
        return std::unexpected{CheckpointEncodingFailure{CursorError::InvalidChain}};
    }
    if (bytes.size() < checkpointHeaderSize || bytes.size() > maximumCheckpointBytes) {
        return std::unexpected{CheckpointEncodingFailure{CheckpointEncodingError::InvalidSize}};
    }
    if (!std::ranges::equal(bytes.first<checkpointMagic.size()>(), checkpointMagic)) {
        return std::unexpected{CheckpointEncodingFailure{CheckpointEncodingError::InvalidHeader}};
    }
    if (bytes[4] != checkpointVersion) {
        return std::unexpected{CheckpointEncodingFailure{
            CheckpointEncodingError::UnsupportedVersion}};
    }
    if (!std::ranges::equal(bytes.subspan<5, 32>(), chain.bytes())) {
        return std::unexpected{CheckpointEncodingFailure{CursorError::ChainMismatch}};
    }
    if (readHash(bytes.subspan<37, 32>()) != stream) {
        return std::unexpected{CheckpointEncodingFailure{CheckpointEncodingError::StreamMismatch}};
    }
    const auto count = static_cast<std::size_t>(bytes[69]);
    if (count == 0 || count > maximumBlockHistory) {
        return std::unexpected{CheckpointEncodingFailure{CursorError::InvalidCheckpoint}};
    }
    bytes = bytes.subspan(checkpointHeaderSize);
    std::vector<CheckpointBlock> blocks;
    blocks.reserve(count);
    for (std::size_t index{}; index < count; ++index) {
        if (bytes.size() < checkpointBlockSize) {
            return std::unexpected{CheckpointEncodingFailure{CheckpointEncodingError::InvalidSize}};
        }
        const BlockPosition position{
            chain, readInteger(bytes.first<8>()), readHash(bytes.subspan<8, 32>())};
        const BlockHeader header{position, readHash(bytes.subspan<40, 32>())};
        const auto logCount = readInteger(bytes.subspan<72, 2>());
        if (logCount > maximumLogsPerBlock) {
            return std::unexpected{CheckpointEncodingFailure{CursorError::LogLimit}};
        }
        bytes = bytes.subspan(checkpointBlockSize);
        if (logCount > bytes.size() / checkpointLogSize) {
            return std::unexpected{CheckpointEncodingFailure{CheckpointEncodingError::InvalidSize}};
        }
        CheckpointBlock block{header, {}};
        block.logs.reserve(static_cast<std::size_t>(logCount));
        for (std::uint64_t logIndex{}; logIndex < logCount; ++logIndex) {
            block.logs.push_back(
                {position, readHash(bytes.first<32>()), readInteger(bytes.subspan<32, 8>())});
            bytes = bytes.subspan(checkpointLogSize);
        }
        blocks.push_back(std::move(block));
    }
    if (!bytes.empty()) {
        return std::unexpected{CheckpointEncodingFailure{CheckpointEncodingError::TrailingBytes}};
    }
    const auto validated = BlockLogCursor::restore(chain, blocks);
    if (!validated) {
        return std::unexpected{CheckpointEncodingFailure{validated.error()}};
    }
    return blocks;
}

ReplayCommitter::ReplayCommitter(BlockLogCursor cursor, CheckpointStore& store) noexcept
    : m_cursor{std::move(cursor)}, m_store{store}
{
}

auto ReplayCommitter::apply(const BlockHeader& header, std::span<const LogPosition> logs)
    -> std::expected<Observation, ReplayFailure>
{
    if (m_requiresReload) {
        return std::unexpected{ReplayFailure{CommitError::ReloadRequired}};
    }
    if (m_cursor.failure()) {
        return std::unexpected{ReplayFailure{CursorError::RecoveryRequired}};
    }
    auto candidate = BlockLogCursor{std::make_unique<BlockLogCursor::State>(*m_cursor.m_state)};
    const auto observed = candidate.observe(header, logs);
    if (!observed) {
        m_cursor.m_state->fault = observed.error();
        return std::unexpected{ReplayFailure{observed.error()}};
    }
    if (*observed == Observation::Duplicate) {
        return *observed;
    }
    const auto committed = publish(CheckpointChange::Advance, std::move(candidate));
    if (!committed) {
        return std::unexpected{committed.error()};
    }
    return *observed;
}

void ReplayCommitter::interrupt() noexcept
{
    m_cursor.interrupt();
}

auto ReplayCommitter::recover(
    std::uint64_t canonicalTipHeight, std::span<const BlockHeader> descending)
    -> std::expected<std::size_t, ReplayFailure>
{
    if (m_requiresReload) {
        return std::unexpected{ReplayFailure{CommitError::ReloadRequired}};
    }
    const auto plan = m_cursor.planRecovery(canonicalTipHeight, descending);
    if (!plan) {
        return std::unexpected{ReplayFailure{plan.error()}};
    }
    auto candidate = BlockLogCursor{std::make_unique<BlockLogCursor::State>(*m_cursor.m_state)};
    const auto discarded = candidate.rewind(plan->ancestor);
    if (!discarded) {
        return std::unexpected{ReplayFailure{discarded.error()}};
    }
    const auto committed = publish(CheckpointChange::Rollback, std::move(candidate));
    if (!committed) {
        return std::unexpected{committed.error()};
    }
    return *discarded;
}

auto ReplayCommitter::publish(CheckpointChange change, BlockLogCursor candidate)
    -> std::expected<void, ReplayFailure>
{
    const auto before = m_cursor.snapshot();
    if (!before) {
        return std::unexpected{ReplayFailure{before.error()}};
    }
    const auto after = candidate.checkpoint();
    if (!after) {
        return std::unexpected{ReplayFailure{after.error()}};
    }
    const auto outcome = m_store.commit(change, *before, *after);
    switch (outcome) {
    case CommitOutcome::Committed:
        m_cursor = std::move(candidate);
        return {};
    case CommitOutcome::NotCommitted:
        return std::unexpected{ReplayFailure{CommitError::NotCommitted}};
    case CommitOutcome::Conflict:
        m_requiresReload = true;
        m_cursor.interrupt();
        return std::unexpected{ReplayFailure{CommitError::Conflict}};
    case CommitOutcome::Unknown:
        break;
    }
    // Unrecognized adapter values are also indeterminate.
    m_requiresReload = true;
    m_cursor.interrupt();
    return std::unexpected{ReplayFailure{CommitError::Unknown}};
}

auto ReplayCommitter::tip() const noexcept -> std::optional<BlockHeader>
{
    return m_cursor.tip();
}

bool ReplayCommitter::requiresReload() const noexcept
{
    return m_requiresReload;
}

}
