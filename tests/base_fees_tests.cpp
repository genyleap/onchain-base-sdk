#include <array>
#include <cstdint>
#include <expected>
#include <limits>
#include <string_view>

import onchain.core;
import onchain.base.fees;

namespace {

using onchain::core::UInt256;
namespace fees = onchain::base::fees;

auto quantity(std::string_view text) -> UInt256
{
    return UInt256::fromQuantity(text).value();
}

auto composition() -> int
{
    const auto result = fees::compose({
        quantity("0x5208"), quantity("0x3b9aca00"), quantity("0x1234"), quantity("0x56")});
    if (!result || result->l2ExecutionFee != quantity("0x1319718a5000") ||
        result->l1DataFee != quantity("0x1234") || result->operatorFee != quantity("0x56") ||
        result->totalFee != quantity("0x1319718a628a")) {
        return 1;
    }
    const auto zero = fees::compose({{}, {}, {}, {}});
    if (!zero || zero->totalFee != UInt256{}) {
        return 2;
    }
    return 0;
}

auto boundaries() -> int
{
    UInt256::Bytes full{};
    full.fill(0xff);
    const UInt256 maximum{full};
    const auto one = quantity("0x1");
    const auto two = quantity("0x2");
    const auto exact = fees::compose({maximum, one, {}, {}});
    const auto reverse = fees::compose({one, maximum, {}, {}});
    const auto zero = fees::compose({maximum, {}, maximum, {}});
    if (!exact || exact->totalFee != maximum || !reverse || reverse->totalFee != maximum ||
        !zero || zero->totalFee != maximum || zero->l2ExecutionFee != UInt256{}) {
        return 3;
    }
    const auto overflow = fees::compose({maximum, two, {}, {}});
    const auto both = fees::compose({maximum, maximum, {}, {}});
    if (overflow || overflow.error() != fees::Error::ExecutionFeeOverflow ||
        both || both.error() != fees::Error::ExecutionFeeOverflow) {
        return 4;
    }
    const auto l1Overflow = fees::compose({maximum, one, one, {}});
    const auto operatorOverflow = fees::compose({maximum, one, {}, one});
    const auto sumOverflow = fees::compose({{}, {}, maximum, one});
    if (l1Overflow || l1Overflow.error() != fees::Error::TotalFeeOverflow ||
        operatorOverflow || operatorOverflow.error() != fees::Error::TotalFeeOverflow ||
        sumOverflow || sumOverflow.error() != fees::Error::TotalFeeOverflow) {
        return 5;
    }
    const auto wide = fees::compose({
        quantity("0xffffffffffffffffffffffffffffffff"),
        quantity("0xffffffffffffffffffffffffffffffff"), {}, {}});
    if (!wide || wide->totalFee != quantity(
            "0xfffffffffffffffffffffffffffffffe00000000000000000000000000000001")) {
        return 6;
    }
    return 0;
}

auto operatorFormulas() -> int
{
    using fees::OperatorFormula;
    const fees::OperatorInputs sample{21001, 1234567, 99};
    const auto isthmus = fees::operatorFee(OperatorFormula::Isthmus, sample);
    const auto jovian = fees::operatorFee(OperatorFormula::Jovian, sample);
    if (isthmus != quantity("0x65aa") || jovian != quantity("0x25ba9ce6aff")) {
        return 7;
    }
    for (const auto formula : {OperatorFormula::Isthmus, OperatorFormula::Jovian}) {
        if (fees::operatorFee(formula, {0, 0, 0}) != UInt256{} ||
            fees::operatorFee(formula, {0, 123, 42}) != quantity("0x2a") ||
            fees::operatorFee(formula, {999, 0, 42}) != quantity("0x2a")) {
            return 8;
        }
    }
    const auto below = fees::operatorFee(OperatorFormula::Isthmus, {999999, 1, 0});
    const auto exact = fees::operatorFee(OperatorFormula::Isthmus, {1000000, 1, 0});
    const auto above = fees::operatorFee(OperatorFormula::Isthmus, {1000001, 1, 0});
    if (below != UInt256{} || exact != quantity("0x1") || above != quantity("0x1")) {
        return 9;
    }
    const fees::OperatorInputs max{
        std::numeric_limits<std::uint64_t>::max(), std::numeric_limits<std::uint32_t>::max(),
        std::numeric_limits<std::uint64_t>::max()};
    if (fees::operatorFee(OperatorFormula::Isthmus, max) != quantity("0x10c7f7a0a5269595ee12") ||
        fees::operatorFee(OperatorFormula::Jovian, max) != quantity("0x63ffffff9cffffff9c00000063")) {
        return 10;
    }
    const auto invalid = fees::operatorFee(static_cast<OperatorFormula>(99), sample);
    return !invalid && invalid.error() == fees::OperatorError::UnsupportedFormula ? 0 : 11;
}

}

int main(int argc, char** argv)
{
    if (argc != 2) {
        return 100;
    }
    const std::string_view test{argv[1]};
    if (test == "composition") {
        return composition();
    }
    if (test == "operator") {
        return operatorFormulas();
    }
    if (test == "boundaries") {
        return boundaries();
    }
    return 101;
}
