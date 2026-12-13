module;

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <variant>

export module onchain.payment.x402.json;

import onchain.core;
import onchain.encoding.json;
import onchain.payment.x402;

export namespace onchain::payment::x402::json {

/** @brief Local limit on decoded PaymentRequired JSON, not a protocol limit. */
inline constexpr std::size_t maximumMessageSize{16 * 1024};

/** @brief Wire projection errors, distinct from JSON syntax and policy failures. */
enum class Error {
    SizeLimit,
    InvalidSchema,
    UnsupportedField,
    UnsupportedOptions,
    UnsupportedExtensions
};

/** @brief Preserve the failure's owning layer. */
using Failure = std::variant<Error, encoding::json::Error, x402::Error>;

/** @brief Decode and validate one complete PaymentRequired JSON object.
 * @note Restricted V2 exact EVM profile: exactly one accepts option, no
 * nonempty extensions, no unknown fields. Resource supports url, description
 * and mimeType; top-level error is optional text. No type coercion.
 * Input and independently established policy are borrowed during this call;
 * the returned passive requirement owns its strings. This is neither a
 * base64/HTTP decoder nor payment authorization. Allocation may throw.
 */
[[nodiscard]] auto decode(std::string_view input, const Policy& policy)
    -> std::expected<Requirement, Failure>;

/** @brief Independent expected values for a passive settlement report. */
struct SettlementPolicy final {
    core::UInt256 chainId{};
    core::Address payer{core::Address::Bytes{}};
    core::UInt256 amount{};
};

/** @brief Remote claims only, never proof of settlement or permission to retry. */
enum class SettlementStatus {
    ReportedSuccess,
    ReportedFailure,
    Pending
};

/** @brief Owning untrusted settlement report; absent optional fields stay absent. */
struct SettlementReport final {
    SettlementStatus status{SettlementStatus::ReportedFailure};
    core::UInt256 chainId{};
    std::optional<core::Hash256> transaction{};
    std::optional<core::Address> payer{};
    std::optional<core::UInt256> amount{};
    std::optional<std::string> errorReason{};
    std::optional<std::string> errorMessage{};
};

/** @brief Settlement-specific policy and consistency failures. */
enum class SettlementError {
    InvalidPolicy,
    NetworkMismatch,
    InvalidTransaction,
    InvalidPayer,
    PayerMismatch,
    InvalidAmount,
    AmountMismatch,
    InconsistentStatus
};

/** @brief Preserve wire, structural JSON and settlement-specific errors. */
using SettlementFailure = std::variant<Error, encoding::json::Error, SettlementError>;

/** @brief Decode a complete V2 EVM SettlementResponse with independent policy.
 * @note Base Mainnet/Sepolia only. Success and settlement_pending require a
 * nonzero transaction hash. Success cannot include error fields. Optional
 * payer/amount, when present, must match the independent expected values.
 * Unknown fields/nonempty extensions are unsupported. Text is untrusted;
 * no chain query, confirmation, delivery evidence, payment or retry.
 * Inputs borrowed synchronously; output owns all data. Allocation may throw.
 */
[[nodiscard]] auto decodeSettlement(std::string_view input, const SettlementPolicy& policy)
    -> std::expected<SettlementReport, SettlementFailure>;

/** @brief Independently established exact values from a reviewed authorization.
 * @note requirement.maximumAmount and maximumTimeoutSeconds are exact expected
 * values here, not merely ceilings. signature is the independently verified
 * 65-byte EVM wire signature, not a value extracted from the input.
 * Caller owns all borrowed text for the duration of validation.
 */
struct PayloadExpectation final {
    Policy requirement{};
    core::Address payer{core::Address::Bytes{}};
    core::Hash256 nonce{core::Hash256::Bytes{}};
    std::uint64_t validAfter{};
    std::uint64_t validBefore{};
    std::string_view signature{};
};

/** @brief Passive payload-specific mismatch or structural failure. */
enum class PayloadError {
    InvalidExpectation,
    RequirementMismatch,
    InvalidAuthorization,
    AuthorizationMismatch,
    InvalidSignature,
    SignatureMismatch
};

using PayloadFailure = std::variant<Failure, PayloadError>;

/** @brief Compare a bounded V2 exact EIP-3009 PaymentPayload to independent values.
 * @note Resource is required by this local profile. Unknown fields and nonempty
 * extensions are rejected. Signature comparison is structural only (65 bytes,
 * nonzero r/s, recovery byte 27/28); scalar/low-S and authenticity must already
 * have been checked independently. No freshness, approval, chain or replay proof.
 * No returned signature, serialization, signer, I/O or submission. May allocate.
 */
[[nodiscard]] auto validatePayload(std::string_view input, const PayloadExpectation& expected)
    -> std::expected<void, PayloadFailure>;

}
