module;

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <string>
#include <variant>
#include <vector>

export module onchain.encoding.abi;

import onchain.core;

export namespace onchain::encoding::abi {

/** @brief Owning encoded ABI data. */
using Bytes = std::vector<std::uint8_t>;

/** @brief ABI word or bytes32 value; 32 bytes in wire order. */
using Word = std::array<std::uint8_t, 32>;

/** @brief Maximum complete tuple encoding size in bytes. */
inline constexpr std::size_t maximumEncodedSize{1024 * 1024};

/** @brief Maximum parameters per flat tuple. */
inline constexpr std::size_t maximumParameterCount{4096};

/** @brief Supported Solidity ABI types; arrays and nested tuples are not yet supported. */
enum class Type {
    UInt256,
    Address,
    Bool,
    Bytes32,
    DynamicBytes
};

/** @brief Owning, explicitly typed flat tuple value. */
using Value = std::variant<core::UInt256, core::Address, bool, Word, Bytes>;

/** @brief Owning ordered tuple values. */
using Values = std::vector<Value>;

/** @brief Recoverable format, schema or resource violation. */
enum class Error {
    SizeLimit,
    InvalidType,
    Truncated,
    NonCanonical,
    TrailingData
};

/**
 * @brief Encode a flat tuple of the supported ABI types in strict mode.
 * @param values Borrowed only for the call; no retained references.
 * @return Owning ABI parameter data without a function selector.
 * @note Allocation failures may propagate as exceptions.
 */
[[nodiscard]] auto encode(std::span<const Value> values) -> std::expected<Bytes, Error>;

/**
 * @brief Decode strict canonical ABI parameter data for the supplied schema.
 * @param types Ordered expected parameter types.
 * @param encoded Complete tuple encoding without a selector.
 * @return Owning values or a typed failure; rejects gaps, aliases and nonzero padding.
 * @note Input spans are borrowed only for this call. Allocation failures may propagate.
 */
[[nodiscard]] auto decode(std::span<const Type> types, std::span<const std::uint8_t> encoded)
    -> std::expected<Values, Error>;

/** @brief Schema-driven elementary ABI types. */
enum class ScalarKind {
    Unsigned,
    Signed,
    Address,
    Bool,
    FixedBytes,
    DynamicBytes,
    String,
    FixedPoint,
    UnsignedFixedPoint,
    Function
};

/**
 * @brief Elementary schema: integer bit width, fixed-byte length, or zero for other kinds.
 * @note Integer widths are multiples of eight from 8 to 256; fixed bytes are 1 to 32.
 * Fixed-point schemas use makeFixedPointType; width stores byte width in the high byte
 * and decimal scale in the low byte. Function uses width zero.
 */
struct ScalarType final {
    ScalarKind kind{};
    std::uint16_t width{};
};

/**
 * @brief Construct a fixed/ufixed schema with explicit bit width and decimal places.
 * @note Values are exact scaled integers (SignedWord or UInt256), not floating point.
 */
[[nodiscard]] auto makeFixedPointType(
    ScalarKind kind,
    std::uint16_t bits,
    std::uint16_t decimals) noexcept -> std::expected<ScalarType, Error>;

/** @brief Validate the kind/width combination without inspecting a value. */
[[nodiscard]] bool isValidScalarType(ScalarType type) noexcept;

/** @brief Exact sign-extended 256-bit two's-complement representation. */
struct SignedWord final {
    Word bytes{};

    [[nodiscard]] bool operator==(const SignedWord&) const noexcept = default;
};

/** @brief Owning scalar value; fixed and dynamic bytes are distinguished by schema. */
using ScalarValue =
    std::variant<core::UInt256, SignedWord, core::Address, bool, Bytes, std::string>;

/** @brief Owning ordered scalar values. */
using ScalarValues = std::vector<ScalarValue>;

/**
 * @brief Encode an explicitly typed flat tuple, including all integer and fixed-byte widths.
 * @note UTF-8 strings must be valid. Inputs are borrowed for the call only.
 * Allocation failures may propagate. The legacy encode/decode API remains unchanged.
 */
[[nodiscard]] auto encodeScalars(
    std::span<const ScalarType> types,
    std::span<const ScalarValue> values) -> std::expected<Bytes, Error>;

/**
 * @brief Decode a strict canonical scalar tuple with explicit widths and UTF-8 validation.
 * @return Owning values; signed values are sign-extended to 256 bits.
 * @note Inputs are borrowed only for this call. Allocation failures may propagate.
 */
[[nodiscard]] auto decodeScalars(
    std::span<const ScalarType> types,
    std::span<const std::uint8_t> encoded) -> std::expected<ScalarValues, Error>;

}
