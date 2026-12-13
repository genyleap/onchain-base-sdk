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
    DuplicatePaymentRequired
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

}
