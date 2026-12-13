module;

#include <cstddef>
#include <cstdint>
#include <expected>
#include <string>
#include <string_view>
#include <variant>

export module onchain.identity.verify;

import onchain.core;
import onchain.encoding.json;

export namespace onchain::identity::verify {

/** @brief Local response budget, not a service protocol limit. */
inline constexpr std::size_t maximumResponseSize{16 * 1024};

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
