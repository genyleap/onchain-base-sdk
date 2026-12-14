#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>
#include <vector>

import onchain.core;
import onchain.evm.contract;
import onchain.evm.contract.defi;

namespace {

namespace core = onchain::core;
namespace defi = onchain::evm::contract::defi;
namespace exchange = defi::uniswap_v2;
namespace lending = defi::aave_v3;
using onchain::evm::contract::Target;

auto number(std::string_view text) -> core::UInt256
{
    return core::UInt256::fromDecimal(text).value();
}

auto address(std::uint8_t marker) -> core::Address
{
    core::Address::Bytes bytes{};
    bytes.fill(marker);
    return core::Address{bytes};
}

auto target() -> Target
{
    return {number("8453"), address(9)};
}

auto word(std::span<std::uint8_t> bytes, std::size_t offset, std::uint64_t value) -> void
{
    for (std::size_t i = 0; i < 8; ++i) {
        bytes[offset + 31 - i] = static_cast<std::uint8_t>(value & 0xffu);
        value >>= 8u;
    }
}

auto addressWord(std::span<std::uint8_t> bytes, std::size_t offset, std::uint8_t marker) -> void
{
    std::ranges::fill(bytes.subspan(offset + 12, 20), marker);
}

auto selector(std::span<std::uint8_t> bytes, const std::array<std::uint8_t, 4>& value) -> void
{
    std::ranges::copy(value, bytes.begin());
}

auto exchanges() -> int
{
    const std::array path{address(1), address(2), address(3)};
    const auto quote = exchange::getAmountsOut(target(), number("100"), path);
    std::vector<std::uint8_t> expected(196);
    selector(expected, {0xd0, 0x6c, 0xa6, 0x1f});
    word(expected, 4, 100);
    word(expected, 36, 64);
    word(expected, 68, 3);
    addressWord(expected, 100, 1);
    addressWord(expected, 132, 2);
    addressWord(expected, 164, 3);
    if (!quote || quote->calldata != expected || quote->target.address != target().address) {
        return 1;
    }
    const auto swap = exchange::swapExactTokensForTokens(target(), number("100"),
        number("90"), path, address(4), {1000, 1200});
    expected.assign(292, 0);
    selector(expected, {0x38, 0xed, 0x17, 0x39});
    word(expected, 4, 100);
    word(expected, 36, 90);
    word(expected, 68, 160);
    addressWord(expected, 100, 4);
    word(expected, 132, 1200);
    word(expected, 164, 3);
    addressWord(expected, 196, 1);
    addressWord(expected, 228, 2);
    addressWord(expected, 260, 3);
    if (!swap || swap->calldata != expected) {
        return 2;
    }
    expected.assign(160, 0);
    word(expected, 0, 32);
    word(expected, 32, 3);
    word(expected, 64, 100);
    word(expected, 96, 120);
    word(expected, 128, 95);
    const auto output = exchange::decodeAmountsOut(expected, number("100"), 3);
    if (!output || *output != std::vector{number("100"), number("120"), number("95")} ||
        exchange::decodeAmountsOut(expected, number("101"), 3) ||
        exchange::decodeAmountsOut(expected, number("100"), 2)) {
        return 3;
    }
    word(expected, 32, 4);
    if (exchange::decodeAmountsOut(expected, number("100"), 3)) {
        return 4;
    }
    return 0;
}

auto liquidity() -> int
{
    const auto added = exchange::addLiquidity(target(), address(1), address(2),
        {number("100"), number("90")}, {number("200"), number("180")}, address(3), {1000, 1200});
    std::vector<std::uint8_t> expected(260);
    selector(expected, {0xe8, 0xe3, 0x37, 0x00});
    addressWord(expected, 4, 1);
    addressWord(expected, 36, 2);
    word(expected, 68, 100);
    word(expected, 100, 200);
    word(expected, 132, 90);
    word(expected, 164, 180);
    addressWord(expected, 196, 3);
    word(expected, 228, 1200);
    if (!added || added->calldata != expected) {
        return 5;
    }
    const auto removed = exchange::removeLiquidity(target(), address(1), address(2),
        number("17"), number("9"), number("18"), address(3), {1000, 1200});
    expected.assign(228, 0);
    selector(expected, {0xba, 0xa2, 0xab, 0xde});
    addressWord(expected, 4, 1);
    addressWord(expected, 36, 2);
    word(expected, 68, 17);
    word(expected, 100, 9);
    word(expected, 132, 18);
    addressWord(expected, 164, 3);
    word(expected, 196, 1200);
    if (!removed || removed->calldata != expected) {
        return 6;
    }
    return 0;
}

auto lendingCalls() -> int
{
    const auto amount = number("100");
    const auto supplied = lending::supply(target(), address(1), amount, address(2), 65535);
    std::vector<std::uint8_t> expected(132);
    selector(expected, {0x61, 0x7b, 0xa0, 0x37});
    addressWord(expected, 4, 1);
    word(expected, 36, 100);
    addressWord(expected, 68, 2);
    word(expected, 100, 65535);
    if (!supplied || supplied->calldata != expected) {
        return 7;
    }
    const auto withdrawn = lending::withdraw(target(), address(1), amount, address(2));
    expected.resize(100);
    selector(expected, {0x69, 0x32, 0x8d, 0xec});
    if (!withdrawn || withdrawn->calldata != expected) {
        return 8;
    }
    const auto borrowed = lending::borrowVariable(target(), address(1), amount, address(2), 65535);
    expected.assign(164, 0);
    selector(expected, {0xa4, 0x15, 0xbc, 0xad});
    addressWord(expected, 4, 1);
    word(expected, 36, 100);
    word(expected, 68, 2);
    word(expected, 100, 65535);
    addressWord(expected, 132, 2);
    if (!borrowed || borrowed->calldata != expected) {
        return 9;
    }
    const auto repaid = lending::repayVariable(target(), address(1), amount, address(2));
    expected.assign(132, 0);
    selector(expected, {0x57, 0x3a, 0xde, 0x81});
    addressWord(expected, 4, 1);
    word(expected, 36, 100);
    word(expected, 68, 2);
    addressWord(expected, 100, 2);
    if (!repaid || repaid->calldata != expected) {
        return 10;
    }
    const auto read = lending::getUserAccountData(target(), address(2));
    expected.assign(36, 0);
    selector(expected, {0xbf, 0x92, 0x85, 0x7c});
    addressWord(expected, 4, 2);
    if (!read || read->calldata != expected) {
        return 11;
    }
    expected.assign(192, 0);
    word(expected, 0, 1000);
    word(expected, 32, 100);
    word(expected, 64, 650);
    word(expected, 96, 8000);
    word(expected, 128, 7500);
    word(expected, 160, 8000000000000000000ULL);
    const auto data = lending::decodeAccountData(expected);
    if (!data || data->totalCollateralBase != number("1000") ||
        data->totalDebtBase != number("100") || data->availableBorrowsBase != number("650") ||
        data->liquidationThresholdBps != number("8000") || data->loanToValueBps != number("7500") ||
        data->healthFactorWad != number("8000000000000000000")) {
        return 12;
    }
    std::ranges::fill(std::span{expected}.last(32), 0xff);
    if (!lending::decodeAccountData(expected)) {
        return 13;
    }
    word(expected, 128, 8001);
    if (lending::decodeAccountData(expected)) {
        return 14;
    }
    return 0;
}

auto rejection() -> int
{
    const auto amount = number("100");
    const std::array path{address(1), address(2)};
    const std::array cyclic{address(1), address(2), address(1)};
    const std::array longPath{address(1), address(2), address(3), address(4), address(5), address(6)};
    core::UInt256::Bytes all{};
    all.fill(0xff);
    const core::UInt256 max{all};
    if (exchange::getAmountsOut(target(), amount, cyclic) ||
        exchange::getAmountsOut(target(), amount, longPath) ||
        exchange::getAmountsOut(target(), amount, std::span{path}.first(1)) ||
        exchange::getAmountsOut(target(), {}, path) ||
        exchange::swapExactTokensForTokens(target(), amount, {}, path, address(3), {1000, 1200}) ||
        exchange::swapExactTokensForTokens(target(), amount, amount, path, address(3), {1200, 1200}) ||
        exchange::addLiquidity(target(), address(1), address(2), {amount, number("101")},
            {amount, amount}, address(3), {1000, 1200}) ||
        exchange::removeLiquidity(target(), address(1), address(1), amount, amount, amount,
            address(3), {1000, 1200}) ||
        lending::supply(target(), address(1), max, address(2)) ||
        lending::withdraw(target(), address(1), max, address(2)) ||
        lending::repayVariable(target(), address(1), max, address(2)) ||
        lending::borrowVariable(target(), address(0), amount, address(2)) ||
        lending::getUserAccountData({{}, address(9)}, address(2))) {
        return 15;
    }
    return 0;
}

auto v3() -> int
{
    namespace v3 = defi::uniswap_v3;
    const std::array tokens{address(1), address(2), address(3)};
    constexpr std::array<std::uint32_t, 2> fees{500, 3000};
    const auto forward = v3::packPath(tokens, fees, v3::Direction::ExactInput);
    const auto reverse = v3::packPath(tokens, fees, v3::Direction::ExactOutput);
    std::vector<std::uint8_t> packed(20, 1);
    packed.insert(packed.end(), {0, 1, 0xf4});
    packed.insert(packed.end(), 20, 2);
    packed.insert(packed.end(), {0, 0x0b, 0xb8});
    packed.insert(packed.end(), 20, 3);
    std::vector<std::uint8_t> reversed(20, 3);
    reversed.insert(reversed.end(), {0, 0x0b, 0xb8});
    reversed.insert(reversed.end(), 20, 2);
    reversed.insert(reversed.end(), {0, 1, 0xf4});
    reversed.insert(reversed.end(), 20, 1);
    if (!forward || *forward != packed || !reverse || *reverse != reversed) {
        return 18;
    }
    const auto swap = v3::swap(target(), tokens, fees, v3::Direction::ExactInput,
        number("100"), number("90"), address(4), {1000, 1200});
    std::vector<std::uint8_t> expected(324);
    selector(expected, {0xc0, 0x4b, 0x8d, 0x59});
    word(expected, 4, 32);
    word(expected, 36, 160);
    addressWord(expected, 68, 4);
    word(expected, 100, 1200);
    word(expected, 132, 100);
    word(expected, 164, 90);
    word(expected, 196, packed.size());
    std::ranges::copy(packed, expected.begin() + 228);
    expected.resize(324);
    if (!swap || swap->calldata != expected) {
        return 19;
    }
    const auto output = v3::swap(target(), tokens, fees, v3::Direction::ExactOutput,
        number("100"), number("90"), address(4), {1000, 1200});
    selector(expected, {0xf2, 0x8c, 0x04, 0x98});
    std::ranges::copy(reversed, expected.begin() + 228);
    if (!output || output->calldata != expected) {
        return 20;
    }
    const auto quoted = v3::quote(target(), tokens, fees, v3::Direction::ExactInput, number("100"));
    expected.assign(196, 0);
    selector(expected, {0xcd, 0xca, 0x17, 0x53});
    word(expected, 4, 64);
    word(expected, 36, 100);
    word(expected, 68, packed.size());
    std::ranges::copy(packed, expected.begin() + 100);
    if (!quoted || quoted->calldata != expected) {
        return 21;
    }
    expected.assign(320, 0);
    word(expected, 0, 95);
    word(expected, 32, 128);
    word(expected, 64, 224);
    word(expected, 96, 100000);
    word(expected, 128, 2);
    word(expected, 160, 11);
    word(expected, 192, 12);
    word(expected, 224, 2);
    word(expected, 256, 3);
    word(expected, 288, 4);
    const auto decoded = v3::decodeQuote(expected, 2);
    if (!decoded || decoded->amount != number("95") ||
        decoded->sqrtPricesX96 != std::vector{number("11"), number("12")} ||
        decoded->initializedTicksCrossed != std::vector<std::uint32_t>{3, 4} ||
        decoded->gasEstimate != number("100000")) {
        return 22;
    }
    expected[256] = 1;
    if (v3::decodeQuote(expected, 2) || v3::decodeQuote(expected, 1)) {
        return 23;
    }
    const v3::PositionRange range{address(1), address(2), 3000, -120, 120, 60};
    const defi::LiquidityLimit a{number("100"), number("90")};
    const defi::LiquidityLimit b{number("200"), number("180")};
    const auto mint = v3::mint(target(), range, a, b, address(4), {1000, 1200});
    expected.assign(356, 0);
    selector(expected, {0x88, 0x31, 0x64, 0x56});
    addressWord(expected, 4, 1);
    addressWord(expected, 36, 2);
    word(expected, 68, 3000);
    std::ranges::fill(std::span{expected}.subspan(100, 32), 0xff);
    expected[131] = 0x88;
    word(expected, 132, 120);
    word(expected, 164, 100);
    word(expected, 196, 200);
    word(expected, 228, 90);
    word(expected, 260, 180);
    addressWord(expected, 292, 4);
    word(expected, 324, 1200);
    if (!mint || mint->calldata != expected) {
        return 24;
    }
    const auto increase = v3::increaseLiquidity(target(), number("7"), a, b, {1000, 1200});
    expected.assign(196, 0);
    selector(expected, {0x21, 0x9f, 0x5d, 0x17});
    word(expected, 4, 7);
    word(expected, 36, 100);
    word(expected, 68, 200);
    word(expected, 100, 90);
    word(expected, 132, 180);
    word(expected, 164, 1200);
    if (!increase || increase->calldata != expected) {
        return 25;
    }
    const auto decrease = v3::decreaseLiquidity(target(), number("7"), number("8"),
        number("9"), number("10"), {1000, 1200});
    expected.assign(164, 0);
    selector(expected, {0x0c, 0x49, 0xcc, 0xbe});
    word(expected, 4, 7);
    word(expected, 36, 8);
    word(expected, 68, 9);
    word(expected, 100, 10);
    word(expected, 132, 1200);
    if (!decrease || decrease->calldata != expected) {
        return 26;
    }
    const auto collect = v3::collect(target(), number("7"), address(4), number("9"), {});
    expected.assign(132, 0);
    selector(expected, {0xfc, 0x6f, 0x78, 0x65});
    word(expected, 4, 7);
    addressWord(expected, 36, 4);
    word(expected, 68, 9);
    if (!collect || collect->calldata != expected) {
        return 27;
    }
    auto invalid = range;
    invalid.tickLower = -121;
    const auto over128 = number("340282366920938463463374607431768211456");
    if (v3::mint(target(), invalid, a, b, address(4), {1000, 1200}) ||
        v3::decreaseLiquidity(target(), number("7"), over128, number("9"), number("10"), {1000, 1200}) ||
        v3::collect(target(), number("7"), address(4), over128, {}) ||
        v3::packPath(tokens, std::array<std::uint32_t,2>{500,1000000}, v3::Direction::ExactInput) ||
        v3::swapSingle(target(), address(1), address(2), 500, v3::Direction::ExactInput,
            number("100"), number("90"), {}, address(4), {1000, 1200})) {
        return 28;
    }
    const auto single = v3::swapSingle(target(), address(1), address(2), 500,
        v3::Direction::ExactInput, number("100"), number("90"), number("4295128740"),
        address(4), {1000, 1200});
    expected.assign(260, 0);
    selector(expected, {0x41, 0x4b, 0xf3, 0x89});
    addressWord(expected, 4, 1);
    addressWord(expected, 36, 2);
    word(expected, 68, 500);
    addressWord(expected, 100, 4);
    word(expected, 132, 1200);
    word(expected, 164, 100);
    word(expected, 196, 90);
    word(expected, 228, 4295128740ULL);
    if (!single || single->calldata != expected) {
        return 29;
    }
    const auto singleOutput = v3::swapSingle(target(), address(1), address(2), 500,
        v3::Direction::ExactOutput, number("90"), number("100"), {}, address(4), {1000, 1200});
    selector(expected, {0xdb, 0x3e, 0x21, 0x98});
    word(expected, 164, 90);
    word(expected, 196, 100);
    word(expected, 228, 0);
    if (!singleOutput || singleOutput->calldata != expected ||
        v3::swapSingle(target(), address(1), address(2), 500, v3::Direction::ExactOutput,
            number("90"), number("100"), number("4295128740"), address(4), {1000, 1200})) {
        return 30;
    }
    return 0;
}

}

auto main(int argc, char** argv) -> int
{
    if (argc != 2) {
        return 16;
    }
    const std::string_view mode{argv[1]};
    if (mode == "exchange") {
        return exchanges();
    }
    if (mode == "liquidity") {
        return liquidity();
    }
    if (mode == "lending") {
        return lendingCalls();
    }
    if (mode == "rejection") {
        return rejection();
    }
    if (mode == "v3") {
        return v3();
    }
    return 17;
}
