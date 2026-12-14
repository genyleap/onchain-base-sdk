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

export module onchain.base.earn;

import onchain.core;
import onchain.encoding.json;
import onchain.encoding.abi;
import onchain.evm.contract;
import onchain.evm.contract.erc20;
import onchain.base.finality;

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
    DuplicateVault,
    VaultMismatch,
    WalletMismatch,
    InvalidPolicy,
    PeriodMismatch,
    ClaimDateMismatch,
    CallMismatch,
    UnsupportedCapability
};

using Failure = std::variant<Error, encoding::json::Error>;

/** @brief Documented Earn HTTP rejection statuses, not retry authorization. */
enum class ServiceErrorStatus : std::uint16_t {
    InvalidRequest = 400,
    Forbidden = 403,
    NotFound = 404,
    MethodNotAllowed = 405,
    PreconditionFailed = 422,
    RateLimited = 429,
    InternalError = 500,
    Unavailable = 503
};

/** @brief Owned untrusted error metadata; redact before displaying or logging. */
struct ServiceError final {
    ServiceErrorStatus status;
    std::string type;
    std::string message;
    std::string correlationId;
};

/**
 * @brief Decode a documented unsuccessful Earn response independently of success decoders.
 * @note Restricted local profile: 16 KiB body; nonempty printable ASCII type
 * and correlation ID up to 128 bytes each. The nonempty message allows JSON-
 * validated UTF-8 up to 2048 bytes, excluding C0/C1 controls, DEL and Unicode
 * line/paragraph separators. Text remains untrusted and requires output escaping.
 * Unknown statuses and invalid envelopes return Failure; extra fields are ignored.
 * Input is borrowed synchronously; output owns its text. Allocation may throw.
 * Does not authenticate the reply, log, retry or authorize any financial action.
 */
[[nodiscard]] auto decodeServiceError(std::uint16_t status, std::string_view body)
    -> std::expected<ServiceError, Failure>;

/** @brief Exact signed basis points, not a forecast or a floating-point percentage. */
struct ApyWindow final {
    std::int32_t totalBps;
    std::int32_t baseBps;
    std::int32_t rewardBps;
};

/** @brief Missing windows and timestamps remain unavailable. */
struct Apy final {
    std::optional<ApyWindow> oneHour;
    std::optional<ApyWindow> oneDay;
    std::optional<ApyWindow> sevenDay;
    std::optional<ApyWindow> thirtyDay;
    std::optional<std::string> updatedAt;
};

/** @brief USD decimal text is exact; underlying is in asset atomic units. */
struct Metrics final {
    std::optional<Apy> apy;
    std::optional<std::string> tvlUsd;
    std::optional<core::UInt256> tvlUnderlying;
    std::optional<std::string> tvlUpdatedAt;
};

/** @brief Age classification of reported metrics, not authenticated freshness. */
enum class MetricAgeState {
    Unavailable,
    MissingTimestamp,
    WithinAgeLimit,
    Stale,
    FutureTimestamp
};

/** @brief Age is present only for an available metric with a nonfuture timestamp. */
struct MetricAge final {
    MetricAgeState state;
    std::optional<std::uint64_t> ageSeconds;
};

/** @brief Independently selected UTC clock and inclusive maximum ages in seconds. */
struct MetricAgePolicy final {
    std::uint64_t nowUnixSeconds;
    std::uint64_t maximumApyAgeSeconds;
    std::uint64_t maximumTvlAgeSeconds;
};

enum class MetricAgeError {
    InvalidReferenceTime,
    InvalidTimestamp
};

struct MetricsAge final {
    MetricAge apy;
    MetricAge tvlUsd;
    MetricAge tvlUnderlying;
};

/**
 * @brief Classify reported APY and TVL ages using independent caller policy.
 * @note Reference time is Unix epoch through 9999-12-31T23:59:59Z.
 * Revalidate every supplied timestamp using the existing UTC grammar.
 * An APY timestamp applies only to present windows; a TVL timestamp
 * applies separately to each present valuation. Missing data stays unavailable.
 * No clock I/O, numerical validation of manually constructed metric values,
 * authentication, freshness guarantee or investment recommendation.
 */
[[nodiscard]] auto assessMetricsAge(
    const std::optional<Metrics>& metrics,
    const MetricAgePolicy& policy) -> std::expected<MetricsAge, MetricAgeError>;

/** @brief Caller-approved identity; not established by the service response. */
struct VaultPolicy final {
    std::string_view id;
    Provider provider;
    core::Address vault;
    core::Address asset;
    core::Address share;
    std::uint8_t assetDecimals;
    std::uint8_t shareDecimals;
};

/** @brief Untrusted point observation; absent values never imply zero. */
struct VaultDetails final {
    Vault vault;
    std::optional<Metrics> metrics;
    std::optional<core::UInt256> sharePrice;
    std::optional<core::UInt256> totalAssets;
    std::optional<core::UInt256> totalSupply;
};

/**
 * @brief Decode one Get Vault response and match independently selected identity.
 * @note Exact atomic units; sharePrice is asset units per whole share.
 * APY components are signed 32-bit integer basis points with exact sum.
 * Timestamp profile is UTC whole seconds; USD is bounded unsigned decimal text.
 * No freshness, onchain provenance, fee, incentive or execution claim.
 * Input and policy are borrowed during the call; output owns all data.
 */
[[nodiscard]] auto decodeVault(
    std::uint16_t status,
    std::string_view body,
    const VaultPolicy& policy) -> std::expected<VaultDetails, Failure>;

/** @brief Ordered, read-only ERC-4626 observation profile for Morpho vaults. */
enum class VaultReadMethod {
    Asset,
    AssetDecimals,
    ShareDecimals,
    TotalAssets,
    TotalSupply,
    ConvertWholeShare
};

enum class VaultReadError {
    InvalidPolicy,
    InvalidBlock,
    ObservationMismatch,
    AssetMismatch,
    DecimalsMismatch,
    ShareMismatch
};

using VaultReadFailure = std::variant<
    VaultReadError,
    Failure,
    evm::contract::erc20::Failure,
    encoding::abi::Error,
    evm::contract::Error>;

/** @brief Exact call and block for one successful read; not an authorization. */
struct VaultRead final {
    VaultReadMethod method;
    evm::contract::Call call;
    base::finality::BlockPosition block;
};

using VaultReadPlan = std::array<VaultRead, 6>;

/** @brief Borrow successful provider data and its complete original read context. */
struct VaultReadReply final {
    const VaultRead& read;
    std::span<const std::uint8_t> data;
};

/** @brief Reported values at one caller-authenticated block; all amounts in atomic units. */
struct VaultChainObservation final {
    base::finality::BlockPosition block;
    core::Address vault;
    core::Address asset;
    std::uint8_t assetDecimals;
    std::uint8_t shareDecimals;
    core::UInt256 totalAssets;
    core::UInt256 totalSupply;
    core::UInt256 assetsPerWholeShare;
};

/**
 * @brief Prepare six explicit Base mainnet ERC-4626/ERC-20 reads for one Morpho vault.
 * @note Require independently selected identity, nonzero block hash and share
 * precision representable as 10^decimals in uint256 (0..77). No Upshift assumption,
 * implicit RPC, contract discovery or transaction construction. Caller authenticates
 * deployment, provider and block. Borrow policy synchronously; plan owns calldata.
 */
[[nodiscard]] auto prepareVaultRead(
    const VaultPolicy& policy,
    const base::finality::BlockPosition& block) -> std::expected<VaultReadPlan, VaultReadFailure>;

/**
 * @brief Match all six exact ordered calls and block identities, then decode strict ABI.
 * @note Caller authenticates successful provider replies, canonical block and code.
 * Reject asset or precision mismatches; no inference from missing or malformed data.
 * Conversion is convertToAssets(one whole share), not a redemption quote.
 */
[[nodiscard]] auto confirmVaultRead(
    const VaultPolicy& policy,
    const base::finality::BlockPosition& block,
    std::span<const VaultReadReply> replies)
    -> std::expected<VaultChainObservation, VaultReadFailure>;

enum class ValueComparison {
    Unavailable,
    Equal,
    Different
};

/** @brief Side-by-side API and contract values, not proof of simultaneous observations. */
struct VaultComparison final {
    VaultDetails reported;
    VaultChainObservation chain;
    ValueComparison totalAssets;
    ValueComparison totalSupply;
    ValueComparison sharePrice;
};

/**
 * @brief Decode associated Get Vault response and independently correlate six chain reads.
 * @note Missing API amounts remain unavailable; exact atomic equality/difference
 * is reported without tolerance or rounding. API response lacks a common block
 * anchor: disagreement may be due to timing or semantics, not necessarily error.
 * No financial advice, approval, fee/slippage inference or execution authority.
 */
[[nodiscard]] auto compareVaultRead(
    std::uint16_t status,
    std::string_view body,
    const VaultPolicy& policy,
    const base::finality::BlockPosition& block,
    std::span<const VaultReadReply> replies) -> std::expected<VaultComparison, VaultReadFailure>;

/** @brief Separate-share Upshift EVM-2 queue configuration reads. */
enum class QueueReadMethod {
    Asset,
    Share,
    AssetDecimals,
    ShareDecimals,
    DepositsPaused,
    WithdrawalsPaused,
    LagDuration
};

struct QueueRead final {
    QueueReadMethod method;
    evm::contract::Call call;
    base::finality::BlockPosition block;
};

using QueueReadPlan = std::array<QueueRead, 7>;

struct QueueReadReply final {
    const QueueRead& read;
    std::span<const std::uint8_t> data;
};

/** @brief Independently associated configuration at a caller-authenticated block. */
struct QueueChainObservation final {
    base::finality::BlockPosition block;
    core::Address vault;
    core::Address asset;
    core::Address share;
    std::uint8_t assetDecimals;
    std::uint8_t shareDecimals;
    bool depositsPaused;
    bool withdrawalsPaused;
    core::UInt256 lagSeconds;
};

struct QueueComparison final {
    VaultDetails reported;
    QueueChainObservation chain;
    ValueComparison depositsPaused;
    ValueComparison withdrawalsPaused;
    ValueComparison lagSeconds;
};

/** @brief Prepare seven reads for a separate-share Upshift EVM-2 vault on Base.
 * @note No I/O or contract discovery. Caller authenticates deployment and block.
 */
[[nodiscard]] auto prepareQueueRead(
    const VaultPolicy& policy,
    const base::finality::BlockPosition& block) -> std::expected<QueueReadPlan, VaultReadFailure>;

/** @brief Correlate ordered successful reads, strict ABI and independent identity.
 * @note No proof of user eligibility, liquidity, queue maturity or claimability.
 */
[[nodiscard]] auto confirmQueueRead(
    const VaultPolicy& policy,
    const base::finality::BlockPosition& block,
    std::span<const QueueReadReply> replies)
    -> std::expected<QueueChainObservation, VaultReadFailure>;

/** @brief Compare associated API pause flags and lag without assuming simultaneity.
 * @note Missing values remain unavailable. No fee, execution or authorization claim.
 */
[[nodiscard]] auto compareQueueRead(
    std::uint16_t status,
    std::string_view body,
    const VaultPolicy& policy,
    const base::finality::BlockPosition& block,
    std::span<const QueueReadReply> replies) -> std::expected<QueueComparison, VaultReadFailure>;

/** @brief Exact signed atomic amount, with independent optional USD valuation. */
struct Amount final {
    Token token;
    bool negative;
    core::UInt256 magnitude;
    std::optional<std::string> usd;
};

/** @brief Reported wallet holdings, not guaranteed withdrawal proceeds. */
struct Position final {
    std::string vaultId;
    core::Address wallet;
    Token asset;
    Token share;
    core::UInt256 shares;
    core::UInt256 assets;
    std::optional<core::UInt256> assetsAfterFee;
    std::optional<bool> rewardsAvailable;
    std::optional<std::vector<Amount>> claimableRewards;
};

/** @brief One page only; absence of a row does not imply a zero balance. */
struct Positions final {
    std::vector<Position> positions;
    std::optional<std::string> nextPageToken;
};

/** @brief Exact single-vault position; identity is selected independently. */
[[nodiscard]] auto decodePosition(
    std::uint16_t status,
    std::string_view body,
    const core::Address& wallet,
    const VaultPolicy& vault) -> std::expected<Position, Failure>;

/** @brief One bounded page; every row must match an independently supplied vault. */
[[nodiscard]] auto decodePositions(
    std::uint16_t status,
    std::string_view body,
    const core::Address& wallet,
    std::span<const VaultPolicy> vaults) -> std::expected<Positions, Failure>;

/** @brief Owned position plus exact reported gross-minus-net atomic units.
 * Missing net value remains unknown, not zero; no fee schedule or guaranteed proceeds.
 */
struct PositionObservation final {
    Position position;
    std::optional<core::UInt256> grossNetDifference;
};

/** @brief Coverage of independently supplied vault policies in one response.
 * Missing rows are not zero positions. Continuation metadata remains untrusted.
 */
struct PositionsObservation final {
    std::vector<PositionObservation> positions;
    std::vector<std::string> missingVaultIds;
    std::optional<std::string> nextPageToken;
};

/** @brief Existing position validation with an additive gross/net observation. */
[[nodiscard]] auto decodePositionObservation(
    std::uint16_t status,
    std::string_view body,
    const core::Address& wallet,
    const VaultPolicy& vault) -> std::expected<PositionObservation, Failure>;

/** @brief Validate one bounded page, then report unmatched expected vault IDs.
 * @note Preserve response order and policy order for missing IDs. No traversal,
 * total portfolio completeness, economic aggregation or financial effects.
 * Input is borrowed synchronously; output owns all data. Allocation may throw.
 */
[[nodiscard]] auto decodePositionsObservation(
    std::uint16_t status,
    std::string_view body,
    const core::Address& wallet,
    std::span<const VaultPolicy> vaults) -> std::expected<PositionsObservation, Failure>;

enum class Period {
    Lifetime,
    SevenDays,
    ThirtyDays,
    Custom
};

/** @brief Custom start is required; end may be omitted. UTC whole seconds only. */
struct EarningsPolicy final {
    core::Address wallet;
    VaultPolicy vault;
    Period period;
    std::optional<std::string_view> start;
    std::optional<std::string_view> end;
};

struct PeriodReturn final {
    bool available;
    std::string start;
    std::string end;
    std::optional<Amount> amount;
};

/** @brief Third-party reported earnings; missing or unavailable is not zero. */
struct Earnings final {
    std::string vaultId;
    core::Address wallet;
    Period period;
    bool earningsAvailable;
    std::optional<Amount> returnToDate;
    std::optional<PeriodReturn> periodReturn;
    std::optional<std::vector<Amount>> claimableRewards;
    std::optional<Amount> currentValue;
    std::optional<std::string> fetchedAt;
};

/**
 * @brief Decode reported earnings with exact signed quantities and period correlation.
 * @note All observations are untrusted; no network, freshness, completeness of
 * catalog pages, token approval, reward claim, or financial execution is implied.
 * Reward token identities are reported metadata, not independently approved assets.
 * Policy views are borrowed for the call; outputs own their data.
 */
[[nodiscard]] auto decodeEarnings(
    std::uint16_t status,
    std::string_view body,
    const EarningsPolicy& policy) -> std::expected<Earnings, Failure>;

/** @brief Caller-selected UTC redemption date, not a locally inferred date. */
struct RedemptionPolicy final {
    core::Address wallet;
    VaultPolicy vault;
    std::string_view claimDate;
};

/** @brief Reported queued redemption; claimable is a simulation, not authorization. */
struct Redemption final {
    std::string vaultId;
    core::Address wallet;
    std::string claimDate;
    core::UInt256 shares;
    core::UInt256 assets;
    std::optional<core::UInt256> assetsAfterFee;
    std::optional<core::UInt256> grossNetDifference;
    bool claimable;
    std::optional<std::string> problem;
};

/** @brief Upshift-only bounded read; exact atomic units and date correlation.
 * @note Difference is gross minus net, not a fee schedule or guaranteed cost.
 * No claim execution, scheduling, onchain verification or freshness claim.
 */
[[nodiscard]] auto decodeRedemption(
    std::uint16_t status,
    std::string_view body,
    const RedemptionPolicy& policy) -> std::expected<Redemption, Failure>;

enum class ClaimDateError {
    InvalidPolicy,
    TimeOutOfRange,
    InvalidEstimate
};

/** @brief Calendar projection, not an observed queue record or claim authorization. */
struct ClaimDateProjection final {
    std::string candidateDate;
    ValueComparison estimate;
};

/**
 * @brief Project the UTC date of a caller-supplied mined timestamp plus queue lag.
 * @note Upshift only. Both inputs must be independently established by the caller;
 * the full uint256 lag is checked before narrowing. Restrict the sum to the UTC
 * calendar range 1970-01-01 through 9999-12-31, with no leap seconds.
 * Compare an optional service estimate without treating absence as agreement.
 * This is calendar arithmetic, not proof of the receipt, event, queue key,
 * maturity, actual contract rounding or claimability. Confirm the actual queue
 * record separately. No I/O or financial action. Output owns the date.
 */
[[nodiscard]] auto projectQueuedClaimDate(
    const VaultPolicy& vault,
    std::uint64_t minedUnixSeconds,
    const core::UInt256& lagSeconds,
    std::optional<std::string_view> estimatedDate = {})
    -> std::expected<ClaimDateProjection, ClaimDateError>;

/** @brief Reported incentive status; count only, not campaign eligibility. */
struct IncentiveStatus final {
    bool available;
    bool stale;
    std::size_t reportedCampaignCount;
};

/** @brief Additive detail view; the existing VaultDetails layout is unchanged. */
struct VaultObservation final {
    VaultDetails details;
    std::optional<IncentiveStatus> incentives;
};

/** @brief Decode details and documented incentive status, without campaign schema assumptions. */
[[nodiscard]] auto decodeVaultObservation(
    std::uint16_t status,
    std::string_view body,
    const VaultPolicy& policy) -> std::expected<VaultObservation, Failure>;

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

/** @brief One discovery row with optional reported metrics and incentive status. */
struct CatalogEntry final {
    Vault vault;
    std::optional<Metrics> metrics;
    std::optional<IncentiveStatus> incentives;
};

/** @brief Owned enriched catalog page, not a selection or approval of vaults. */
struct CatalogObservation final {
    std::vector<CatalogEntry> vaults;
    std::optional<std::string> nextPageToken;
};

/**
 * @brief Decode discovery including documented APY, TVL and incentive status.
 * @note Same bounds and identity grammar as decodeCatalog. Missing values
 * stay unknown. Campaign elements remain unprojected and fee schedules are
 * not inferred. No freshness, onchain authenticity or financial action.
 * Existing Catalog and ReadResult layouts are unchanged. Allocation may throw.
 */
[[nodiscard]] auto decodeCatalogObservation(std::uint16_t status, std::string_view body)
    -> std::expected<CatalogObservation, Failure>;

enum class LendAction {
    Deposit,
    Withdraw,
    RequestWithdraw,
    Claim
};

/** @brief Independently reviewed exact call expectation, including any attribution suffix. */
struct ExpectedCall final {
    core::Address target;
    std::string_view data;
};

/** @brief Borrowed independent policy; never derive expectations from the response being checked. */
struct BatchPolicy final {
    core::Address wallet;
    VaultPolicy vault;
    LendAction action;
    std::span<const ExpectedCall> calls;
    bool atomicRequired;
};

/** @brief Passive validation summary; contains no executable call payloads. */
struct BatchObservation final {
    std::size_t callCount;
    std::optional<bool> atomicRequired;
    std::optional<std::string> estimatedClaimDate;
};

/**
 * @brief Compare one associated unsigned lending response with independently reviewed calls.
 * @note Restricted version 2.0.0, Base mainnet, zero native value, exact ordered
 * target/calldata bytes, no nonempty capabilities or unrecognized fields.
 * Local limits: 16 calls, 16 KiB calldata per call, existing 256 KiB JSON bound.
 * Deposit accepts one to three calls. Queue date is an estimate only.
 * Caller authenticates the origin, associates the reply with the actual intent,
 * and independently verifies contract identity, amount, recipient, approval,
 * slippage and attribution. This function does not establish those semantics,
 * current chain state, wallet compatibility, authorization or execution safety.
 * No signing, transaction construction, submission, or network I/O.
 */
[[nodiscard]] auto inspectUnsignedBatch(
    std::uint16_t status,
    std::string_view body,
    const BatchPolicy& policy) -> std::expected<BatchObservation, Failure>;

/** @brief Fixed, read-only enriched discovery plan; no borrowed input or pagination. */
struct CatalogReadRequest final {
    static constexpr std::string_view origin{"https://api.base.org"};

    [[nodiscard]] constexpr auto target() const noexcept -> std::string_view
    {
        return "/earn/v1/lend/vaults?network=base";
    }

    [[nodiscard]] auto correlate(std::uint16_t status, std::string_view body) const
        -> std::expected<CatalogObservation, Failure>;
};

/** @brief Typed observation from one caller-associated Earn GET response. */
using ReadResult =
    std::variant<Catalog, VaultObservation, Positions, Position, Earnings, Redemption>;

class PositionReadRequest;

/**
 * @brief Owning passive GET plan for the fixed Base HTTPS origin.
 * @note No credentials, network dispatch, pagination traversal or financial effects.
 * Caller authenticates origin and associates the actual response. Wallet targets
 * are sensitive; avoid logging. Moved-from plans are only for destruction or assignment.
 */
class ReadRequest final {
public:
    static constexpr std::string_view origin{"https://api.base.org"};

    [[nodiscard]] static auto catalog() -> ReadRequest;
    [[nodiscard]] static auto vault(const VaultPolicy& policy)
        -> std::expected<ReadRequest, Failure>;
    [[nodiscard]] static auto positions(
        const core::Address& wallet,
        std::span<const VaultPolicy> vaults) -> std::expected<ReadRequest, Failure>;
    [[nodiscard]] static auto position(const core::Address& wallet, const VaultPolicy& vault)
        -> std::expected<ReadRequest, Failure>;
    [[nodiscard]] static auto earnings(const EarningsPolicy& policy)
        -> std::expected<ReadRequest, Failure>;
    [[nodiscard]] static auto redemption(const RedemptionPolicy& policy)
        -> std::expected<ReadRequest, Failure>;

    /** @brief Borrow the origin-form GET target until the plan is moved, assigned or destroyed. */
    [[nodiscard]] auto target() const& noexcept -> std::string_view;
    auto target() const&& -> std::string_view = delete;

    /** @brief Select the existing decoder and owned expectations; not transport authentication. */
    [[nodiscard]] auto correlate(std::uint16_t status, std::string_view body) const
        -> std::expected<ReadResult, Failure>;

private:
    friend class PositionReadRequest;

    enum class Kind {
        Catalog,
        Vault,
        Positions,
        Position,
        Earnings,
        Redemption
    };

    struct OwnedVault final {
        std::string id;
        Provider provider;
        core::Address vault;
        core::Address asset;
        core::Address share;
        std::uint8_t assetDecimals;
        std::uint8_t shareDecimals;

        explicit OwnedVault(const VaultPolicy& policy);
        [[nodiscard]] auto view() const -> VaultPolicy;
    };

    ReadRequest(Kind kind, std::string target);

    Kind m_kind;
    std::string m_target;
    std::optional<core::Address> m_wallet;
    std::vector<OwnedVault> m_vaults;
    Period m_period{Period::Lifetime};
    std::optional<std::string> m_start;
    std::optional<std::string> m_end;
    std::string m_claimDate;
};

/** @brief Opt-in enriched observation, independent of the legacy ReadResult. */
using PositionReadResult = std::variant<PositionObservation, PositionsObservation>;

/**
 * @brief Owning GET plan restricted to the two existing Earn position routes.
 * @note Copies independent wallet/vault policy; no borrowed input retained.
 * Same origin, validation and sensitive-target rules as ReadRequest. No I/O,
 * pagination or financial effects. Moved-from plans are only for assignment
 * or destruction. Allocation may throw.
 */
class PositionReadRequest final {
public:
    static constexpr std::string_view origin{ReadRequest::origin};

    [[nodiscard]] static auto position(const core::Address& wallet, const VaultPolicy& vault)
        -> std::expected<PositionReadRequest, Failure>;
    [[nodiscard]] static auto positions(
        const core::Address& wallet,
        std::span<const VaultPolicy> vaults) -> std::expected<PositionReadRequest, Failure>;

    /** @brief Borrow target until assignment, move or destruction. */
    [[nodiscard]] auto target() const& noexcept -> std::string_view;
    auto target() const&& -> std::string_view = delete;

    /** @brief Decode associated reply synchronously; result owns all data. */
    [[nodiscard]] auto correlate(std::uint16_t status, std::string_view body) const
        -> std::expected<PositionReadResult, Failure>;

private:
    explicit PositionReadRequest(ReadRequest request);
    ReadRequest m_request;
};

}
