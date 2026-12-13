module;

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

export module onchain.base.earn;

import onchain.core;
import onchain.encoding.json;

export namespace onchain::base::earn {

/** @brief Credential-free catalog endpoint; caller owns authenticated transport. */
inline constexpr std::string_view catalogUrl{
    "https://api.base.org/earn/v1/lend/vaults?network=base"};

inline constexpr std::size_t maximumCatalogSize{256 * 1024};

enum class Provider {
    Morpho,
    Upshift
};

enum class WithdrawalMode {
    Synchronous,
    Queued
};

/** @brief Asset and share decimals are independent. */
struct Token final {
    core::Address address;
    std::string symbol;
    std::uint8_t decimals;
};

/** @brief Untrusted discovery data, not an approved deployment or financial instruction. */
struct Vault final {
    std::string id;
    std::string name;
    Provider provider;
    WithdrawalMode withdrawalMode;
    core::Address address;
    Token asset;
    Token share;
    std::optional<bool> depositsPaused;
    std::optional<bool> withdrawalsPaused;
    std::optional<core::UInt256> redemptionLagSeconds;
};

/** @brief One catalog page; missing continuation information stays unknown. */
struct Catalog final {
    std::vector<Vault> vaults;
    std::optional<std::string> nextPageToken;
};

enum class Error {
    UnsupportedStatus,
    SizeLimit,
    InvalidSchema,
    UnsupportedProvider,
    InvalidNetwork,
    InconsistentVault,
    DuplicateVault
};

using Failure = std::variant<Error, encoding::json::Error>;

/**
 * @brief Decode the restricted Base mainnet vault discovery projection.
 * @note Requires lowercase UUID-shaped IDs, nonzero addresses, printable ASCII
 * names/symbols, exact provider/mode pairs and integer token decimals.
 * Ignores unprojected fields (including APY, TVL, incentives and fees).
 * Missing optional fields are unknown; no selection, approval, network I/O,
 * transaction preparation or onchain authenticity/freshness verification.
 * Returned text is owned. Allocation exceptions may propagate.
 */
[[nodiscard]] auto decodeCatalog(std::uint16_t status, std::string_view body)
    -> std::expected<Catalog, Failure>;

}
