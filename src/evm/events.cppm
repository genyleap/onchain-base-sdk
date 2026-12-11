module;

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>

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
    RecoveryRequired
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
    [[nodiscard]] auto size() const noexcept -> std::size_t;
    [[nodiscard]] auto failure() const noexcept -> std::optional<CursorError>;

private:
    explicit BlockCursor(const BlockHeader& anchor) noexcept;

    std::array<std::optional<BlockHeader>, maximumBlockHistory> m_history{};
    std::size_t m_size{1};
    std::optional<CursorError> m_failure{};
};

}
