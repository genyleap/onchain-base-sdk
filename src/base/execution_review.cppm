module;

#include <cstddef>
#include <cstdint>
#include <expected>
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

}
