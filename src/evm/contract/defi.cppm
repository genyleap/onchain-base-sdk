module;

#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <variant>
#include <vector>

export module onchain.evm.contract.defi;

import onchain.core;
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
