module;

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>

module onchain.base.fees;

import onchain.core;

namespace onchain::base::fees {

namespace {

auto multiply(const core::UInt256& lhs, const core::UInt256& rhs) noexcept
    -> std::expected<core::UInt256, Error>
{
    const auto left = lhs.bytes();
    const auto right = rhs.bytes();
    // Little-endian base-256 limbs for the full 512-bit product.
    // Each accumulator has at most 32 products of 255*255 plus carry.
    std::array<std::uint32_t, 64> limbs{};
    constexpr auto width = core::UInt256::Bytes{}.size();
    for (std::size_t i{}; i < width; ++i) {
        for (std::size_t j{}; j < width; ++j) {
            limbs[i + j] += static_cast<std::uint32_t>(left[width - 1 - i]) *
                            static_cast<std::uint32_t>(right[width - 1 - j]);
        }
    }
    for (std::size_t i{}; i + 1 < limbs.size(); ++i) {
        limbs[i + 1] += limbs[i] >> 8u;
        limbs[i] &= 0xffu;
    }
    for (std::size_t i{width}; i < limbs.size(); ++i) {
        if (limbs[i] != 0) {
            return std::unexpected{Error::ExecutionFeeOverflow};
        }
    }
    core::UInt256::Bytes bytes{};
    for (std::size_t i{}; i < width; ++i) {
        bytes[width - 1 - i] = static_cast<std::uint8_t>(limbs[i]);
    }
    return core::UInt256{bytes};
}

}

auto compose(const Inputs& inputs) noexcept -> std::expected<Breakdown, Error>
{
    const auto execution = multiply(inputs.gas, inputs.pricePerGas);
    if (!execution) {
        return std::unexpected{execution.error()};
    }
    const auto subtotal = execution->checkedAdd(inputs.l1DataFee);
    if (!subtotal) {
        return std::unexpected{Error::TotalFeeOverflow};
    }
    const auto total = subtotal->checkedAdd(inputs.operatorFee);
    if (!total) {
        return std::unexpected{Error::TotalFeeOverflow};
    }
    return Breakdown{*execution, inputs.l1DataFee, inputs.operatorFee, *total};
}

}
