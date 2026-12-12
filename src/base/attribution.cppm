module;

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <vector>

export module onchain.base.attribution;

import onchain.core;

export namespace onchain::base::attribution {

/** @brief ERC-8021 draft PR 1209, schemas 0 and 1 (cross-chain registry layout). */
struct Registry final {
    core::UInt256 chainId;
    core::Address address;
    auto operator==(const Registry&) const noexcept -> bool = default;
};

struct Attribution final {
    std::vector<std::string> codes;
    std::optional<Registry> registry;
    auto operator==(const Attribution&) const -> bool = default;
};

struct Decoded final {
    std::size_t suffixOffset;
    Attribution attribution;
};

enum class Error {
    InvalidCode,
    SizeLimit,
    InvalidRegistry,
    Truncated,
    UnsupportedSchema,
    InvalidCbor,
    UnsupportedField
};

using Bytes = std::vector<std::uint8_t>;

/** @brief Schema 2 metadata is an owning, validated CBOR text-keyed map. */
struct StructuredAttribution final {
    std::optional<std::string> application;
    std::optional<std::string> wallet;
    std::vector<std::string> services;
    std::optional<Registry> applicationRegistry;
    std::optional<Registry> walletRegistry;
    std::optional<Bytes> metadata;
    auto operator==(const StructuredAttribution&) const -> bool = default;
};

struct StructuredDecoded final {
    std::size_t suffixOffset;
    StructuredAttribution attribution;
};

inline constexpr std::size_t maximumCborSize{65535};

/** @brief Schema 2 only; bounded definite-length CBOR profile. */
[[nodiscard]] auto encodeStructured(const StructuredAttribution& value) -> std::expected<Bytes, Error>;
[[nodiscard]] auto decodeStructured(std::span<const std::uint8_t> data)
    -> std::expected<std::optional<StructuredDecoded>, Error>;

/** @brief Encode only the suffix; no mutation of calls, signing or registry lookup. */
[[nodiscard]] auto encode(const Attribution& value) -> std::expected<Bytes, Error>;

/** @brief Inspect trailing marker; no marker returns empty optional.
 * @note Compact schemas 0/1 only; use decodeStructured for schema 2.
 * Other schemas are errors, not absent.
 * Nonempty printable ASCII codes and minimal nonzero UInt256 registry chain
 * IDs are the SDK profile. Registry validity/ownership is not established.
 */
[[nodiscard]] auto decode(std::span<const std::uint8_t> data)
    -> std::expected<std::optional<Decoded>, Error>;

}
