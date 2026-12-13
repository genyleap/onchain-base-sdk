module;

#include <cstddef>
#include <expected>
#include <string_view>
#include <variant>

export module onchain.payment.x402.json;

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

}
