module;

#include <cstdint>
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
    InvalidStatus,
    IncompleteOperatorParameters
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

/** @brief Explicit receipt operator parameters, in protocol-width units. */
struct OperatorParameters final {
    std::uint32_t scalar{};
    std::uint64_t constant{};
};

/** @brief Correlated receipt and optional explicit operator parameter pair. */
struct ExtendedFeeObservation final {
    FeeObservation fees;
    std::optional<OperatorParameters> operatorParameters{};
};

/**
 * @brief Decode the existing type-2 fee profile plus operator fee parameters.
 * @note Null receipt yields no observation. A missing pair is unobserved, not zero.
 * Both fields must be present together as canonical quantities of uint32/uint64
 * width; partial pairs and malformed values fail. No fork or charge inference.
 * The result owns all values; the input is borrowed only during this call.
 */
[[nodiscard]] auto decodeFeesWithOperatorParameters(const core::UInt256& chain,
    const core::Hash256& expectedTransaction, const onchain::rpc::codec::Success& result)
    -> std::expected<std::optional<ExtendedFeeObservation>, Failure>;

}
