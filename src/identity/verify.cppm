module;

#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <string>
#include <string_view>
#include <variant>

export module onchain.identity.verify;

import onchain.core;
import onchain.identity.siwe;
import onchain.encoding.json;

export namespace onchain::identity::verify {

/** @brief Local response budget, not a service protocol limit. */
inline constexpr std::size_t maximumResponseSize{16 * 1024};

/** @brief Documented single-provider request scope. */
enum class Provider {
    X,
    Coinbase,
    Instagram,
    TikTok
};

/** @brief Explicit numeric or boolean comparison in the restricted trait catalog. */
enum class Operation {
    Equal,
    Greater,
    GreaterEqual,
    Less,
    LessEqual
};

/** @brief Caller-owned expected trait; canonical boolean or unsigned decimal value. */
struct Trait final {
    std::string_view name;
    Operation operation;
    std::string_view value;
};

/** @brief Independent backend policy; all borrowed fields live through validation. */
struct RequestPolicy final {
    siwe::Policy identity;
    Provider provider;
    std::string_view action;
    std::span<const Trait> traits;
};

/** @brief Local policy and resource validation failure. */
enum class RequestError {
    SizeLimit,
    InvalidPolicy,
    InvalidResources,
    ResourceMismatch
};

using RequestFailure = std::variant<RequestError, siwe::Error>;

/**
 * @brief Validate the restricted SIWE prefix and exact Verify resource set.
 * @note Requires a single final Resources section, one provider and action,
 * and exactly the expected boolean/integer traits. Order is immaterial;
 * duplicates and unknown entries fail. No optional statement, fractional
 * timestamp or string traits in this profile. Original full bytes are owned
 * by the returned passive message, which is NOT signature verification.
 * Caller must verify the complete original signature and consume replay
 * state before backend dispatch. No credentials, I/O or authorization.
 */
[[nodiscard]] auto validateRequest(std::string_view input, const RequestPolicy& policy)
    -> std::expected<siwe::Message, RequestFailure>;

/** @brief Independently selected expected wallet and action. */
struct Policy final {
    core::Address wallet;
    std::string_view action;
};

/** @brief Untrusted successful service report, not authorization or proof of uniqueness. */
struct TokenReport final {
    core::Address wallet;
    std::string action;
    std::string token;
};

/** @brief Documented negative service reports, never equivalent to a successful token. */
enum class Rejection {
    VerificationNotFound,
    TraitsNotSatisfied,
    Unauthorized
};

using Report = std::variant<TokenReport, Rejection>;

/** @brief Local projection and correlation failures. */
enum class Error {
    SizeLimit,
    InvalidPolicy,
    UnsupportedStatus,
    InvalidSchema,
    WalletMismatch,
    ActionMismatch
};

using Failure = std::variant<Error, encoding::json::Error>;

/**
 * @brief Decode a bounded Base Verify token response against independent expectations.
 * @note Caller owns authenticated backend transport, SIWE resource/trait policy,
 * signature verification and atomic replay/claim consumption. This function does
 * not issue a request, verify a token's authenticity or grant any privileges.
 * No credentials, logging, retry or redirect. Borrow input and policy only during
 * decoding; successful reports own text. Allocation exceptions may propagate.
 */
[[nodiscard]] auto decodeResponse(std::uint16_t status, std::string_view body, const Policy& policy)
    -> std::expected<Report, Failure>;

}
