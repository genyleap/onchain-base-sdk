module;

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

export module onchain.base.stocks;

import onchain.core;
import onchain.encoding.json;

export namespace onchain::base::stocks {

/** @brief Public reference data only; no trading or custody functionality. */
inline constexpr std::string_view catalogUrl{"https://api.coinbase.com/v1/tokenized-stocks"};

inline constexpr std::size_t maximumCatalogSize{256 * 1024};

inline constexpr std::size_t maximumCatalogRecords{100};

/**
 * @brief Reported token identity and reference values, not an approved deployment.
 * @note Supply is normalized token units, not atomic units or underlying shares.
 * Numeric reference fields retain exact wire number spelling (including exponent).
 * NAV is not an execution price. Omitted scalar fields remain unknown.
 * Paused-feature codes are opaque; absence does not authorize any operation.
 */
struct Stock final {
    core::Address contract;
    std::string symbol;
    std::string name;
    std::optional<std::uint8_t> decimals;
    std::optional<std::string> isin;
    std::optional<std::string> adgmIsin;
    std::optional<std::string> totalSupply;
    std::optional<std::string> multiplier;
    std::optional<std::string> navPrice;
    std::optional<std::string> navUpdatedAt;
    std::optional<std::string> firstMintDate;
    std::optional<std::vector<std::uint32_t>> pausedFeatures;
};

/** @brief One bounded page, never a claim of complete market coverage. */
struct Catalog final {
    std::vector<Stock> tokens;
    std::optional<std::string> nextPageToken;
};

enum class Error {
    UnsupportedStatus,
    SizeLimit,
    InvalidSchema,
    DuplicateContract
};

using Failure = std::variant<Error, encoding::json::Error>;

/**
 * @brief Decode a caller-associated HTTP response from the official catalog.
 * @note Requires nonzero address, bounded printable ASCII symbol/name, and
 * valid present projected fields. ISIN fields receive syntax checks only.
 * Numeric values are nonnegative JSON numbers, never converted to floating
 * point. Timestamps use Gregorian UTC with optional 1-9 fractional digits.
 * No network, eligibility, legal ownership, freshness or deployment proof.
 * Unprojected fields are ignored. Output owns data; allocation may throw.
 */
[[nodiscard]] auto decodeCatalog(std::uint16_t status, std::string_view body)
    -> std::expected<Catalog, Failure>;

}
