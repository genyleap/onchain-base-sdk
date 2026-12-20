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

/** @brief Maximum payload of a single encoded item. */
inline constexpr std::size_t maximumPayloadSize{1024 * 1024};

/** @brief Maximum nested list levels, including the outer list. */
inline constexpr std::size_t maximumNestingDepth{32};

/** @brief Maximum items in one tree, including its root. */
inline constexpr std::size_t maximumItemCount{65536};

/** @brief Canonically encoded immediate children of a list. */
using EncodedItems = std::vector<Bytes>;

/** @brief Recoverable wire-format or resource limit violation. */
enum class Error {
    Truncated,
    NonCanonical,
    TrailingData,
    UnexpectedList,
    SizeLimit,
    UnexpectedBytes,
    DepthLimit,
    ItemLimit
};

/**
 * @brief Encode one byte string using canonical Ethereum RLP.
 * @param bytes Borrowed only during the call.
 * @return Owning serialized bytes, or SizeLimit.
 * @note Allocation failure may propagate as an exception.
 */
[[nodiscard]] std::expected<Bytes, Error> encodeBytes(std::span<const std::uint8_t> bytes);

/**
 * @brief Decode exactly one canonical RLP byte string, not a list.
 * @param encoded Borrowed only during the call.
 * @return Owning payload or a typed error; rejects trailing bytes and oversized input.
 * @note Allocation failure may propagate as an exception.
 */
[[nodiscard]] std::expected<Bytes, Error> decodeBytes(std::span<const std::uint8_t> encoded);

/**
 * @brief Encode a list of complete canonical RLP items, validating all descendants.
 * @param items Borrowed encoded child items; no retained views.
 * @return Owning encoded list or typed format/resource failure.
 */
[[nodiscard]] std::expected<Bytes, Error> encodeList(std::span<const Bytes> items);

/**
 * @brief Decode one complete canonical list, validating all descendants.
 * @return Owning encoded immediate children, including their item prefixes.
 */
[[nodiscard]] std::expected<EncodedItems, Error> decodeList(std::span<const std::uint8_t> encoded);

/**
 * @brief Encode a big-endian unsigned integer of up to 32 input bytes.
 * @note Leading zero padding is removed; zero encodes as an empty string.
 */
[[nodiscard]] std::expected<Bytes, Error> encodeUnsigned(std::span<const std::uint8_t> bigEndian);

/**
 * @brief Decode a canonical unsigned integer up to 256 bits.
 * @return Minimal big-endian bytes (empty for zero); rejects leading zeros.
 */
[[nodiscard]] std::expected<Bytes, Error> decodeUnsigned(std::span<const std::uint8_t> encoded);
}
