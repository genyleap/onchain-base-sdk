module;

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <string>
#include <variant>
#include <vector>

export module onchain.encoding.abi.aggregate;

import onchain.encoding.abi;

export namespace onchain::encoding::abi::aggregate {

/** @brief Maximum schema/value depth, including the root tuple. */
inline constexpr std::size_t maximumDepth{32};

/** @brief Maximum schema nodes or expanded value nodes, including the root. */
inline constexpr std::size_t maximumNodes{4096};

/** @brief ABI type tree node category. */
enum class Kind {
    Scalar,
    Tuple,
    FixedArray,
    DynamicArray
};

/**
 * @brief Owning ABI schema tree; the root of a parameter list is a Tuple.
 * @note Scalar nodes require a valid scalar type, zero count and no children.
 * Tuple nodes require zero count. Arrays require exactly one element schema;
 * only FixedArray has a nonzero count. The scalar field is ignored for aggregates.
 */
struct Schema final {
    Kind kind{};
    ScalarType scalar{};
    std::size_t count{};
    std::vector<Schema> children{};
};

/**
 * @brief Owning ABI value tree; aggregate children are in declaration/element order.
 * @note The schema determines whether children represent a tuple or an array.
 */
struct Node final {
    using Children = std::vector<Node>;
    std::variant<ScalarValue, Children> data{};

    [[nodiscard]] constexpr bool operator==(const Node& other) const
    {
        // Bind the standard variant comparison here, not via importer-side ADL.
        return std::operator==(data, other.data);
    }
};

/**
 * @brief Encode a schema-driven parameter tuple, excluding the function selector.
 * @return Owning canonical wire bytes or typed schema/format/resource error.
 * @note Borrowed schema/value live through the call only. Allocation failures may propagate.
 */
[[nodiscard]] auto encode(const Schema& schema, const Node& value) -> std::expected<Bytes, Error>;

/**
 * @brief Decode a strict canonical parameter tuple including nested arrays and tuples.
 * @return Owning value tree; rejects gaps, overlap, padding errors and trailing bytes.
 * @note Borrowed schema/wire live through the call only. Allocation failures may propagate.
 */
[[nodiscard]] auto decode(
    const Schema& schema, std::span<const std::uint8_t> encoded) -> std::expected<Node, Error>;

}
