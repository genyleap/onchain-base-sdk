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
    DuplicateContract,
    DuplicateChain,
    InvalidPolicy,
    ChainNotFound,
    TokenMismatch,
    DuplicateTicker,
    DuplicateDocument
};

using Failure = std::variant<Error, encoding::json::Error>;

/** @brief Reported protocol addresses for a selected chain, not deployment trust anchors. */
struct ProtocolContracts final {
    core::UInt256 chainId;
    std::string chain;
    core::Address policyRegistry;
    core::Address tokenSupplyManager;
    core::Address tokenFactory;
};

/** @brief Select an exact numeric chain ID from the bounded chains response. */
[[nodiscard]] auto decodeProtocolContracts(
    std::uint16_t status,
    std::string_view body,
    const core::UInt256& chainId) -> std::expected<ProtocolContracts, Failure>;

/** @brief Independently selected Base mainnet token identity. */
struct TokenPolicy final {
    core::UInt256 chainId;
    core::Address contract;
};

/** @brief Configured NAV feed observation; no row means no reported feed. */
struct NavFeed final {
    TokenPolicy token;
    std::optional<core::Address> feed;
};

/**
 * @brief Select a feed by exact token address from the bounded Base-only response.
 * @note Address syntax, not EIP-55 checksum or onchain authenticity, is checked.
 * Caller authenticates origin and association. Absence does not imply zero NAV.
 */
[[nodiscard]] auto decodeNavFeed(
    std::uint16_t status,
    std::string_view body,
    const TokenPolicy& policy) -> std::expected<NavFeed, Failure>;

/** @brief Normalized token units; never divide again by decimals or infer shares. */
struct TotalSupply final {
    TokenPolicy token;
    std::string normalized;
};

/**
 * @brief Decode a JSON number from the selected token's supply endpoint.
 * @note Response does not echo token identity. The policy labels caller-associated
 * data, not independently proven identity. Preserve exact nonnegative number
 * spelling; no arithmetic, freshness, network dispatch or onchain proof.
 */
[[nodiscard]] auto decodeTotalSupply(
    std::uint16_t status,
    std::string_view body,
    const TokenPolicy& policy) -> std::expected<TotalSupply, Failure>;

/** @brief Independently selected contract and case-insensitive ticker. */
struct MetadataPolicy final {
    TokenPolicy token;
    std::string_view ticker;
};

/** @brief Owned reference text; a prospectus link does not establish availability. */
struct Metadata final {
    TokenPolicy token;
    std::string symbol;
    std::string name;
    std::optional<std::string> description;
    std::optional<std::string> image;
    std::optional<std::string> prospectusUrl;
    std::optional<std::string> adgmIsin;
};

/**
 * @brief Match the reported address and ticker against independent policy.
 * @note Links are restricted to the documented stable API routes. No redirect
 * is followed and no network, document authenticity or eligibility is implied.
 */
[[nodiscard]] auto decodeMetadata(
    std::uint16_t status,
    std::string_view body,
    const MetadataPolicy& policy) -> std::expected<Metadata, Failure>;

enum class DocumentType {
    Primary,
    Supplementary
};

/** @brief Passive cached document reference, not authenticated PDF contents. */
struct ProspectusDocument final {
    DocumentType type;
    std::string approvalDate;
    std::string url;
};

struct ProspectusEntry final {
    std::string ticker;
    std::optional<std::string> isin;
    std::vector<ProspectusDocument> documents;
};

/** @brief Reported cache contents; an empty cache is not evidence of ineligibility. */
struct Prospectuses final {
    std::vector<ProspectusEntry> entries;
};

/**
 * @brief Decode the bounded cached prospectus list.
 * @note Local profile accepts uppercase ASCII tickers, Gregorian dates,
 * and simple HTTPS PDF paths under the documented ADGM prospectus directory.
 * No downloading, following redirects, trust decision or legal verification.
 */
[[nodiscard]] auto decodeProspectuses(std::uint16_t status, std::string_view body)
    -> std::expected<Prospectuses, Failure>;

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
