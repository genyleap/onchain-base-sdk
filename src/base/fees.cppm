module;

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
