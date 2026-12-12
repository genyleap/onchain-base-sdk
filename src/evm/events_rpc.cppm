module;

#include <expected>
#include <memory>
#include <optional>
#include <string_view>
#include <variant>
#include <vector>

export module onchain.evm.events.rpc;

import onchain.core;
import onchain.evm.events;
import onchain.rpc.client;
import onchain.rpc.codec;
import onchain.transport;

export namespace onchain::evm::events::rpc {

/** @brief Invalid or inconsistent provider-attested event identity. */
enum class Error {
    InvalidChain,
    InvalidHeader,
    InvalidLog,
    BlockMismatch,
    RemovedLog,
    LogOrder,
    LogLimit
};

/** @brief Preserve structural JSON errors separately from event identity failures. */
using Failure = std::variant<Error, onchain::rpc::codec::Error>;

/** @brief A mined log identity and its explicit provider-reported removal flag. */
struct LogObservation final {
    LogPosition position;
    bool removed;
};

/**
 * @brief Decode an observed mined block header from a correlated RPC result.
 * @note The caller establishes chain identity and correlates the result with its request.
 * No independent verification of canonicality, block contents or finality.
 */
[[nodiscard]] auto decodeHeader(
    const core::UInt256& chain, const onchain::rpc::codec::Success& result)
    -> std::expected<BlockHeader, Failure>;

/**
 * @brief Decode a mined log identity, preserving a genuine JSON removal flag.
 * @note Accepts removed logs as observations, not as canonical replay input.
 * Pending/null identities are rejected; payload is not interpreted.
 */
[[nodiscard]] auto decodeLog(
    const core::UInt256& chain, const onchain::rpc::codec::Success& result)
    -> std::expected<LogObservation, Failure>;

/**
 * @brief Decode a complete single-block filtered log result for an attested block.
 * @note Require exact block identity, non-removed logs and strictly increasing
 * block-wide indexes. Reject the entire batch on error. The codec's JSON budgets
 * also apply and may be stricter than the event cursor's log count limit.
 * The caller attests the chain, filter and completeness, and owns payload validation.
 */
[[nodiscard]] auto decodeBlockLogs(
    const BlockPosition& block, const onchain::rpc::codec::Success& result)
    -> std::expected<std::vector<LogPosition>, Failure>;

/** @brief Owning unfiltered block identity batch, with a final provider header recheck. */
struct BlockBatch final {
    BlockHeader header;
    std::vector<LogPosition> logs;
};

/** @brief Read-session failure not attributable to JSON or transport decoding. */
enum class ReadError {
    InvalidState,
    InvalidChainReply,
    ChainMismatch,
    UnexpectedHeader,
    NoncanonicalBlock
};

using ReadFailure = std::variant<ReadError, Failure, onchain::rpc::client::Failure,
                                 onchain::rpc::codec::RemoteError>;

/** @brief Caller-driven read session phases. */
enum class ReadPhase {
    Ready,
    ChainPending,
    HeaderPending,
    LogsPending,
    CanonicalPending,
    Complete,
    Failed
};

/**
 * @brief Read a single unfiltered block by hash with a final height-based header recheck.
 * @note Exclusively borrow Client and serialize access with transport callbacks.
 * Client/transport must outlive the session and drain accepted operations even
 * after destruction. Call advance only after transport drain, or to poll a pending
 * result; it sends at most one request per call. All requests share one deadline
 * and cancellation token. No retries, partial results, automatic cursor mutation
 * or background I/O. A provider recheck is not independent canonicality/finality
 * proof. Results can become stale immediately; caller authenticates and commits
 * application effects. Oversized unfiltered blocks fail closed.
 */
class BlockReadSession final {
public:
    BlockReadSession(
        onchain::rpc::client::Client& client,
        const core::UInt256& chain,
        const core::Hash256& blockHash,
        transport::Options options) noexcept;

    BlockReadSession(const BlockReadSession&) = delete;
    auto operator=(const BlockReadSession&) -> BlockReadSession& = delete;

    /** @brief Return the owning batch once, pending (empty), or terminal failure. */
    [[nodiscard]] auto advance() -> std::expected<std::optional<BlockBatch>, ReadFailure>;

    /** @brief Current session phase; failure is terminal. */
    [[nodiscard]] auto phase() const noexcept -> ReadPhase;

private:
    struct Pending final {
        std::optional<onchain::rpc::client::Result> result;
    };

    [[nodiscard]] auto dispatch(
        std::string_view method, std::string_view params, ReadPhase next)
        -> std::expected<void, ReadFailure>;

    onchain::rpc::client::Client& m_client;
    core::UInt256 m_chain;
    core::Hash256 m_blockHash;
    transport::Options m_options;
    ReadPhase m_phase{ReadPhase::Ready};
    std::shared_ptr<Pending> m_pending{};
    std::optional<BlockHeader> m_header{};
    std::vector<LogPosition> m_logs{};
};

}
