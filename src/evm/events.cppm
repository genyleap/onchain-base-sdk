module;

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <memory>
#include <optional>
#include <span>
#include <variant>
#include <vector>

export module onchain.evm.events;

import onchain.core;

export namespace onchain::evm::events {

/** @brief Provider-attested block identity, not proof of canonicality or finality. */
struct BlockPosition final {
    core::UInt256 chainId;
    std::uint64_t number;
    core::Hash256 hash;

    [[nodiscard]] auto operator==(const BlockPosition&) const noexcept -> bool = default;
};

/** @brief Observed block identity with the parent link needed for sequential indexing. */
struct BlockHeader final {
    BlockPosition position;
    core::Hash256 parentHash;

    [[nodiscard]] auto operator==(const BlockHeader&) const noexcept -> bool = default;
};

/** @brief Log identity within a particular chain and block, including a distinct fork identity. */
struct LogPosition final {
    BlockPosition block;
    core::Hash256 transactionHash;
    std::uint64_t logIndex;

    [[nodiscard]] auto operator==(const LogPosition&) const noexcept -> bool = default;
};

inline constexpr std::size_t maximumBlockHistory{64};

enum class CursorError {
    InvalidChain,
    ChainMismatch,
    Gap,
    Fork,
    ConflictingHeader,
    HistoryUnavailable,
    RecoveryRequired,
    InvalidLogPosition,
    LogOrder,
    LogLimit,
    ConflictingLogs,
    InvalidRecoveryPath,
    RecoveryPathIncomplete,
    InvalidCheckpoint
};

enum class Observation {
    Advanced,
    Duplicate
};

/**
 * @brief Bounded in-memory continuity cursor for one explicitly selected chain.
 * @note Serialize access. Caller authenticates headers and only observes a block
 * after processing its events as required by the application. No durable commit,
 * canonicality/finality proof, network, event deduplication, or automatic rewind.
 * Retains up to 64 complete headers (including the tip), without heap allocation.
 * A failed observation freezes progress and preserves its first typed cause.
 */
class BlockCursor final {
public:
    /** @brief Start at a caller-attested complete header on a nonzero chain. */
    [[nodiscard]] static auto start(const BlockHeader& anchor) noexcept
        -> std::expected<BlockCursor, CursorError>;

    /** @brief Accept an exact retained duplicate or the next parent-linked block. */
    [[nodiscard]] auto observe(const BlockHeader& header) noexcept
        -> std::expected<Observation, CursorError>;

    /**
     * @brief Explicitly rewind to a retained, caller-attested common ancestor.
     * @return Number of discarded headers. Zero permits recovery from a gap at the tip.
     * @note Caller must roll back affected effects and establish the ancestor's
     * canonicality externally. Failure leaves all state unchanged. Successful
     * rewind clears a continuity fault; never restores discarded history.
     */
    [[nodiscard]] auto rewind(const BlockPosition& ancestor) noexcept
        -> std::expected<std::size_t, CursorError>;

    [[nodiscard]] auto tip() const noexcept -> BlockHeader;
    [[nodiscard]] auto oldest() const noexcept -> BlockPosition;
    /** @brief Copy a retained header at the given height, if present. */
    [[nodiscard]] auto retainedHeader(std::uint64_t height) const noexcept
        -> std::optional<BlockHeader>;
    [[nodiscard]] auto size() const noexcept -> std::size_t;
    [[nodiscard]] auto failure() const noexcept -> std::optional<CursorError>;

private:
    explicit BlockCursor(const BlockHeader& anchor) noexcept;

    std::array<std::optional<BlockHeader>, maximumBlockHistory> m_history{};
    std::size_t m_size{1};
    std::optional<CursorError> m_failure{};
};

/** @brief Passive rollback recommendation; caller attests and commits external rollback. */
struct RecoveryPlan final {
    BlockPosition ancestor;
    std::size_t discardedBlocks;
};

/** @brief Maximum log identities accepted in one complete filtered block batch. */
inline constexpr std::size_t maximumLogsPerBlock{1024};

/** @brief Owning typed checkpoint block; not a serialized storage format. */
struct CheckpointBlock final {
    BlockHeader header;
    std::vector<LogPosition> logs;
};

/**
 * @brief Bounded replay of complete, ordered log-identity batches for a single fixed filter.
 * @note Caller serializes access, attests headers and supplies the same complete filter
 * result for each block, including empty batches. Identity comparison excludes log payload.
 * This is an in-memory checkpoint, not a durable effects transaction or finality proof.
 * At most 64 blocks and 1024 identities per block are retained. Allocation failure may
 * propagate without advancement. Moved-from cursors are inert.
 */
class BlockLogCursor final {
public:
    /** @brief Start at an explicitly attested anchor with its complete log identities. */
    [[nodiscard]] static auto start(const BlockHeader& anchor, std::span<const LogPosition> logs)
        -> std::expected<BlockLogCursor, CursorError>;

    /**
     * @brief Reconstruct a bounded checkpoint on an explicitly selected chain.
     * @note Blocks must be in increasing contiguous order, with complete fixed-filter
     * log identities. The caller authenticates the checkpoint, filter and committed
     * effects. Restore always starts interrupted; attest the retained history and
     * explicitly rewind before advancing. No durable storage, payload or finality proof.
     * Allocation failure may propagate; invalid input produces no cursor.
     */
    [[nodiscard]] static auto restore(
        const core::UInt256& chain, std::span<const CheckpointBlock> blocks)
        -> std::expected<BlockLogCursor, CursorError>;

    /**
     * @brief Copy the healthy cursor's complete retained history in ascending order.
     * @note Caller must have committed the corresponding application effects.
     * Returned vectors own their contents. No serialization or storage I/O.
     * Interrupted or moved-from cursors cannot export a new checkpoint.
     */
    [[nodiscard]] auto checkpoint() const
        -> std::expected<std::vector<CheckpointBlock>, CursorError>;

    ~BlockLogCursor();
    BlockLogCursor(BlockLogCursor&& other) noexcept;
    auto operator=(BlockLogCursor&& other) noexcept -> BlockLogCursor&;
    BlockLogCursor(const BlockLogCursor&) = delete;
    auto operator=(const BlockLogCursor&) -> BlockLogCursor& = delete;

    /**
     * @brief Accept an exact retained replay or the next parent-linked complete batch.
     * @note Logs must match the block and have strictly increasing block-wide log indexes.
     * Typed failure freezes progress. Input is borrowed only for the call.
     */
    [[nodiscard]] auto observe(const BlockHeader& header, std::span<const LogPosition> logs)
        -> std::expected<Observation, CursorError>;

    /**
     * @brief Discard batches after a retained common ancestor and clear a continuity fault.
     * @note Caller must authenticate the ancestor and roll back affected external effects.
     */
    [[nodiscard]] auto rewind(const BlockPosition& ancestor) noexcept
        -> std::expected<std::size_t, CursorError>;

    /** @brief Freeze advancement after interrupted delivery; preserve the first fault. */
    void interrupt() noexcept;

    /**
     * @brief Find the highest common retained header in a descending canonical path.
     * @note Caller attests the canonical tip height and each header. Path starts at
     * min(canonicalTipHeight, retained tip height), descends by one with exact parent
     * links, and is limited to the retained window. Full path is validated before
     * returning a plan. A short nonmatching path reports RecoveryPathIncomplete;
     * exhaustion of retained history reports HistoryUnavailable. No state mutation,
     * external rollback or canonicality proof. Caller must verify retained log
     * identities/effects and serialize planning, rollback and rewind without
     * intervening observations. A deeper fork requires an external checkpoint.
     */
    [[nodiscard]] auto planRecovery(
        std::uint64_t canonicalTipHeight,
        std::span<const BlockHeader> descending) const noexcept
        -> std::expected<RecoveryPlan, CursorError>;

    /** @brief Last accepted header, or absent for a moved-from cursor. */
    [[nodiscard]] auto tip() const noexcept -> std::optional<BlockHeader>;
    /** @brief Number of retained complete block batches. */
    [[nodiscard]] std::size_t size() const noexcept;
    /** @brief First typed failure, or RecoveryRequired for a moved-from cursor. */
    [[nodiscard]] auto failure() const noexcept -> std::optional<CursorError>;

private:
    friend class ReplayCommitter;
    struct State;
    explicit BlockLogCursor(std::unique_ptr<State> state) noexcept;
    [[nodiscard]] auto snapshot() const
        -> std::expected<std::vector<CheckpointBlock>, CursorError>;

    std::unique_ptr<State> m_state;
};

/** @brief Version-one checkpoint byte limit (64 blocks, 1024 log identities each). */
inline constexpr std::size_t maximumCheckpointBytes{
    70 + maximumBlockHistory * (74 + maximumLogsPerBlock * 40)};

/** @brief Structural failures of the portable checkpoint encoding. */
enum class CheckpointEncodingError {
    InvalidSize,
    InvalidHeader,
    UnsupportedVersion,
    StreamMismatch,
    TrailingBytes
};

/** @brief Preserve cursor validation errors separately from byte format errors. */
using CheckpointEncodingFailure = std::variant<CheckpointEncodingError, CursorError>;

/**
 * @brief Encode validated checkpoint identities into the portable version-one format.
 * @note The caller supplies the expected chain and stable stream/filter identifier.
 * Output owns its bytes. Inputs are borrowed only during the call. No raw object
 * representations, payloads, authentication, checksum, encryption or storage I/O.
 * Allocation failure may propagate. The enclosing storage must protect integrity.
 */
[[nodiscard]] auto encodeCheckpoint(
    const core::UInt256& chain,
    const core::Hash256& stream,
    std::span<const CheckpointBlock> blocks)
    -> std::expected<std::vector<std::uint8_t>, CheckpointEncodingFailure>;

/**
 * @brief Decode an entire bounded checkpoint with exact expected chain and stream.
 * @note Reject unknown versions, truncation, trailing bytes, excessive counts and
 * invalid cursor history. Structural validation does not authenticate the bytes.
 * Returned blocks own identities. Use restore to begin interrupted recovery.
 */
[[nodiscard]] auto decodeCheckpoint(
    const core::UInt256& chain,
    const core::Hash256& stream,
    std::span<const std::uint8_t> bytes)
    -> std::expected<std::vector<CheckpointBlock>, CheckpointEncodingFailure>;

/** @brief Application effect transition to commit with the replacement checkpoint. */
enum class CheckpointChange {
    Advance,
    Rollback
};

/** @brief Durable outcome reported by the application-owned transaction adapter. */
enum class CommitOutcome {
    Committed,
    NotCommitted,
    Conflict,
    Unknown
};

/**
 * @brief Atomically compare and replace one stream's checkpoint and application effects.
 * @note The adapter owns storage, filter identity, payload/effect mapping and transaction
 * isolation. It must compare the entire expected checkpoint and make all effects and
 * the replacement durable in one transaction, including rollback of discarded effects.
 * Advance applies only the new tip (not retained history or evicted history).
 * Rollback reverses only blocks after the replacement tip, in reverse order.
 * A zero-block rollback still checks the expected checkpoint.
 * Committed means both effects and checkpoint are durable; NotCommitted means neither
 * changed and the expected state still holds; Conflict means the expected state no
 * longer holds; Unknown means the result cannot be established. Catch storage errors
 * and report Unknown whenever commitment is uncertain. No separate irreversible
 * side effects. Borrowed spans are valid only during the call. Do not reenter the
 * coordinator. An adapter must be independently qualified for these guarantees.
 */
class CheckpointStore {
public:
    virtual ~CheckpointStore() = default;

    [[nodiscard]] virtual auto commit(
        CheckpointChange change,
        std::span<const CheckpointBlock> expected,
        std::span<const CheckpointBlock> replacement) noexcept -> CommitOutcome = 0;
};

/** @brief Transaction failures distinguished from cursor validation failures. */
enum class CommitError {
    NotCommitted,
    Conflict,
    Unknown,
    ReloadRequired
};

using ReplayFailure = std::variant<CursorError, CommitError>;

/**
 * @brief Stage replay and recovery, publishing the cursor only after durable commit.
 * @note Exclusive serialized writer for a single fixed stream; the supplied cursor
 * must represent the authenticated committed checkpoint and effects in the store.
 * Store must outlive this object. No concurrent writes or reentrant adapter calls.
 * Conflict or Unknown is terminal: reload the authoritative checkpoint and effects
 * and construct a new coordinator. No implicit retries. Allocation can fail before
 * dispatch; there are no allocations on the coordinator's post-commit success path.
 * The adapter, not the SDK, supplies actual durability and transaction isolation.
 */
class ReplayCommitter final {
public:
    ReplayCommitter(BlockLogCursor cursor, CheckpointStore& store) noexcept;
    ReplayCommitter(const ReplayCommitter&) = delete;
    auto operator=(const ReplayCommitter&) -> ReplayCommitter& = delete;

    /** @brief Validate and commit a new batch; exact duplicate performs no write. */
    [[nodiscard]] auto apply(const BlockHeader& header, std::span<const LogPosition> logs)
        -> std::expected<Observation, ReplayFailure>;

    /** @brief Freeze advancement following interrupted delivery. */
    void interrupt() noexcept;

    /**
     * @brief Commit rollback and checkpoint together using an attested recovery path.
     * @note Caller verifies retained effects/log identities before invoking recovery.
     */
    [[nodiscard]] auto recover(
        std::uint64_t canonicalTipHeight, std::span<const BlockHeader> descending)
        -> std::expected<std::size_t, ReplayFailure>;

    /** @brief Last locally confirmed tip, possibly stale after uncertain commit. */
    [[nodiscard]] auto tip() const noexcept -> std::optional<BlockHeader>;

    /** @brief Whether authoritative reload is required before any further write. */
    [[nodiscard]] bool requiresReload() const noexcept;

private:
    [[nodiscard]] auto publish(CheckpointChange change, BlockLogCursor candidate)
        -> std::expected<void, ReplayFailure>;

    BlockLogCursor m_cursor;
    CheckpointStore& m_store;
    bool m_requiresReload{};
};

}
