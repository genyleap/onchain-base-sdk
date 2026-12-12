#include <array>
#include <cstdint>
#include <expected>
#include <limits>
#include <print>

import onchain.core;
import onchain.base.fees;

int main()
{
    namespace fees = onchain::base::fees;
    using fees::OperatorFormula;
    constexpr std::array inputs{
        fees::OperatorInputs{0, 0, 0},
        fees::OperatorInputs{0, 123, 42},
        fees::OperatorInputs{999, 0, 42},
        fees::OperatorInputs{21001, 1234567, 99},
        fees::OperatorInputs{999999, 1, 0},
        fees::OperatorInputs{1000000, 1, 0},
        fees::OperatorInputs{1000001, 1, 0},
        fees::OperatorInputs{21000, 2, 3},
        fees::OperatorInputs{std::numeric_limits<std::uint64_t>::max(),
                            std::numeric_limits<std::uint32_t>::max(),
                            std::numeric_limits<std::uint64_t>::max()}};
    for (const auto& input : inputs) {
        const auto isthmus = fees::operatorFee(OperatorFormula::Isthmus, input);
        const auto jovian = fees::operatorFee(OperatorFormula::Jovian, input);
        if (!isthmus || !jovian) {
            return 1;
        }
        std::println("{} {} {} {} {}", input.gas, input.scalar, input.constant,
                     isthmus->toQuantity(), jovian->toQuantity());
    }
    return 0;
}
