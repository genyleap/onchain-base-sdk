module;

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

export module onchain.base.denim;

import onchain.core;
import onchain.evm.events;
import onchain.evm.events.rpc;
import onchain.rpc.codec;

export namespace onchain::base::denim {

/** @brief Provider-observed canonical block header; not consensus or finality proof. */
struct TimedHeader final {
    evm::events::BlockHeader header;
    std::uint64_t timestampSeconds;
    std::optional<std::uint64_t> timestampMilliseconds;
};

enum class Error {
    UnsupportedChain,
    InvalidIdentity,
    InvalidTimestamp,
    MissingMilliseconds,
    NonAdjacent,
    InvalidCadence,
    ConflictingTimestamp,
    RecoveryRequired,
    BlockMismatch,
    TransactionMismatch
};

using Failure = std::variant<Error, evm::events::rpc::Failure, onchain::rpc::codec::Error>;

/** @brief Decode standard block/newHeads result with optional Denim timestampMs.
 * @note No inference of milliseconds from block height or whole seconds.
 * Caller authenticates the endpoint, chain and request/notification correlation.
 */
[[nodiscard]] auto decodeHeader(const core::UInt256& chain,
    const onchain::rpc::codec::Success& result) -> std::expected<TimedHeader, Failure>;

/** @brief Validate an adjacent post-Denim pair, including exact 200ms progression.
 * @note Both timestamps must be independently observed. Not a consensus proof;
 * caller establishes activation and canonical membership. Use existing BlockCursor
 * for duplicate/gap/fork detection and recovery.
 */
[[nodiscard]] auto validateAdjacent(
    const TimedHeader& parent, const TimedHeader& child) noexcept -> std::expected<void, Error>;

/** @brief Passive canonical read/subscription plan, not a network operation. */
struct Request final {
    std::string_view method;
    std::string params;
};

[[nodiscard]] auto subscribeHeads() -> Request;
[[nodiscard]] auto latestBlock() -> Request;
[[nodiscard]] auto blockByHash(const core::Hash256& hash) -> std::expected<Request, Error>;

using StreamFailure = std::variant<Error, evm::events::CursorError, Failure>;

/** @brief Bounded post-Denim header continuity, composing the existing BlockCursor.
 * @note All accepted headers require exact millisecond metadata. First fault
 * freezes advancement. Caller authenticates subscription, blocks and recovery
 * ancestor; no transport, implicit rollback, durable commit or finality proof.
 */
class TimedCursor final {
public:
    [[nodiscard]] static auto start(
        const TimedHeader& anchor) noexcept -> std::expected<TimedCursor, StreamFailure>;

    [[nodiscard]] auto observe(
        const TimedHeader& header) noexcept -> std::expected<evm::events::Observation, StreamFailure>;

    /** @brief Consume a caller-correlated newHeads notification result. */
    [[nodiscard]] auto observe(
        const onchain::rpc::codec::Success& result) -> std::expected<evm::events::Observation, StreamFailure>;

    /** @brief Freeze after transport interruption; preserve the first fault. */
    void interrupt() noexcept;

    /** @brief Rewind only after caller authenticates ancestor and rolls back effects. */
    [[nodiscard]] auto rewind(
        const evm::events::BlockPosition& ancestor) noexcept -> std::expected<std::size_t, StreamFailure>;

    [[nodiscard]] auto tip() const noexcept -> TimedHeader;
    [[nodiscard]] auto failure() const noexcept -> std::optional<StreamFailure>;

private:
    explicit TimedCursor(const TimedHeader& anchor, evm::events::BlockCursor cursor) noexcept;
    [[nodiscard]] auto fail(
        StreamFailure error) noexcept -> std::expected<evm::events::Observation, StreamFailure>;

    evm::events::BlockCursor m_cursor;
    std::array<std::uint64_t, evm::events::maximumBlockHistory> m_times{};
    std::optional<StreamFailure> m_failure{};
};

/** @brief Header-correlated mined transaction identity; timestamp is block time. */
struct TimedTransaction final {
    TimedHeader block;
    core::Hash256 transactionHash;
    std::uint64_t transactionIndex;
};

/** @brief Match a mined transaction result against independently selected block/hash.
 * @note Reject pending/null identity; no transaction inclusion or finality proof.
 */
[[nodiscard]] auto decodeTransaction(const TimedHeader& block, const core::Hash256& expected,
    const onchain::rpc::codec::Success& result) -> std::expected<TimedTransaction, Failure>;

/** @brief Header-correlated mined log observation; preserves removal status. */
struct TimedLog final {
    TimedHeader block;
    evm::events::rpc::LogObservation log;
};

[[nodiscard]] auto decodeLog(
    const TimedHeader& block, const onchain::rpc::codec::Success& result) -> std::expected<TimedLog, Failure>;

/** @brief Complete ordered filtered log identities at the supplied block time.
 * @note Caller authenticates completeness; removed logs are not replay input.
 */
[[nodiscard]] auto decodeBlockLogs(const TimedHeader& block,
    const onchain::rpc::codec::Success& result) -> std::expected<std::vector<TimedLog>, Failure>;

}
