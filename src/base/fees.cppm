module;

#include <cstdint>
#include <expected>

export module onchain.base.fees;

import onchain.core;

export namespace onchain::base::fees {

/** @brief Explicit fee inputs in gas units and wei; no implicit zero or network observation. */
struct Inputs final {
    core::UInt256 gas;
    core::UInt256 pricePerGas;
    core::UInt256 l1DataFee;
    core::UInt256 operatorFee;
};

/** @brief Exact component breakdown in wei, excluding transferred value. */
struct Breakdown final {
    core::UInt256 l2ExecutionFee;
    core::UInt256 l1DataFee;
    core::UInt256 operatorFee;
    core::UInt256 totalFee;
};

/** @brief Caller-selected formula, not an inferred active fork. */
enum class OperatorFormula {
    Isthmus,
    Jovian
};

struct OperatorInputs final {
    std::uint64_t gas;
    std::uint32_t scalar;
    std::uint64_t constant;
};

enum class OperatorError {
    UnsupportedFormula,
    ArithmeticOverflow
};

/** @brief Compute the exact operator fee formula for explicit non-deposit gas inputs.
 * @note Isthmus floors the product divided by 10^6; Jovian multiplies it by 100.
 * No chain/fork detection, gas/refund inference, or proof of a charged fee.
 */
[[nodiscard]] auto operatorFee(OperatorFormula formula, const OperatorInputs& inputs) noexcept
    -> std::expected<core::UInt256, OperatorError>;

enum class Error {
    ExecutionFeeOverflow,
    TotalFeeOverflow
};

/**
 * @brief Compose explicitly supplied fee inputs with checked 256-bit arithmetic.
 * @note The caller must supply the applicable L1 and operator fee observations
 * (including explicit zero when justified). Estimates are not guaranteed caps,
 * actual receipts, or authorization. No RPC, fork inference or rounding.
 */
[[nodiscard]] auto compose(const Inputs& inputs) noexcept -> std::expected<Breakdown, Error>;

}
