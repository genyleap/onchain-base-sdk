module;

#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <vector>

export module onchain.encoding.rlp;

export namespace onchain::encoding::rlp {

/** @brief Owning RLP byte sequence. */
using Bytes = std::vector<std::uint8_t>;

/** @brief Maximum payload supported by the initial byte-string codec. */
inline constexpr std::size_t maximumPayloadSize{1024 * 1024};

/** @brief Recoverable wire-format or resource limit violation. */
enum class Error {
    Truncated,
    NonCanonical,
    TrailingData,
    UnexpectedList,
    SizeLimit
};

/**
 * @brief Encode one byte string using canonical Ethereum RLP.
 * @param bytes Borrowed only during the call.
 * @return Owning serialized bytes, or SizeLimit.
 * @note Allocation failure may propagate as an exception.
 */
[[nodiscard]] auto encodeBytes(std::span<const std::uint8_t> bytes) -> std::expected<Bytes, Error>;

/**
 * @brief Decode exactly one canonical RLP byte string, not a list.
 * @param encoded Borrowed only during the call.
 * @return Owning payload or a typed error; rejects trailing bytes and oversized input.
 * @note Allocation failure may propagate as an exception.
 */
[[nodiscard]] auto decodeBytes(std::span<const std::uint8_t> encoded)
    -> std::expected<Bytes, Error>;

}
