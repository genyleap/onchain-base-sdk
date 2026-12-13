module;

#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <string_view>
#include <variant>

export module onchain.payment.x402.http;

import onchain.encoding.base64;
import onchain.payment.x402;
import onchain.payment.x402.json;
import onchain.transport.http;

export namespace onchain::payment::x402::http {

/** @brief Borrowed field from a complete, independently parsed HTTP response.
 * @note The adapter must retain separate occurrences, not collapse duplicates.
 */
struct Header final {
    std::string_view name{};
    std::string_view value{};
};

inline constexpr std::size_t maximumHeaderCount{128};
inline constexpr std::size_t maximumHeaderBytes{32 * 1024};

enum class Error {
    UnexpectedStatus,
    HeaderLimit,
    MissingPaymentRequired,
    DuplicatePaymentRequired,
    MissingPaymentResponse,
    DuplicatePaymentResponse
};

using Failure = std::variant<Error, encoding::base64::Error, json::Failure>;

/** @brief Validate one PAYMENT-REQUIRED field on a caller-observed HTTP 402.
 * @note Case-insensitive ASCII field name. Accept boundary SP/HTAB only;
 * reject duplicate fields and noncanonical Base64. Count all field names and
 * values toward the local byte budget. Caller owns HTTP parsing, origin
 * authentication and trusted policy. No request, retry, signing or payment.
 */
[[nodiscard]] auto decodeRequired(std::uint16_t status, std::span<const Header> headers,
                                  const Policy& policy) -> std::expected<Requirement, Failure>;

/** @brief Project an owning HTTP response through the same passive x402 validator.
 * @note Borrow the response and policy only during the call. Preserve every
 * initial header occurrence; ignore the body. No authentication or approval
 * is implied by a Response object. The returned Requirement owns its data.
 * Allocation may throw while decoding the header.
 */
[[nodiscard]] auto decodeRequired(const transport::http::Response& response,
                                  const Policy& policy) -> std::expected<Requirement, Failure>;

/** @brief A remote settlement claim and its independent final HTTP status. */
struct SettlementResponse final {
    std::uint16_t httpStatus{};
    json::SettlementReport report{};
};

/** @brief Preserve HTTP, Base64 and settlement decoder failures. */
using SettlementFailure = std::variant<Error, encoding::base64::Error, json::SettlementFailure>;

/** @brief Decode one PAYMENT-RESPONSE field on a complete final HTTP response.
 * @note Preserve status 200–599 independently of the remote claim: an HTTP
 * error does not establish that funds did not move. No body interpretation,
 * request correlation, origin authentication, confirmation or retry authority.
 * Same field count/byte budget and canonical Base64 as decodeRequired.
 * Inputs borrowed synchronously; the result owns all data. May allocate.
 */
[[nodiscard]] auto decodeResponse(std::uint16_t status, std::span<const Header> headers,
                                  const json::SettlementPolicy& policy)
    -> std::expected<SettlementResponse, SettlementFailure>;

/** @brief Project an owning HTTP response with all initial header occurrences.
 * @note Same passive semantics as the raw header overload.
 */
[[nodiscard]] auto decodeResponse(const transport::http::Response& response,
                                  const json::SettlementPolicy& policy)
    -> std::expected<SettlementResponse, SettlementFailure>;

}
