module;

#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>

export module onchain.payment.x402;

import onchain.core;

export namespace onchain::payment::x402 {

/** @brief Borrowed projection of one x402 V2 accepted option and its resource.
 * @note The caller must retain backing text until validate returns. This is not
 * a JSON or HTTP decoder. Unknown fields and extensions require separate checks.
 */
struct RequirementFields final {
    std::uint32_t version{};
    std::string_view resource{};
    std::string_view scheme{};
    std::string_view network{};
    std::string_view amount{};
    std::string_view asset{};
    std::string_view payTo{};
    std::uint64_t maxTimeoutSeconds{};
    std::optional<std::string_view> assetTransferMethod{};
    std::optional<std::string_view> paymentFlow{};
    std::string_view domainName{};
    std::string_view domainVersion{};
};

/** @brief Caller-selected acceptance constraints; not authorization or chain proof.
 * @note Resource and EIP-712 domain strings are borrowed for the call only.
 * Resource identity is compared byte-for-byte, not interpreted as a URL.
 */
struct Policy final {
    core::UInt256 chainId{};
    core::Address asset{core::Address::Bytes{}};
    core::Address recipient{core::Address::Bytes{}};
    core::UInt256 maximumAmount{};
    std::uint32_t maximumTimeoutSeconds{};
    std::string_view resource{};
    std::string_view domainName{};
    std::string_view domainVersion{};
};

/** @brief Owning passive result for the exact EVM EIP-3009 authorization profile.
 * @note Mutable data record, not a proof of validity, approval or signing authority.
 * Any later use must validate against current caller policy and network evidence.
 */
struct Requirement final {
    core::UInt256 chainId;
    core::Address asset;
    core::Address recipient;
    core::UInt256 amount;
    std::uint32_t maxTimeoutSeconds{};
    std::string resource;
    std::string domainName;
    std::string domainVersion;
};

/** @brief Local policy, profile or field-validation failure. */
enum class Error {
    InvalidPolicy,
    UnsupportedVersion,
    UnsupportedScheme,
    UnsupportedNetwork,
    ChainMismatch,
    ResourceMismatch,
    UnsupportedTransferMethod,
    UnsupportedPaymentFlow,
    InvalidAsset,
    AssetMismatch,
    InvalidRecipient,
    RecipientMismatch,
    InvalidAmount,
    AmountExceedsLimit,
    InvalidTimeout,
    DomainMismatch
};

/** @brief Validate a projected option against independent caller constraints.
 * @note Base Mainnet/Sepolia only; exact, EIP-3009, authorization flow.
 * Omitted method/flow use protocol defaults; explicit empty values fail.
 * Positive canonical raw amount, positive bounded timeout, nonzero addresses,
 * and exact resource/domain matching are required. SDK-local ASCII limits:
 * resource 2048 bytes (no whitespace/control), domain fields 128 bytes.
 * Does not parse JSON/URLs, verify deployed token/domain, authorize or sign,
 * check balances, perform I/O, or approve payment. Allocation may throw.
 */
[[nodiscard]] auto validate(
    const RequirementFields& fields, const Policy& policy) -> std::expected<Requirement, Error>;

}
