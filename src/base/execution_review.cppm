module;

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <variant>
#include <vector>

export module onchain.base.execution_review;

import onchain.core;
import onchain.base.fees;
import onchain.evm.contract;
import onchain.evm.transaction;

export namespace onchain::base::execution_review {

inline constexpr std::size_t maximumAssetLimits{16};

/** @brief Exact gross ERC20 debit/credit bounds, in raw token units.
 * @note The caller independently qualifies each token and account.
 */
struct AssetLimit final {
    core::Address token;
    core::Address account;
    core::UInt256 maximumDebit;
    core::UInt256 minimumCredit;
};

struct AssetEffect final {
    core::Address token;
    core::Address account;
    core::UInt256 grossDebit;
    core::UInt256 grossCredit;
    [[nodiscard]] auto operator==(const AssetEffect&) const noexcept -> bool = default;
};

/** @brief Explicit Base Mainnet/Sepolia type-2 call and economic budget.
 * @note L1/operator ceilings are local review budgets, not wire-level fee caps.
 */
struct Terms final {
    evm::contract::Call call;
    core::Address sender;
    core::UInt256 valueWei;
    std::uint64_t nonce;
    std::uint64_t gasLimit;
    core::UInt256 maxPriorityFeePerGas;
    core::UInt256 maxFeePerGas;
    core::UInt256 maximumL1FeeWei;
    core::UInt256 maximumOperatorFeeWei;
    core::UInt256 maximumTotalDebitWei;
    std::uint64_t expiresSeconds;
    std::vector<AssetLimit> assets;
};

/** @brief Maximum number of ordered ERC20 Transfer logs in one evidence batch. */
inline constexpr std::size_t maximumTransferLogs{1024};

/** @brief Borrowed raw Transfer log from a caller-authenticated successful trace.
 * @note Include every ERC20 Transfer log in execution order, including mint,
 * burn and zero-value logs. No reverted-frame logs or unrelated events.
 * The spans must remain valid for the duration of deriveEffects.
 */
struct TransferLog final {
    std::uint64_t index;
    core::Address token;
    std::span<const core::Hash256> topics;
    std::span<const std::uint8_t> data;
};

/** @brief Exact before/after balance of a reviewed token/account pair.
 * @note Both balances must refer to the same isolated simulated execution.
 */
struct AssetBalanceChange final {
    core::Address token;
    core::Address account;
    core::UInt256 before;
    core::UInt256 after;
};

enum class EffectError {
    InvalidLimits,
    InvalidLog,
    UnreviewedAsset,
    BalanceMismatch,
    LimitExceeded,
    ArithmeticOverflow
};

/** @brief Project checked gross effects from canonical ordered ERC20 logs,
 * reconciling each reviewed account's running and final balances.
 * @note Reject any transfer touching a protected account (sender or listed
 * account) without a matching token/account limit, and malformed ERC20 logs.
 * Zero-address mint/burn endpoints are supported; both zero is rejected.
 * No trace acquisition, consensus proof or token semantic verification.
 * Caller authenticates complete non-reverted logs and isolated balances
 * for the same exact simulation; nonstandard/rebasing tokens excluded.
 * Other event types, allowances, NFT/debt and native effects not modeled.
 */
[[nodiscard]] auto deriveEffects(const Terms& terms, std::span<const TransferLog> logs,
    std::span<const AssetBalanceChange> balances)
    -> std::expected<std::vector<AssetEffect>, EffectError>;

enum class SimulationOutcome { Unknown, Succeeded, Reverted };

/** @brief Caller-authenticated simulation and fee estimate of the exact preimage.
 * @note Effects must be complete for the reviewed ERC20 accounts; the SDK
 * does not derive effects, verify traces, establish deployment identity,
 * or prove that no other assets, obligations or approvals changed.
 */
struct Observation final {
    core::UInt256 chainId;
    core::Hash256 blockHash;
    std::uint64_t blockNumber;
    std::uint64_t blockUnixSeconds;
    core::Address sender;
    std::uint64_t accountNonce;
    evm::transaction::Preimage preimage;
    SimulationOutcome outcome;
    std::uint64_t estimatedGas;
    core::UInt256 estimatedPricePerGas;
    core::UInt256 estimatedL1FeeWei;
    core::UInt256 estimatedOperatorFeeWei;
    core::UInt256 senderBalanceWei;
    std::vector<AssetEffect> effects;
};

struct Economics final {
    fees::Breakdown estimatedFees;
    fees::Breakdown budgetedFees;
    core::UInt256 estimatedDebitWei;
    core::UInt256 budgetedDebitWei;
};

enum class Error {
    InvalidIdentity,
    InvalidTerms,
    InvalidObservation,
    Expired,
    SimulationRequired,
    FeeBudgetExceeded,
    AssetLimitExceeded,
    ArithmeticOverflow,
    ObservationChanged,
    NotApproved
};

using Failure = std::variant<Error, fees::Error, evm::transaction::Error>;
enum class Decision { Undecided, Approve, Reject };

/** @brief Passive unsigned preimage, with required sender and reviewed economics. */
struct Approved final {
    evm::transaction::Preimage preimage;
    core::Address requiredSender;
    Economics economics;
};

/** @brief Immutable review; no signer, RPC, broadcast or execution authority.
 * @note Only fungible-token effects and native transaction value/fees are
 * modeled. Caller independently authenticates all observations, complete
 * effects, calldata semantics, actual sender and approval. Same-block
 * review is not a guarantee of execution, fee caps or on-chain state.
 */
class Review final {
public:
    [[nodiscard]] static auto capture(const Terms& terms, const Observation& observed,
        std::uint64_t now) -> std::expected<Review, Failure>;

    Review(const Review&) = default;
    auto operator=(const Review&) -> Review& = delete;

    [[nodiscard]] auto terms() const -> Terms;
    [[nodiscard]] auto observation() const -> Observation;
    [[nodiscard]] auto economics() const noexcept -> Economics;
    [[nodiscard]] auto approve(const Observation& current, std::uint64_t now,
        Decision decision) const -> std::expected<Approved, Failure>;

private:
    Review(Terms terms, Observation observed, Economics economics, std::uint64_t reviewedAt) noexcept;
    Terms m_terms;
    Observation m_observed;
    Economics m_economics;
    std::uint64_t m_reviewedAt;
};

/** @brief Explicit finite ERC20 allowance transition in raw token units. */
struct AllowanceTransition final {
    core::Address token;
    core::Address owner;
    core::Address spender;
    core::UInt256 before;
    core::UInt256 after;

    [[nodiscard]] auto operator==(const AllowanceTransition&) const noexcept -> bool = default;
};

/** @brief Existing NFT owner and optional token-specific approval. */
struct NftState final {
    core::Address owner;
    std::optional<core::Address> approved;

    [[nodiscard]] auto operator==(const NftState&) const noexcept -> bool = default;
};

/** @brief Exact NFT state transition; absence means nonexistent token. */
struct NftTransition final {
    core::Address collection;
    core::UInt256 tokenId;
    std::optional<NftState> before;
    std::optional<NftState> after;

    [[nodiscard]] auto operator==(const NftTransition&) const noexcept -> bool = default;
};

/** @brief Exact collection-wide operator state; this profile only permits
 * an inactive final state, including explicit revocation.
 */
struct OperatorTransition final {
    core::Address collection;
    core::Address owner;
    core::Address operatorAddress;
    bool before;
    bool after;

    [[nodiscard]] auto operator==(const OperatorTransition&) const noexcept -> bool = default;
};

/** @brief Aave V3 account risk projection in one authenticated oracle base
 * unit and WAD-scaled health factor. No independent price calculation.
 */
struct LendingRiskState final {
    core::UInt256 collateralBase;
    core::UInt256 debtBase;
    core::UInt256 healthFactorWad;

    [[nodiscard]] auto operator==(const LendingRiskState&) const noexcept -> bool = default;
};

/** @brief Exact Aave V3 account risk transition and explicit final bounds.
 * @note The caller authenticates the pool, price oracle, base currency unit
 * and same-execution account data. The health floor must be at least one WAD.
 * A debt-free state uses the reference maximum uint256 health sentinel.
 */
struct LendingTransition final {
    core::Address pool;
    core::Address owner;
    core::Address priceOracle;
    core::UInt256 baseCurrencyUnit;
    LendingRiskState before;
    LendingRiskState after;
    core::UInt256 maximumDebtBase;
    core::UInt256 minimumCollateralBase;
    core::UInt256 minimumHealthFactorWad;

    [[nodiscard]] auto operator==(const LendingTransition&) const noexcept -> bool = default;
};

/** @brief Exact uint128 liquidity of a qualified V3/V4 position NFT.
 * @note Absent liquidity means a nonexistent token, not zero liquidity.
 * Requires a matching NFT transition with the sender as every existing
 * owner, matching existence and no final token approval.
 */
struct PositionLiquidityTransition final {
    core::Address collection;
    core::UInt256 tokenId;
    std::optional<core::UInt256> before;
    std::optional<core::UInt256> after;

    [[nodiscard]] auto operator==(const PositionLiquidityTransition&) const noexcept -> bool = default;
};

/** @brief Permit2 packed allowance state; amount is uint160 and time/nonce uint48. */
struct PermitAllowanceState final {
    core::UInt256 amount;
    std::uint64_t expirationSeconds;
    std::uint64_t nonce;

    [[nodiscard]] auto operator==(const PermitAllowanceState&) const noexcept -> bool = default;
};

/** @brief Exact direct-owner Permit2 allowance transition and final authority bounds.
 * @note Positive final allowance must expire within 24 hours of the observed block.
 * The caller independently qualifies the Permit2 deployment and spender.
 */
struct PermitAllowanceTransition final {
    core::Address permit2;
    core::Address owner;
    core::Address token;
    core::Address spender;
    PermitAllowanceState before;
    PermitAllowanceState after;

    [[nodiscard]] auto operator==(const PermitAllowanceTransition&) const noexcept -> bool = default;
};

/** @brief Exact Permit2 unordered nonce bitmap transition (uint248 word index).
 * @note Only monotonic bit setting is accepted, including explicit invalidation.
 */
struct PermitNonceBitmapTransition final {
    core::Address permit2;
    core::Address owner;
    core::UInt256 word;
    core::UInt256 before;
    core::UInt256 after;

    [[nodiscard]] auto operator==(const PermitNonceBitmapTransition&) const noexcept -> bool = default;
};

/** @brief Closed set of supported persistent authority, ownership and risk changes. */
using Obligation = std::variant<AllowanceTransition, NftTransition, OperatorTransition,
    LendingTransition, PositionLiquidityTransition, PermitAllowanceTransition,
    PermitNonceBitmapTransition>;

/** @brief Local resource bound on ordered persistent-state transitions. */
inline constexpr std::size_t maximumObligations{32};

/** @brief Borrowed caller-authenticated persistent-state observations of the
 * same isolated execution as the economic observation.
 * @note The spans remain valid during capture or approve only.
 */
struct ObligationEvidence final {
    core::UInt256 chainId;
    core::Hash256 blockHash;
    std::uint64_t blockNumber;
    core::Address sender;
    std::span<const std::uint8_t> preimage;
    std::span<const Obligation> transitions;
};

/** @brief Typed rejection of an obligation intent or observed transition. */
enum class ObligationError {
    InvalidIntent,
    EvidenceMismatch,
    DuplicateIdentity,
    ForbiddenAuthority,
    RiskLimitExceeded,
    PositionMismatch,
    NonceRegression
};

/** @brief Preserve economic and persistent-state validation failures. */
using ObligationFailure = std::variant<Failure, ObligationError>;

/** @brief Immutable economic review with exact persistent-state transitions.
 * @note No new blanket NFT approval or unlimited final ERC20 allowance.
 * An NFT ownership change must involve the sender and clear token approval.
 * Caller authenticates complete before/after evidence, execution identity,
 * actual contract semantics and all unmodeled effects. No trace engine,
 * signer or transaction submission.
 */
class ObligationReview final {
public:
    [[nodiscard]] static auto capture(const Terms& terms, const Observation& observed,
        std::span<const Obligation> intent, const ObligationEvidence& evidence,
        std::uint64_t now) -> std::expected<ObligationReview, ObligationFailure>;

    ObligationReview(const ObligationReview&) = default;
    auto operator=(const ObligationReview&) -> ObligationReview& = delete;

    [[nodiscard]] auto terms() const -> Terms;
    [[nodiscard]] auto observation() const -> Observation;
    [[nodiscard]] auto economics() const noexcept -> Economics;
    [[nodiscard]] auto obligations() const -> std::vector<Obligation>;

    [[nodiscard]] auto approve(const Observation& current, const ObligationEvidence& evidence,
        std::uint64_t now, Decision decision) const -> std::expected<Approved, ObligationFailure>;

private:
    ObligationReview(const Review& economic, std::vector<Obligation> obligations);

    Review m_economic;
    std::vector<Obligation> m_obligations;
};

}
