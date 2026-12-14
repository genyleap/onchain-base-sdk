module;

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

export module onchain.base.stocks;

import onchain.core;
import onchain.encoding.json;
import onchain.encoding.abi;
import onchain.evm.contract;
import onchain.evm.contract.erc20;
import onchain.base.finality;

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
    DuplicateDocument,
    DuplicateAction,
    ActionMismatch,
    InconsistentAction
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

/** @brief Exact normalized-to-atomic conversion failures. */
enum class SupplyConversionError {
    InvalidPolicy,
    InvalidNumber,
    SizeLimit,
    FractionalAtomicUnit,
    Overflow
};

/**
 * @brief Convert a reported normalized supply to exact uint256 atomic units.
 * @param supply Caller-associated observation; its policy and number are revalidated.
 * @param decimals Independently established token precision, not inferred from supply.
 * @note Accepts nonnegative JSON number lexemes, including exponents, up to
 * 512 bytes. Rejects fractional atomic units and overflow without rounding.
 * No validation of contract provenance, response freshness or chain state.
 * The input remains unchanged. Allocation exceptions may propagate.
 */
[[nodiscard]] auto toAtomicSupply(const TotalSupply& supply, std::uint8_t decimals)
    -> std::expected<core::UInt256, SupplyConversionError>;

/** @brief Independent token and precision policy. */
struct SupplyReadPolicy final {
    TokenPolicy token;
    std::uint8_t decimals;
};

/** @brief Ordered ERC-20 supply observation methods. */
enum class SupplyReadMethod {
    Decimals,
    TotalSupply
};

/** @brief Exact read correlation failures. */
enum class SupplyReadError {
    InvalidPolicy,
    InvalidBlock,
    ObservationMismatch,
    DecimalsMismatch
};

using SupplyReadFailure = std::variant<
    SupplyReadError,
    Failure,
    SupplyConversionError,
    evm::contract::erc20::Failure,
    encoding::abi::Error>;

/** @brief Passive call with its caller-selected block identity. */
struct SupplyRead final {
    SupplyReadMethod method;
    evm::contract::Call call;
    base::finality::BlockPosition block;
};

using SupplyReadPlan = std::array<SupplyRead, 2>;

/** @brief Borrow associated successful response bytes and original read context. */
struct SupplyReadReply final {
    const SupplyRead& read;
    std::span<const std::uint8_t> data;
};

/** @brief Exact atomic supply at a caller-authenticated block. */
struct SupplyChainObservation final {
    TokenPolicy token;
    base::finality::BlockPosition block;
    std::uint8_t decimals;
    core::UInt256 totalSupply;
};

/** @brief Side-by-side supply observations, not proof of simultaneous state. */
struct SupplyComparison final {
    TotalSupply reported;
    core::UInt256 reportedAtomic;
    SupplyChainObservation chain;
    bool equal;
};

/** @brief Prepare decimals() and totalSupply() for one explicit Base token/block.
 * @note No RPC or deployment discovery. Caller authenticates provider, contract and block.
 */
[[nodiscard]] auto prepareSupplyRead(
    const SupplyReadPolicy& policy,
    const base::finality::BlockPosition& block) -> std::expected<SupplyReadPlan, SupplyReadFailure>;

/** @brief Confirm exact ordered reads, strict ABI and independently expected decimals.
 * @note Caller establishes successful reply association and canonicality.
 */
[[nodiscard]] auto confirmSupplyRead(
    const SupplyReadPolicy& policy,
    const base::finality::BlockPosition& block,
    std::span<const SupplyReadReply> replies)
    -> std::expected<SupplyChainObservation, SupplyReadFailure>;

/** @brief Compare associated normalized API supply with the exact chain observation.
 * @note A response has no common block anchor or identity echo. Differences are
 * observations, not proof of an API defect. No rounding, authorization or I/O.
 */
[[nodiscard]] auto compareSupplyRead(
    std::uint16_t status,
    std::string_view body,
    const SupplyReadPolicy& policy,
    const base::finality::BlockPosition& block,
    std::span<const SupplyReadReply> replies) -> std::expected<SupplyComparison, SupplyReadFailure>;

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
 * @note Description is bounded JSON-validated UTF-8 with LF; other ASCII
 * controls and DEL are rejected. Text is not sanitized for display.
 * Links are restricted to the documented stable API routes. No redirect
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
 * At most 512 entries; the shared 4096-node and 256 KiB budgets still apply.
 * No downloading, following redirects, trust decision or legal verification.
 */
[[nodiscard]] auto decodeProspectuses(std::uint16_t status, std::string_view body)
    -> std::expected<Prospectuses, Failure>;

enum class ActionStatus {
    Announced,
    Applied
};

/** @brief Passive service-reported corporate action, not a state transition instruction. */
struct CorporateAction final {
    std::string id;
    std::string uri;
    core::Address contract;
    std::string symbol;
    std::string description;
    ActionStatus status;
    std::string announcedAt;
    std::optional<std::string> appliedAt;
};

struct CorporateActions final {
    std::vector<CorporateAction> actions;
    std::optional<std::string> nextPageToken;
};

/** @brief Decode a page; an optional independently selected token restricts every row. */
[[nodiscard]] auto decodeCorporateActions(
    std::uint16_t status,
    std::string_view body,
    const std::optional<MetadataPolicy>& policy = {}) -> std::expected<CorporateActions, Failure>;

/** @brief Event ID is opaque and distinct from the corporate action UUID. */
struct Announcement final {
    std::string id;
    std::string description;
    core::Hash256 transaction;
    std::uint64_t blockNumber;
    std::string blockTime;
};

struct ActionPolicy final {
    MetadataPolicy token;
    std::string_view id;
};

/** @brief Reported history; execution metadata is not proof of effective onchain state. */
struct CorporateActionDetails final {
    CorporateAction action;
    std::optional<std::string> multiplierBefore;
    std::optional<std::string> multiplierAfter;
    std::vector<Announcement> announcements;
    std::optional<core::Hash256> announcementTransaction;
    std::optional<core::Hash256> executionTransaction;
    std::optional<std::uint64_t> executionBlockNumber;
};

/**
 * @brief Correlate UUID, contract and ticker, and decode bounded action history.
 * @note Applied-only fields are forbidden while announced. Omitted multipliers
 * stay unknown; present values preserve normalized JSON number spelling.
 * UTC times are compared at nanosecond precision. No live chain verification,
 * scheduling, execution, economic entitlement or balance adjustment.
 */
[[nodiscard]] auto decodeCorporateAction(
    std::uint16_t status,
    std::string_view body,
    const ActionPolicy& policy) -> std::expected<CorporateActionDetails, Failure>;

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

/** @brief At most eight caller-associated catalog pages in one observation. */
inline constexpr std::size_t maximumCatalogPages{8};

/** @brief Borrowed reply and the exact opaque cursor used for its request.
 * Empty requestCursor denotes the initial request only.
 */
struct CatalogPageInput final {
    std::uint16_t status;
    std::string_view body;
    std::string_view requestCursor;
};

enum class CatalogSequenceError {
    PageLimit,
    CursorMismatch,
    RepeatedCursor,
    DuplicateContract
};

using CatalogSequenceFailure = std::variant<Failure, CatalogSequenceError>;

/** @brief Owned ordered records from a bounded sequence; not a market snapshot. */
struct CatalogSequence final {
    std::vector<Stock> tokens;
    std::optional<std::string> nextPageToken;
    std::size_t pageCount;
};

/**
 * @brief Validate and aggregate already received catalog pages, without I/O.
 * @note The caller associates replies with authenticated requests using identical
 * filters. The first cursor must be empty; subsequent request cursors must equal
 * the previous nonempty response cursor. Reject cycles and duplicate contracts.
 * Preserve the final continuation exactly (missing versus empty versus nonempty).
 * At most eight pages and 800 records, each subject to decodeCatalog limits.
 * Inputs are borrowed synchronously; no partial result on failure. Allocation
 * may throw. No claim of completeness, consistent time, or deployment trust.
 */
[[nodiscard]] auto decodeCatalogSequence(std::span<const CatalogPageInput> pages)
    -> std::expected<CatalogSequence, CatalogSequenceFailure>;

/** @brief Local sequence budget, independent of service page limits. */
inline constexpr std::size_t maximumCorporateActionPages{8};

struct CorporateActionPageInput final {
    std::uint16_t status;
    std::string_view body;
    std::string_view requestCursor;
};

enum class CorporateActionSequenceError {
    PageLimit,
    CursorMismatch,
    RepeatedCursor,
    DuplicateAction
};

using CorporateActionSequenceFailure = std::variant<Failure, CorporateActionSequenceError>;

/** @brief Ordered passive history observation, not a complete or authoritative history. */
struct CorporateActionSequence final {
    std::vector<CorporateAction> actions;
    std::optional<std::string> nextPageToken;
    std::size_t pageCount;
};

/**
 * @brief Aggregate up to eight associated action pages with one independent token policy.
 * @note Exact cursor progression, repeated cursor and duplicate action UUID checks.
 * Every page is decoded with the same optional policy. The same token may have
 * multiple distinct actions. Empty initial cursor; preserve final optional
 * continuation. Borrow inputs synchronously, own output; no partial success.
 * Caller authenticates origin and associates replies with unchanged filters.
 * No network, financial effects, snapshot consistency or onchain verification.
 * Allocation may throw.
 */
[[nodiscard]] auto decodeCorporateActionSequence(
    std::span<const CorporateActionPageInput> pages,
    const std::optional<MetadataPolicy>& policy = {})
    -> std::expected<CorporateActionSequence, CorporateActionSequenceFailure>;

enum class AssetKind {
    Icon,
    Prospectus
};

enum class AssetUnavailable {
    InvalidTicker,
    NotFound,
    TemporarilyUnavailable
};

enum class AssetError {
    InvalidPolicy,
    UnsupportedStatus,
    InvalidLocation,
    UnexpectedLocation
};

/** @brief Untrusted reported redirect reference, never a download instruction. */
struct AssetRedirect final {
    TokenPolicy token;
    std::string ticker;
    AssetKind kind;
    std::string location;
};

using AssetObservation = std::variant<AssetRedirect, AssetUnavailable>;

/**
 * @brief Owning passive request for one non-JSON asset endpoint.
 * @note Response identity is caller-associated, not echoed by the service.
 * No transport, URL following, document verification or asset retrieval.
 * A moved-from request is only for destruction or assignment.
 */
class AssetReadRequest final {
public:
    static constexpr std::string_view origin{"https://api.coinbase.com"};

    [[nodiscard]] static auto create(AssetKind kind, const MetadataPolicy& policy)
        -> std::expected<AssetReadRequest, AssetError>;

    /** @brief Borrow the origin-form target until assignment, move or destruction. */
    [[nodiscard]] auto target() const& noexcept -> std::string_view;
    auto target() const&& -> std::string_view = delete;

    /**
     * @brief Interpret a caller-associated HTTP status and all Location field values.
     * @note Caller collects every case-insensitive Location field, without merging
     * them. Borrowed values are used only during this call; results own text.
     * Icon locations are opaque HTTPS-prefixed reference text, not validated URLs.
     * Prospectuses use the restricted ADGM document path profile. Allocation may throw.
     */
    [[nodiscard]] auto correlate(std::uint16_t status, std::span<const std::string_view> locations)
        const -> std::expected<AssetObservation, AssetError>;

private:
    AssetReadRequest(AssetKind kind, const MetadataPolicy& policy, std::string target);

    AssetKind m_kind;
    TokenPolicy m_token;
    std::string m_ticker;
    std::string m_target;
};

/** @brief Typed result of one caller-associated Stocks JSON read. */
using ReadResult = std::variant<
    Catalog,
    ProtocolContracts,
    NavFeed,
    TotalSupply,
    Metadata,
    Prospectuses,
    CorporateActions,
    CorporateActionDetails>;

/**
 * @brief Owning passive GET request plan for the fixed Coinbase HTTPS origin.
 * @note Caller owns authenticated transport and association of the actual reply.
 * No I/O, redirects, credentials, retries or implicit next-page dispatch.
 * A moved-from plan is only for destruction or assignment.
 */
class ReadRequest final {
public:
    static constexpr std::string_view origin{"https://api.coinbase.com"};

    [[nodiscard]] static auto catalog(std::uint16_t pageSize, bool includeZeroSupply)
        -> std::expected<ReadRequest, Failure>;
    [[nodiscard]] static auto protocol(const core::UInt256& chainId)
        -> std::expected<ReadRequest, Failure>;
    [[nodiscard]] static auto navFeed(const TokenPolicy& policy)
        -> std::expected<ReadRequest, Failure>;
    [[nodiscard]] static auto supply(const TokenPolicy& policy)
        -> std::expected<ReadRequest, Failure>;
    [[nodiscard]] static auto metadata(const MetadataPolicy& policy)
        -> std::expected<ReadRequest, Failure>;
    [[nodiscard]] static auto prospectuses() -> ReadRequest;
    [[nodiscard]] static auto actions(
        std::uint16_t pageSize,
        const std::optional<MetadataPolicy>& policy = {}) -> std::expected<ReadRequest, Failure>;
    [[nodiscard]] static auto action(const ActionPolicy& policy)
        -> std::expected<ReadRequest, Failure>;

    /** @brief Origin-form GET target; borrow only until owner is moved or destroyed. */
    [[nodiscard]] auto target() const& noexcept -> std::string_view;
    auto target() const&& -> std::string_view = delete;

    /** @brief Preserve original filters and page size; encode one opaque cursor.
     * Caller supplies the cursor from the preceding associated response.
     * Empty cursor is terminal; unsupported endpoints and oversized targets fail.
     */
    [[nodiscard]] auto nextPage(std::string_view cursor) const
        -> std::expected<ReadRequest, Failure>;

    /** @brief Select the decoder and owned policy; does not authenticate reply provenance. */
    [[nodiscard]] auto correlate(std::uint16_t status, std::string_view body) const
        -> std::expected<ReadResult, Failure>;

private:
    enum class Kind {
        Catalog,
        Protocol,
        NavFeed,
        Supply,
        Metadata,
        Prospectuses,
        Actions,
        Action
    };

    ReadRequest(Kind kind, std::string target);

    Kind m_kind;
    std::string m_baseTarget;
    std::string m_target;
    std::optional<core::UInt256> m_chain;
    std::optional<TokenPolicy> m_token;
    std::string m_ticker;
    std::string m_id;
};

}
