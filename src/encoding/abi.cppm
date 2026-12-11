module;

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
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

}
