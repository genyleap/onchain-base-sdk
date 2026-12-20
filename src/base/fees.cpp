module;

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <limits>

module onchain.base.fees;

import onchain.core;

namespace onchain::base::fees {

namespace {

auto multiply(
    const core::UInt256& lhs, const core::UInt256& rhs) noexcept -> std::expected<core::UInt256, Error>
{
    const auto left = lhs.bytes();
    const auto right = rhs.bytes();
    // Little-endian base-256 limbs for the full 512-bit product.
    // Each accumulator has at most 32 products of 255*255 plus carry.
    constexpr auto width = core::UInt256::Bytes{}.size();
    constexpr auto maxByte = std::numeric_limits<std::uint8_t>::max();
    constexpr auto maxLimb = std::numeric_limits<std::uint32_t>::max();
    static_assert(width * maxByte * maxByte + (width * maxByte) <= maxLimb);
    static_assert(std::numeric_limits<std::uint8_t>::digits == 8);
    std::array<std::uint32_t, width * 2> limbs{};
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

auto fromUint64(std::uint64_t value) noexcept -> core::UInt256
{
    core::UInt256::Bytes bytes{};
    for (auto it = bytes.rbegin(); it != bytes.rend(); ++it) {
        *it = static_cast<std::uint8_t>(value & 0xffu);
        value >>= 8u;
    }
    return core::UInt256{bytes};
}

auto divideMillion(const core::UInt256& value) noexcept -> core::UInt256
{
    auto bytes = value.bytes();
    std::uint32_t remainder{};
    for (auto& byte : bytes) {
        const auto current = (remainder << 8u) | byte;
        byte = static_cast<std::uint8_t>(current / 1000000u);
        remainder = current % 1000000u;
    }
    return core::UInt256{bytes};
}

}

auto operatorFee(OperatorFormula formula,
    const OperatorInputs& inputs) noexcept -> std::expected<core::UInt256, OperatorError>
{
    if (formula != OperatorFormula::Isthmus && formula != OperatorFormula::Jovian) {
        return std::unexpected{OperatorError::UnsupportedFormula};
    }
    auto product = multiply(fromUint64(inputs.gas), fromUint64(inputs.scalar));
    if (!product) {
        return std::unexpected{OperatorError::ArithmeticOverflow};
    }
    if (formula == OperatorFormula::Isthmus) {
        *product = divideMillion(*product);
    } else {
        product = multiply(*product, fromUint64(100));
        if (!product) {
            return std::unexpected{OperatorError::ArithmeticOverflow};
        }
    }
    const auto total = product->checkedAdd(fromUint64(inputs.constant));
    if (!total) {
        return std::unexpected{OperatorError::ArithmeticOverflow};
    }
    return *total;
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
