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
    UnsupportedSchema
};

using Bytes = std::vector<std::uint8_t>;

/** @brief Encode only the suffix; no mutation of calls, signing or registry lookup. */
[[nodiscard]] auto encode(const Attribution& value) -> std::expected<Bytes, Error>;

/** @brief Inspect trailing marker; no marker returns empty optional.
 * @note Only schemas 0/1 supported; unknown schemas are errors, not absent.
 * Nonempty printable ASCII codes and minimal nonzero UInt256 registry chain
 * IDs are the SDK profile. Registry validity/ownership is not established.
 */
[[nodiscard]] auto decode(std::span<const std::uint8_t> data)
    -> std::expected<std::optional<Decoded>, Error>;

}
