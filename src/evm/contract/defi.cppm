module;

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <variant>
#include <vector>

export module onchain.evm.contract.defi;

import onchain.core;
import onchain.crypto;
import onchain.encoding.abi;
import onchain.evm.contract;

export namespace onchain::evm::contract::defi {

/** @brief Local financial call policy and wire projection failures. */
enum class Error {
    InvalidIdentity,
    InvalidAmount,
    InvalidPath,
    Expired,
    InvalidResult
};

using Failure = std::variant<Error, contract::Error, encoding::abi::Error>;
using PreparedCall = std::expected<contract::Call, Failure>;

/** @brief Explicit caller-observed time and authorized deadline, in Unix seconds. */
struct Deadline final {
    std::uint64_t observedSeconds;
    std::uint64_t expiresSeconds;
};

/** @brief Exact raw token units; minimum must be positive and not exceed desired. */
struct LiquidityLimit final {
    core::UInt256 desired;
    core::UInt256 minimum;
};

namespace uniswap_v2 {

inline constexpr std::size_t maximumPathTokens{5};

/** @brief Passive reference V2 router quote; path must contain 2–5 distinct tokens. */
[[nodiscard]] auto getAmountsOut(Target router, const core::UInt256& amountIn,
    std::span<const core::Address> path) -> PreparedCall;

/** @brief Decode quote array against exact input and requested path length.
 * @note Quotes are observations, not executable prices or independent state proof.
 */
[[nodiscard]] auto decodeAmountsOut(std::span<const std::uint8_t> result,
    const core::UInt256& expectedInput, std::size_t expectedPathTokens)
    -> std::expected<std::vector<core::UInt256>, Failure>;

/** @brief Passive exact-input ERC20 swap with positive explicit output floor and deadline.
 * @note Caller authenticates router, tokens, recipient, timestamp, allowance and quote.
 * All calls in this module require zero native value. No approval or dispatch.
 * Fee-on-transfer, rebasing, native token and cyclic paths are outside this profile.
 */
[[nodiscard]] auto swapExactTokensForTokens(Target router, const core::UInt256& amountIn,
    const core::UInt256& minimumOut, std::span<const core::Address> path,
    const core::Address& recipient, Deadline deadline) -> PreparedCall;

/** @brief Add liquidity with independent positive minima and desired raw units. */
[[nodiscard]] auto addLiquidity(Target router, const core::Address& tokenA,
    const core::Address& tokenB, const LiquidityLimit& a, const LiquidityLimit& b,
    const core::Address& recipient, Deadline deadline) -> PreparedCall;

/** @brief Remove exact LP units with positive minima for both output assets. */
[[nodiscard]] auto removeLiquidity(Target router, const core::Address& tokenA,
    const core::Address& tokenB, const core::UInt256& liquidity,
    const core::UInt256& minimumA, const core::UInt256& minimumB,
    const core::Address& recipient, Deadline deadline) -> PreparedCall;

}

namespace uniswap_v3 {

/** @brief Reference ISwapRouter (deadline-bearing), not SwapRouter02 or Universal Router. */
enum class Direction { ExactInput, ExactOutput };
inline constexpr std::size_t maximumHops{4};

/** @brief Forward token order for both directions; fees are millionths, one per hop. */
[[nodiscard]] auto packPath(std::span<const core::Address> tokens,
    std::span<const std::uint32_t> fees, Direction direction)
    -> std::expected<std::vector<std::uint8_t>, Error>;

/** @brief Exact input with minimum output, or exact output with maximum input. */
[[nodiscard]] auto swap(Target router, std::span<const core::Address> tokens,
    std::span<const std::uint32_t> fees, Direction direction,
    const core::UInt256& amount, const core::UInt256& limit,
    const core::Address& recipient, Deadline deadline) -> PreparedCall;

/** @brief QuoterV2 simulation plan, not a transaction or executable price. */
[[nodiscard]] auto quote(Target quoter, std::span<const core::Address> tokens,
    std::span<const std::uint32_t> fees, Direction direction,
    const core::UInt256& amount) -> PreparedCall;

struct Quote final {
    core::UInt256 amount;
    std::vector<core::UInt256> sqrtPricesX96;
    std::vector<std::uint32_t> initializedTicksCrossed;
    core::UInt256 gasEstimate;
};

[[nodiscard]] auto decodeQuote(std::span<const std::uint8_t> result,
    std::size_t expectedHops) -> std::expected<Quote, Failure>;

/** @brief Single-pool reference router swap.
 * @note Exact input requires an explicit nonzero price limit and may spend less
 * than the input cap. Exact output requires zero price limit so the reference
 * router enforces full delivery. Caller verifies current pool price and state.
 */
[[nodiscard]] auto swapSingle(Target router, const core::Address& tokenIn,
    const core::Address& tokenOut, std::uint32_t fee, Direction direction,
    const core::UInt256& amount, const core::UInt256& limit,
    const core::UInt256& sqrtPriceLimitX96, const core::Address& recipient,
    Deadline deadline) -> PreparedCall;

/** @brief SwapRouter02 reference profile; always wrapped in deadline-checked
 * multicall with exactly one typed swap. No unguarded inner call is exposed.
 */
[[nodiscard]] auto swapRouter02(Target router, std::span<const core::Address> tokens,
    std::span<const std::uint32_t> fees, Direction direction,
    const core::UInt256& amount, const core::UInt256& limit,
    const core::Address& recipient, Deadline deadline) -> PreparedCall;

[[nodiscard]] auto swapSingleRouter02(Target router, const core::Address& tokenIn,
    const core::Address& tokenOut, std::uint32_t fee, Direction direction,
    const core::UInt256& amount, const core::UInt256& limit,
    const core::UInt256& sqrtPriceLimitX96, const core::Address& recipient,
    Deadline deadline) -> PreparedCall;

/** @brief Strict single-result multicall projection against the requested limit. */
[[nodiscard]] auto decodeRouter02Result(std::span<const std::uint8_t> result,
    Direction direction, const core::UInt256& limit) -> std::expected<core::UInt256, Failure>;

/** @brief Reference position manager read. Owner is independently read via ERC721.
 * @note Caller correlates token ID, manager and block; operator is not the owner.
 */
[[nodiscard]] auto positions(Target manager, const core::UInt256& tokenId) -> PreparedCall;

struct Position final {
    core::UInt256 nonce;
    core::Address approvedOperator;
    core::Address token0;
    core::Address token1;
    std::uint32_t fee;
    std::int32_t tickLower;
    std::int32_t tickUpper;
    core::UInt256 liquidity;
    core::UInt256 feeGrowthInside0LastX128;
    core::UInt256 feeGrowthInside1LastX128;
    core::UInt256 tokensOwed0;
    core::UInt256 tokensOwed1;
};

/** @brief Strict widths and range, with independently authenticated tick spacing. */
[[nodiscard]] auto decodePosition(std::span<const std::uint8_t> result,
    std::int32_t tickSpacing) -> std::expected<Position, Failure>;

/** @brief Caller-authenticated pool tick spacing; tokens in ascending address order. */
struct PositionRange final {
    core::Address token0;
    core::Address token1;
    std::uint32_t fee;
    std::int32_t tickLower;
    std::int32_t tickUpper;
    std::int32_t tickSpacing;
};

/** @brief Both sides require positive minima in this deliberately two-sided profile. */
[[nodiscard]] auto mint(Target manager, const PositionRange& range,
    const LiquidityLimit& a, const LiquidityLimit& b,
    const core::Address& recipient, Deadline deadline) -> PreparedCall;

[[nodiscard]] auto increaseLiquidity(Target manager, const core::UInt256& tokenId,
    const LiquidityLimit& a, const LiquidityLimit& b, Deadline deadline) -> PreparedCall;

[[nodiscard]] auto decreaseLiquidity(Target manager, const core::UInt256& tokenId,
    const core::UInt256& liquidity, const core::UInt256& minimum0,
    const core::UInt256& minimum1, Deadline deadline) -> PreparedCall;

/** @brief Explicit uint128 collection caps; zero permitted on one side only. */
[[nodiscard]] auto collect(Target manager, const core::UInt256& tokenId,
    const core::Address& recipient, const core::UInt256& maximum0,
    const core::UInt256& maximum1) -> PreparedCall;

}

namespace uniswap_v4 {

/** @brief V4 pool key. Zero currency0 denotes native ETH; currency1 is ERC20.
 * @note Ordinary call plans remain static-fee and hookless. */
struct PoolKey final {
    core::Address currency0;
    core::Address currency1;
    std::uint32_t fee;
    std::int32_t tickSpacing;
    core::Address hooks;
};

using PoolFailure = std::variant<Error, encoding::abi::Error, crypto::Error>;

/** @brief Protocol pool identifier; chain and manager are not part of this hash. */
[[nodiscard]] auto poolId(const PoolKey& pool, const crypto::KeccakProvider& provider)
    -> std::expected<core::Hash256, PoolFailure>;

/** @brief V4 fee flag, not a numeric fee in millionths. */
inline constexpr std::uint32_t dynamicFeeFlag{0x800000};

/** @brief Narrow beforeSwap-only hook profile, without returned deltas.
 * @note This is address/fee shape validation, not behavior authentication.
 */
[[nodiscard]] auto beforeSwapHookPool(const PoolKey& pool) noexcept -> bool;

struct Slot0 final {
    core::UInt256 sqrtPriceX96;
    std::int32_t tick;
    std::uint32_t protocolFee;
    std::uint32_t lpFee;
};

/** @brief Passive StateView read; caller verifies its manager and block. */
[[nodiscard]] auto getSlot0(Target stateView, const core::Hash256& pool)
    -> PreparedCall;
[[nodiscard]] auto decodeSlot0(std::span<const std::uint8_t> result)
    -> std::expected<Slot0, Failure>;

/** @brief Exact caller-reviewed hook swap with independently selected code hash.
 * @note Empty hookData only; ERC20 input; no returned-delta permissions.
 * maximumObservedLpFee bounds the observed cached fee, NOT an execution-time
 * fee override. Output floor/input cap and hop-price bound are on-wire limits.
 */
struct HookSwapTerms final {
    Target router;
    Target manager;
    PoolKey pool;
    core::Address caller;
    core::Hash256 expectedHookCodeHash;
    bool zeroForOne;
    uniswap_v3::Direction direction;
    core::UInt256 amount;
    core::UInt256 limit;
    core::UInt256 minimumHopPriceX36;
    std::uint32_t maximumObservedLpFee;
    std::uint64_t expiresSeconds;
};

struct HookObservation final {
    Target router;
    Target manager;
    core::Hash256 poolId;
    core::Hash256 hookCodeHash;
    core::Hash256 blockHash;
    std::uint64_t blockNumber;
    std::uint64_t blockUnixSeconds;
    Slot0 slot;
};

enum class HookDecision { Undecided, Approve, Reject };
enum class HookError { InvalidObservation, ObservationChanged, FeeBound, NotApproved };
using HookFailure = std::variant<Failure, PoolFailure, HookError>;

/** @brief Immutable narrow hook review. Caller independently authenticates
 * hook semantics, code/dependencies, manager/router, same-block evidence,
 * execution sender and decision. Code hash alone is not a behavior proof.
 */
class HookSwapReview final {
public:
    [[nodiscard]] static auto capture(const HookSwapTerms& terms,
        const HookObservation& observed, std::uint64_t now,
        const crypto::KeccakProvider& provider) -> std::expected<HookSwapReview, HookFailure>;

    HookSwapReview(const HookSwapReview&) = default;
    auto operator=(const HookSwapReview&) -> HookSwapReview& = delete;

    [[nodiscard]] auto terms() const noexcept -> HookSwapTerms;
    [[nodiscard]] auto observation() const noexcept -> HookObservation;

    /** @brief Return passive fixed swap/settle/take calldata only after approval.
     * @note Actual fee may change; no execution-time fee cap is encoded.
     */
    [[nodiscard]] auto prepare(const HookObservation& current, std::uint64_t now,
        HookDecision decision) const -> std::expected<contract::Call, HookFailure>;

private:
    HookSwapReview(HookSwapTerms terms, HookObservation observed, std::uint64_t now) noexcept;
    HookSwapTerms m_terms;
    HookObservation m_observed;
    std::uint64_t m_reviewedAt;
};

/** @brief Pinned Universal Router V4 single-pool input cap and output floor.
 * @note SETTLE_ALL and TAKE_ALL bind currency debts/credits to the caller.
 * Zero native value; no arbitrary actions, hooks, dispatch or approval.
 */
[[nodiscard]] auto swapExactInput(Target router, const PoolKey& pool, bool zeroForOne,
    const core::UInt256& amountIn, const core::UInt256& minimumOut,
    const core::UInt256& minimumHopPriceX36, Deadline deadline) -> PreparedCall;

/** @brief Pinned reference exact-output action with full-delivery enforcement. */
[[nodiscard]] auto swapExactOutput(Target router, const PoolKey& pool, bool zeroForOne,
    const core::UInt256& amountOut, const core::UInt256& maximumIn,
    const core::UInt256& minimumHopPriceX36, Deadline deadline) -> PreparedCall;

/** @brief Forward-ordered pool route; 2–4 hops, distinct currencies, hookless.
 * @note Zero-value swap APIs reject native input; native output/intermediate is allowed.
 * @note Exact output uses the same hop order, with previous rather than next
 * currency encoded in each PathKey. Prices are in forward hop order.
 */
inline constexpr std::size_t maximumHops{4};

/** @brief Per-hop reviewed cached fee, minimum price and expected hook code.
 * @note Hookless hops require a zero code hash. Hooked hops require a nonzero
 * code hash and the narrow beforeSwap-only permission profile.
 */
struct HookPathHop final {
    PoolKey pool;
    core::Hash256 expectedHookCodeHash;
    core::UInt256 minimumHopPriceX36;
    std::uint32_t maximumObservedLpFee;
};

/** @brief Forward route of two to four distinct ERC20 currency hops. */
struct HookPathTerms final {
    Target router;
    Target manager;
    core::Address caller;
    core::Address currencyIn;
    uniswap_v3::Direction direction;
    core::UInt256 amount;
    core::UInt256 limit;
    std::uint64_t expiresSeconds;
    std::vector<HookPathHop> hops;
};

/** @brief Passive zero-value route with an explicit required transaction sender. */
struct HookPathCall final {
    contract::Call call;
    core::Address requiredSender;
};

/** @brief Immutable reviewed path, including at least one beforeSwap-only hook.
 * @note All observations must describe the same authenticated block, router
 * and manager in forward route order. Empty hookData, no native funding or
 * returned-delta permissions. Cached fee limits are not execution-time caps.
 * Caller independently qualifies each hook, dependencies, deployment,
 * observation and actual sender; this is not a behavior proof.
 */
class HookPathReview final {
public:
    [[nodiscard]] static auto capture(const HookPathTerms& terms,
        std::span<const HookObservation> observed, std::uint64_t now,
        const crypto::KeccakProvider& provider) -> std::expected<HookPathReview, HookFailure>;

    HookPathReview(const HookPathReview&) = default;
    auto operator=(const HookPathReview&) -> HookPathReview& = delete;

    [[nodiscard]] auto terms() const -> HookPathTerms;
    [[nodiscard]] auto observations() const -> std::vector<HookObservation>;

    [[nodiscard]] auto prepare(std::span<const HookObservation> current,
        std::uint64_t now, HookDecision decision) const -> std::expected<HookPathCall, HookFailure>;

private:
    HookPathReview(HookPathTerms terms, std::vector<HookObservation> observed,
        std::uint64_t reviewedAt) noexcept;

    HookPathTerms m_terms;
    std::vector<HookObservation> m_observed;
    std::uint64_t m_reviewedAt;
};

[[nodiscard]] auto swapPath(Target router, std::span<const PoolKey> pools,
    const core::Address& currencyIn, uniswap_v3::Direction direction,
    const core::UInt256& amount, const core::UInt256& limit,
    std::span<const core::UInt256> minimumHopPricesX36, Deadline deadline) -> PreparedCall;

/** @brief Explicit native funding policy for a caller-authenticated funding domain.
 * @note The pinned router/manager sweep returns its ENTIRE native balance, not just
 * excess msg.value. Use only if the caller independently establishes and
 * authorizes that balance domain; never assume shared-router funds are yours.
 */
enum class NativeRefund { EntireContractBalanceToCaller = 1 };

/** @brief Passive payable plan. Value is exact wei; no signing or dispatch. */
struct NativeCall final {
    contract::Call call;
    core::UInt256 value;
};

[[nodiscard]] auto swapNativeInput(Target router, const PoolKey& pool,
    uniswap_v3::Direction direction, const core::UInt256& amount,
    const core::UInt256& limit, const core::UInt256& minimumHopPriceX36,
    Deadline deadline, NativeRefund refund) -> std::expected<NativeCall, Failure>;

[[nodiscard]] auto swapNativeInputPath(Target router, std::span<const PoolKey> pools,
    uniswap_v3::Direction direction, const core::UInt256& amount,
    const core::UInt256& limit, std::span<const core::UInt256> minimumHopPricesX36,
    Deadline deadline, NativeRefund refund) -> std::expected<NativeCall, Failure>;

/** @brief Reference V4Quoter simulation; one to four pools.
 * @note Quotes do not prove full delivery or execution readiness.
 */
[[nodiscard]] auto quotePath(Target quoter, std::span<const PoolKey> pools,
    const core::Address& currencyIn, uniswap_v3::Direction direction,
    const core::UInt256& amount) -> PreparedCall;

struct Quote final {
    core::UInt256 amount;
    core::UInt256 gasEstimate;
};

[[nodiscard]] auto decodeQuote(std::span<const std::uint8_t> result)
    -> std::expected<Quote, Failure>;

/** @brief Read the exact pool and packed position info, and liquidity separately.
 * @note Correlate both results with the requested token and same block externally.
 */
[[nodiscard]] auto getPoolAndPositionInfo(Target manager, const core::UInt256& tokenId)
    -> PreparedCall;
[[nodiscard]] auto getPositionLiquidity(Target manager, const core::UInt256& tokenId)
    -> PreparedCall;

struct PositionInfo final {
    PoolKey pool;
    core::Hash256 poolId;
    std::int32_t tickLower;
    std::int32_t tickUpper;
    bool hasSubscriber;
};

/** @brief Validate the packed 200-bit pool prefix against full computed PoolId. */
[[nodiscard]] auto decodePositionInfo(std::span<const std::uint8_t> result,
    const crypto::KeccakProvider& provider) -> std::expected<PositionInfo, PoolFailure>;
[[nodiscard]] auto decodePositionLiquidity(std::span<const std::uint8_t> result)
    -> std::expected<core::UInt256, Failure>;

/** @brief Mint exact liquidity with explicit spending caps and owner.
 * @note Pool is already initialized. Native-funded mint/increase are not
 * supported by these zero-value APIs; no arbitrary actions.
 */
[[nodiscard]] auto mint(Target manager, const PoolKey& pool,
    std::int32_t tickLower, std::int32_t tickUpper, const core::UInt256& liquidity,
    const core::UInt256& maximum0, const core::UInt256& maximum1,
    const core::Address& owner, Deadline deadline) -> PreparedCall;

/** @brief Add exact liquidity to a caller-authenticated position; close both deltas
 * to the transaction caller (fees may offset principal). */
[[nodiscard]] auto increaseLiquidity(Target manager, const PoolKey& pool,
    const core::UInt256& tokenId, const core::UInt256& liquidity,
    const core::UInt256& maximum0, const core::UInt256& maximum1,
    Deadline deadline) -> PreparedCall;

/** @brief Payable native/ ERC20 position mint or increase; native cap is msg.value.
 * @note Same explicit whole-balance refund policy as native swaps. Caller
 * independently authenticates isolated funding domain, pool and owner.
 */
[[nodiscard]] auto mintNative(Target manager, const PoolKey& pool,
    std::int32_t tickLower, std::int32_t tickUpper, const core::UInt256& liquidity,
    const core::UInt256& maximum0, const core::UInt256& maximum1,
    const core::Address& owner, Deadline deadline, NativeRefund refund)
    -> std::expected<NativeCall, Failure>;

[[nodiscard]] auto increaseNativeLiquidity(Target manager, const PoolKey& pool,
    const core::UInt256& tokenId, const core::UInt256& liquidity,
    const core::UInt256& maximum0, const core::UInt256& maximum1,
    Deadline deadline, NativeRefund refund) -> std::expected<NativeCall, Failure>;

/** @brief Collect accrued fees via zero-liquidity decrease and TAKE_PAIR.
 * @note No arbitrary recipient sentinel, no guarantee of a nonzero payout.
 */
[[nodiscard]] auto collectFees(Target manager, const PoolKey& pool,
    const core::UInt256& tokenId, const core::Address& recipient, Deadline deadline)
    -> PreparedCall;

/** @brief Decrease position with explicit minima and recipient.
 * @note Caller independently authenticates the position's exact pool and owner.
 */
[[nodiscard]] auto decreaseLiquidity(Target manager, const PoolKey& pool,
    const core::UInt256& tokenId, const core::UInt256& liquidity,
    const core::UInt256& minimum0, const core::UInt256& minimum1,
    const core::Address& recipient, Deadline deadline) -> PreparedCall;

/** @brief Static-fee ERC20 pool with exactly beforeAdd and beforeRemove permissions.
 * @note No returned deltas, swap hooks or arbitrary hookData.
 */
[[nodiscard]] auto liquidityHookPool(const PoolKey& pool) noexcept -> bool;

enum class HookLiquidityAction { Mint, Increase, Decrease, Collect };

/** @brief Direct-owner position intent with exact principal limits.
 * @note Mint has no tokenId; existing positions must have one. Collect
 * requires zero liquidity and limits; no guaranteed fee payout.
 */
struct HookLiquidityTerms final {
    Target positionManager;
    Target poolManager;
    PoolKey pool;
    core::Address owner;
    core::Hash256 expectedHookCodeHash;
    HookLiquidityAction action;
    std::optional<core::UInt256> tokenId;
    std::int32_t tickLower;
    std::int32_t tickUpper;
    core::UInt256 liquidity;
    core::UInt256 limit0;
    core::UInt256 limit1;
    std::uint64_t expiresSeconds;
};

struct HookPositionState final {
    core::UInt256 tokenId;
    core::Address owner;
    PositionInfo info;
    core::UInt256 liquidity;
};

/** @brief Caller-authenticated common-block state and exact position, if existing. */
struct HookLiquidityObservation final {
    Target positionManager;
    Target poolManager;
    core::Hash256 poolId;
    core::Hash256 hookCodeHash;
    core::Hash256 blockHash;
    std::uint64_t blockNumber;
    std::uint64_t blockUnixSeconds;
    Slot0 slot;
    std::optional<HookPositionState> position;
};

/** @brief Passive zero-value position plan, direct owner as required sender. */
struct HookLiquidityCall final {
    contract::Call call;
    core::Address requiredSender;
};

/** @brief Immutable reviewed liquidity intent. Caller authenticates hook
 * behavior, dependencies, deployments, exact position/owner and same-block
 * observations. Subscribers are excluded. No dispatch or runtime guarantee.
 */
class HookLiquidityReview final {
public:
    [[nodiscard]] static auto capture(const HookLiquidityTerms& terms,
        const HookLiquidityObservation& observed, std::uint64_t now,
        const crypto::KeccakProvider& provider) -> std::expected<HookLiquidityReview, HookFailure>;

    HookLiquidityReview(const HookLiquidityReview&) = default;
    auto operator=(const HookLiquidityReview&) -> HookLiquidityReview& = delete;

    [[nodiscard]] auto terms() const noexcept -> HookLiquidityTerms;
    [[nodiscard]] auto observation() const noexcept -> HookLiquidityObservation;
    [[nodiscard]] auto prepare(const HookLiquidityObservation& current, std::uint64_t now,
        HookDecision decision) const -> std::expected<HookLiquidityCall, HookFailure>;

private:
    HookLiquidityReview(HookLiquidityTerms terms, HookLiquidityObservation observed,
        std::uint64_t reviewedAt) noexcept;

    HookLiquidityTerms m_terms;
    HookLiquidityObservation m_observed;
    std::uint64_t m_reviewedAt;
};

/** @brief Passive Permit2 allowance query; deployment and chain selected by caller. */
[[nodiscard]] auto allowance(Target permit2, const core::Address& owner,
    const core::Address& token, const core::Address& spender) -> PreparedCall;

struct Allowance final {
    core::UInt256 amount;
    std::uint64_t expiration;
    std::uint64_t nonce;
};

[[nodiscard]] auto decodeAllowance(std::span<const std::uint8_t> result)
    -> std::expected<Allowance, Failure>;

/** @brief Prepare finite exact allowance, at most 24 hours, to an explicit spender.
 * @note Requires separately authorized amount and expiry; no signature or dispatch.
 * Unlimited sentinel rejected; token-level allowance remains independently required.
 */
[[nodiscard]] auto approve(Target permit2, Target spender, const core::Address& token,
    const core::UInt256& amount, Deadline expiry) -> PreparedCall;

/** @brief Single-token AllowanceTransfer permit (not SignatureTransfer). */
struct PermitTerms final {
    Target permit2;
    Target spender;
    core::Address owner;
    core::Address token;
    core::UInt256 amount;
    std::uint64_t expiration;
    std::uint64_t nonce;
    std::uint64_t signatureDeadline;
};

/** @brief Caller-authenticated same-block observation of exact allowance and domain. */
struct PermitObservation final {
    Target permit2;
    core::Address owner;
    core::Address token;
    core::Address spender;
    core::Hash256 blockHash;
    std::uint64_t blockNumber;
    std::uint64_t blockUnixSeconds;
    core::Hash256 domainSeparator;
    Allowance allowance;
};

enum class PermitError {
    InvalidObservation,
    ObservationChanged,
    DomainMismatch,
    InvalidNonce,
    NotApproved,
    WrongSigner
};

enum class PermitDecision { Undecided, Approve, Reject };
using PermitFailure = std::variant<Failure, crypto::Error, PermitError>;

struct PermitHashes final {
    core::Hash256 domainSeparator;
    core::Hash256 detailsHash;
    core::Hash256 structHash;
    core::Hash256 digest;
};

/** @brief Read deployed Permit2 EIP-712 domain; caller correlates the response. */
[[nodiscard]] auto permitDomain(Target permit2) -> PreparedCall;
[[nodiscard]] auto decodePermitDomain(std::span<const std::uint8_t> result)
    -> std::expected<core::Hash256, Failure>;

/** @brief Immutable caller-attested permit review. No keys, network or signer.
 * @note The 24-hour allowance cap, 120-second observation freshness, strict
 * nonce and signature deadline policy are local constraints. Caller authenticates
 * the observation, providers and human decision. No on-chain replay guarantee.
 */
class PermitReview final {
public:
    [[nodiscard]] static auto capture(const PermitTerms& terms,
        const PermitObservation& observed, std::uint64_t now,
        const crypto::KeccakProvider& keccak) -> std::expected<PermitReview, PermitFailure>;

    PermitReview(const PermitReview&) = default;
    auto operator=(const PermitReview&) -> PermitReview& = delete;

    [[nodiscard]] auto terms() const noexcept -> PermitTerms;
    [[nodiscard]] auto observation() const noexcept -> PermitObservation;
    [[nodiscard]] auto hashes() const noexcept -> PermitHashes;

    /** @brief Verify external canonical EOA signature and explicit approval of
     * this exact review, then prepare zero-value permit calldata.
     * @note Same block/allowance/domain required. EIP-1271 and EIP-2098
     * are outside this profile. A new block requires fresh review.
     */
    [[nodiscard]] auto prepare(const PermitObservation& current, std::uint64_t now,
        PermitDecision decision, const crypto::Signature& signature,
        const crypto::KeccakProvider& keccak, const crypto::RecoveryProvider& recovery) const
        -> std::expected<contract::Call, PermitFailure>;

private:
    PermitReview(PermitTerms terms, PermitObservation observed, PermitHashes hashes,
        std::uint64_t reviewedAt) noexcept;

    PermitTerms m_terms;
    PermitObservation m_observed;
    PermitHashes m_hashes;
    std::uint64_t m_reviewedAt;
};

/** @brief Bounded ordered batch of single-token PermitTerms sharing owner,
 * spender, Permit2 target and signature deadline. Each token has its own nonce.
 */
inline constexpr std::size_t maximumPermitBatchTokens{16};

/** @brief Immutable review of PermitBatch (AllowanceTransfer).
 * @note All terms and observations are copied in signed order. Require 2–16
 * distinct tokens, the same authenticated block/domain and matching allowances.
 * The same local expiry, recovery, explicit approval and trust requirements
 * as PermitReview apply to every entry. No SignatureTransfer or dispatch.
 * detailsHash in hashes() is the EIP-712 hash of concatenated detail hashes.
 */
class PermitBatchReview final {
public:
    [[nodiscard]] static auto capture(std::span<const PermitTerms> terms,
        std::span<const PermitObservation> observed, std::uint64_t now,
        const crypto::KeccakProvider& keccak) -> std::expected<PermitBatchReview, PermitFailure>;

    PermitBatchReview(const PermitBatchReview&) = default;
    auto operator=(const PermitBatchReview&) -> PermitBatchReview& = delete;

    [[nodiscard]] auto terms() const -> std::vector<PermitTerms>;
    [[nodiscard]] auto observations() const -> std::vector<PermitObservation>;
    [[nodiscard]] auto hashes() const noexcept -> PermitHashes;

    [[nodiscard]] auto prepare(std::span<const PermitObservation> current, std::uint64_t now,
        PermitDecision decision, const crypto::Signature& signature,
        const crypto::KeccakProvider& keccak, const crypto::RecoveryProvider& recovery) const
        -> std::expected<contract::Call, PermitFailure>;

private:
    PermitBatchReview(std::vector<PermitTerms> terms, std::vector<PermitObservation> observed,
        PermitHashes hashes, std::uint64_t reviewedAt) noexcept;

    std::vector<PermitTerms> m_terms;
    std::vector<PermitObservation> m_observed;
    PermitHashes m_hashes;
    std::uint64_t m_reviewedAt;
};

/** @brief Unordered SignatureTransfer nonce split (uint248 word, uint8 bit). */
struct TransferNonce final {
    core::UInt256 word;
    std::uint8_t bit;
    core::UInt256 mask;
};

[[nodiscard]] auto splitTransferNonce(const core::UInt256& nonce) noexcept -> TransferNonce;
[[nodiscard]] auto transferNonceUsed(const core::UInt256& nonce,
    const core::UInt256& bitmap) noexcept -> bool;

/** @brief Passive owner-specific bitmap read for the selected nonce. */
[[nodiscard]] auto transferNonceBitmap(Target permit2, const core::Address& owner,
    const core::UInt256& nonce) -> PreparedCall;
[[nodiscard]] auto decodeTransferNonceBitmap(std::span<const std::uint8_t> result)
    -> std::expected<core::UInt256, Failure>;

/** @brief Invalidate only the selected unordered nonce; actual sender is its owner. */
[[nodiscard]] auto invalidateTransferNonce(Target permit2, const core::UInt256& nonce)
    -> PreparedCall;

/** @brief Single-token SignatureTransfer terms, separate from AllowanceTransfer.
 * @note This initial direct-owner profile requires spender.address == owner.
 * The protocol signs the spender and amount cap, not the recipient. The actual
 * owner must authorize the transaction containing the exact recipient and amount.
 */
struct SignatureTransferTerms final {
    Target permit2;
    Target spender;
    core::Address owner;
    core::Address token;
    core::Address recipient;
    core::UInt256 amount;
    core::UInt256 nonce;
    std::uint64_t deadline;
};

struct SignatureTransferObservation final {
    Target permit2;
    core::Address owner;
    core::UInt256 nonce;
    core::Hash256 blockHash;
    std::uint64_t blockNumber;
    std::uint64_t blockUnixSeconds;
    core::Hash256 domainSeparator;
    core::UInt256 bitmap;
};

/** @brief Passive zero-value call with an explicit required transaction sender. */
struct SignatureTransferCall final {
    contract::Call call;
    core::Address requiredSender;
};

/** @brief Immutable direct-owner review; no signing, broadcasting or key custody.
 * @note Unused nonce, exact same observation, positive finite amount, deadline
 * at most 120s from observed block time, canonical EOA signature and explicit
 * approval required. Caller independently authenticates deployment, token,
 * owner, state, signature providers and actual transaction sender.
 */
class SignatureTransferReview final {
public:
    [[nodiscard]] static auto capture(const SignatureTransferTerms& terms,
        const SignatureTransferObservation& observed, std::uint64_t now,
        const crypto::KeccakProvider& keccak)
        -> std::expected<SignatureTransferReview, PermitFailure>;

    /** @brief Fixed TransferIntent(address recipient,uint256 amount) witness.
     * @note Direct-owner only. Permit2 authenticates the witness hash but does
     * not compare its fields to transferDetails; actual sender must authorize
     * the transaction. The SDK derives both from the same immutable terms.
     */
    [[nodiscard]] static auto captureWitness(const SignatureTransferTerms& terms,
        const SignatureTransferObservation& observed, std::uint64_t now,
        const crypto::KeccakProvider& keccak)
        -> std::expected<SignatureTransferReview, PermitFailure>;

    [[nodiscard]] auto witness() const noexcept -> std::optional<core::Hash256>;

    SignatureTransferReview(const SignatureTransferReview&) = default;
    auto operator=(const SignatureTransferReview&) -> SignatureTransferReview& = delete;

    [[nodiscard]] auto terms() const noexcept -> SignatureTransferTerms;
    [[nodiscard]] auto observation() const noexcept -> SignatureTransferObservation;
    [[nodiscard]] auto hashes() const noexcept -> PermitHashes;

    [[nodiscard]] auto prepare(const SignatureTransferObservation& current,
        std::uint64_t now, PermitDecision decision, const crypto::Signature& signature,
        const crypto::KeccakProvider& keccak, const crypto::RecoveryProvider& recovery) const
        -> std::expected<SignatureTransferCall, PermitFailure>;

private:
    SignatureTransferReview(SignatureTransferTerms terms, SignatureTransferObservation observed,
        PermitHashes hashes, std::uint64_t reviewedAt,
        std::optional<core::Hash256> witness = {}) noexcept;

    std::optional<core::Hash256> m_witness;
    SignatureTransferTerms m_terms;
    SignatureTransferObservation m_observed;
    PermitHashes m_hashes;
    std::uint64_t m_reviewedAt;
};

/** @brief Ordered direct-owner batch transfer with a single unordered nonce.
 * @note 2–16 distinct tokens; all entries share owner, spender, target, nonce
 * and deadline. Each requested amount equals its signed cap. Recipients are
 * reviewed transaction fields, not fields of the standard signed message.
 */
class SignatureTransferBatchReview final {
public:
    [[nodiscard]] static auto capture(std::span<const SignatureTransferTerms> terms,
        const SignatureTransferObservation& observed, std::uint64_t now,
        const crypto::KeccakProvider& keccak)
        -> std::expected<SignatureTransferBatchReview, PermitFailure>;

    /** @brief Fixed ordered BatchTransferIntent witness over all recipients and amounts.
     * @note Direct-owner only; Permit2 does not interpret witness fields.
     */
    [[nodiscard]] static auto captureWitness(std::span<const SignatureTransferTerms> terms,
        const SignatureTransferObservation& observed, std::uint64_t now,
        const crypto::KeccakProvider& keccak)
        -> std::expected<SignatureTransferBatchReview, PermitFailure>;

    [[nodiscard]] auto witness() const noexcept -> std::optional<core::Hash256>;

    SignatureTransferBatchReview(const SignatureTransferBatchReview&) = default;
    auto operator=(const SignatureTransferBatchReview&) -> SignatureTransferBatchReview& = delete;

    [[nodiscard]] auto terms() const -> std::vector<SignatureTransferTerms>;
    [[nodiscard]] auto observation() const noexcept -> SignatureTransferObservation;
    [[nodiscard]] auto hashes() const noexcept -> PermitHashes;

    [[nodiscard]] auto prepare(const SignatureTransferObservation& current,
        std::uint64_t now, PermitDecision decision, const crypto::Signature& signature,
        const crypto::KeccakProvider& keccak, const crypto::RecoveryProvider& recovery) const
        -> std::expected<SignatureTransferCall, PermitFailure>;

private:
    SignatureTransferBatchReview(std::vector<SignatureTransferTerms> terms,
        SignatureTransferObservation observed, PermitHashes hashes, std::uint64_t reviewedAt,
        std::optional<core::Hash256> witness = {}) noexcept;

    std::optional<core::Hash256> m_witness;
    std::vector<SignatureTransferTerms> m_terms;
    SignatureTransferObservation m_observed;
    PermitHashes m_hashes;
    std::uint64_t m_reviewedAt;
};

/** @brief Atomic same-spender lockdown of 2–16 distinct token allowances.
 * @note The actual owner must send the transaction. Nonces remain unchanged.
 */
[[nodiscard]] auto revokeAllowances(Target permit2, Target spender,
    std::span<const core::Address> tokens) -> PreparedCall;

/** @brief Caller-owned allowance revocation. Does not invalidate unused permits. */
[[nodiscard]] auto revokeAllowance(Target permit2, Target spender, const core::Address& token)
    -> PreparedCall;

/** @brief Caller-owned nonce invalidation, strictly increasing by at most 65535.
 * @note Separate from revocation; observedNonce must be authenticated for msg.sender.
 */
[[nodiscard]] auto invalidatePermitNonce(Target permit2, Target spender,
    const core::Address& token, std::uint64_t observedNonce, std::uint64_t newNonce)
    -> PreparedCall;

}

namespace aave_v3 {

/** @brief Passive reference V3 pool supply, with exact non-sentinel amount. */
[[nodiscard]] auto supply(Target pool, const core::Address& asset,
    const core::UInt256& amount, const core::Address& beneficiary,
    std::uint16_t referralCode = 0) -> PreparedCall;

/** @brief Exact withdrawal; maximum uint256 withdraw-all sentinel is not accepted. */
[[nodiscard]] auto withdraw(Target pool, const core::Address& asset,
    const core::UInt256& amount, const core::Address& recipient) -> PreparedCall;

/** @brief Variable-rate borrow only; no credit delegation or collateral policy implied. */
[[nodiscard]] auto borrowVariable(Target pool, const core::Address& asset,
    const core::UInt256& amount, const core::Address& beneficiary,
    std::uint16_t referralCode = 0) -> PreparedCall;

/** @brief Exact variable-rate repayment; maximum uint256 repay-all sentinel rejected. */
[[nodiscard]] auto repayVariable(Target pool, const core::Address& asset,
    const core::UInt256& amount, const core::Address& beneficiary) -> PreparedCall;

[[nodiscard]] auto getUserAccountData(Target pool, const core::Address& user) -> PreparedCall;

/** @brief Provider-observed account quantities in protocol-defined base units.
 * @note Threshold and LTV are basis points; health factor is 1e18-scaled.
 * Maximum health factor may represent absence of debt. No solvency decision.
 */
struct AccountData final {
    core::UInt256 totalCollateralBase;
    core::UInt256 totalDebtBase;
    core::UInt256 availableBorrowsBase;
    core::UInt256 liquidationThresholdBps;
    core::UInt256 loanToValueBps;
    core::UInt256 healthFactorWad;
};

[[nodiscard]] auto decodeAccountData(std::span<const std::uint8_t> result)
    -> std::expected<AccountData, Failure>;

}

}
