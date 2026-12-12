module;

#include <expected>
#include <variant>
#include <vector>

export module onchain.evm.events.rpc;

import onchain.core;
import onchain.evm.events;
import onchain.rpc.codec;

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

}
