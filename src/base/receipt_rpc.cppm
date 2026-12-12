module;

#include <expected>
#include <optional>
#include <variant>

export module onchain.base.receipt.rpc;

import onchain.core;
import onchain.rpc.codec;

export namespace onchain::base::receipt::rpc {

/** @brief Explicit type-2 receipt fee observation, not proof of inclusion or finality. */
struct FeeObservation final {
    core::UInt256 chainId;
    core::Hash256 transactionHash;
    core::Hash256 blockHash;
    core::UInt256 blockNumber;
    core::UInt256 gasUsed;
    core::UInt256 effectiveGasPrice;
    core::UInt256 l1Fee;
    bool succeeded;
};

enum class Error {
    UnsupportedChain,
    InvalidIdentity,
    TransactionMismatch,
    UnsupportedType,
    InvalidQuantity,
    InvalidStatus
};

using Failure = std::variant<Error, onchain::rpc::codec::Error>;

/** @brief Decode the correlated eth_getTransactionReceipt result for a type-2 transaction.
 * @note Chain is caller-attested; null is absence, not failure or evidence of dropping.
 * Requires explicit gasUsed, effectiveGasPrice and l1Fee. No implied zero or fee formula,
 * total fee, operator charge, canonicality, refund or independent consensus claim.
 */
[[nodiscard]] auto decodeFees(const core::UInt256& chain,
    const core::Hash256& expectedTransaction, const onchain::rpc::codec::Success& result)
    -> std::expected<std::optional<FeeObservation>, Failure>;

}
