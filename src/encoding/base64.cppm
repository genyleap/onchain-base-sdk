module;

#include <cstddef>
#include <expected>
#include <string>
#include <string_view>

export module onchain.encoding.base64;

export namespace onchain::encoding::base64 {

/** @brief SDK maximum decoded byte count, not an RFC limit. */
inline constexpr std::size_t maximumDecodedSize{1024 * 1024};

enum class Error {
    SizeLimit,
    InvalidLength,
    InvalidAlphabet,
    InvalidPadding,
    NonCanonical
};

/** @brief RFC 4648 standard alphabet, padded canonical encoding of arbitrary bytes.
 * @note Borrow input during the call; output owns its bytes. Allocation may throw.
 */
[[nodiscard]] std::expected<std::string, Error> encode(std::string_view bytes);

/** @brief Decode canonical padded RFC 4648 Base64; reject whitespace and URL alphabet.
 * @note Empty input is valid. Reject nonzero unused bits, misplaced padding,
 * and output exceeding the caller's limit (which may not exceed the SDK limit).
 * Output is binary-safe owning storage; allocation may throw.
 */
[[nodiscard]] std::expected<std::string, Error> decode(
    std::string_view encoded, std::size_t decodedLimit = maximumDecodedSize);
}
