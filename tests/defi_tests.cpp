#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <string_view>
#include <vector>

import onchain.core;
import onchain.crypto;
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

void word(std::span<std::uint8_t> bytes, std::size_t offset, std::uint64_t value)
{
    for (std::size_t i = 0; i < 8; ++i) {
        bytes[offset + 31 - i] = static_cast<std::uint8_t>(value & 0xffu);
        value >>= 8u;
    }
}

void addressWord(std::span<std::uint8_t> bytes, std::size_t offset, std::uint8_t marker)
{
    std::ranges::fill(bytes.subspan(offset + 12, 20), marker);
}

void selector(std::span<std::uint8_t> bytes, const std::array<std::uint8_t, 4>& value)
{
    std::ranges::copy(value, bytes.begin());
}

int exchanges()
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
    const auto swap = exchange::swapExactTokensForTokens(
        target(), number("100"), number("90"), path, address(4), {1000, 1200});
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

int liquidity()
{
    const auto added = exchange::addLiquidity(target(), address(1), address(2), {number("100"), number("90")},
        {number("200"), number("180")}, address(3), {1000, 1200});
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
    const auto removed = exchange::removeLiquidity(
        target(), address(1), address(2), number("17"), number("9"), number("18"), address(3), {1000, 1200});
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

int lendingCalls()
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
    if (!data || data->totalCollateralBase != number("1000") || data->totalDebtBase != number("100") ||
        data->availableBorrowsBase != number("650") || data->liquidationThresholdBps != number("8000") ||
        data->loanToValueBps != number("7500") || data->healthFactorWad != number("8000000000000000000")) {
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

int rejection()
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
        exchange::addLiquidity(target(), address(1), address(2), {amount, number("101")}, {amount, amount},
            address(3), {1000, 1200}) ||
        exchange::removeLiquidity(
            target(), address(1), address(1), amount, amount, amount, address(3), {1000, 1200}) ||
        lending::supply(target(), address(1), max, address(2)) ||
        lending::withdraw(target(), address(1), max, address(2)) ||
        lending::repayVariable(target(), address(1), max, address(2)) ||
        lending::borrowVariable(target(), address(0), amount, address(2)) ||
        lending::getUserAccountData({{}, address(9)}, address(2))) {
        return 15;
    }
    return 0;
}

int v3()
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
    const auto swap = v3::swap(target(), tokens, fees, v3::Direction::ExactInput, number("100"), number("90"),
        address(4), {1000, 1200});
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
    const auto output = v3::swap(target(), tokens, fees, v3::Direction::ExactOutput, number("100"),
        number("90"), address(4), {1000, 1200});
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
    const auto decrease =
        v3::decreaseLiquidity(target(), number("7"), number("8"), number("9"), number("10"), {1000, 1200});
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
        v3::packPath(tokens, std::array<std::uint32_t, 2>{500, 1000000}, v3::Direction::ExactInput) ||
        v3::swapSingle(target(), address(1), address(2), 500, v3::Direction::ExactInput, number("100"),
            number("90"), {}, address(4), {1000, 1200})) {
        return 28;
    }
    const auto single = v3::swapSingle(target(), address(1), address(2), 500, v3::Direction::ExactInput,
        number("100"), number("90"), number("4295128740"), address(4), {1000, 1200});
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
        v3::swapSingle(target(), address(1), address(2), 500, v3::Direction::ExactOutput, number("90"),
            number("100"), number("4295128740"), address(4), {1000, 1200})) {
        return 30;
    }
    return 0;
}

void append(std::vector<std::uint8_t>& output, std::span<const std::uint8_t> bytes)
{
    output.insert(output.end(), bytes.begin(), bytes.end());
}

auto dynamicBytes(std::span<const std::uint8_t> bytes) -> std::vector<std::uint8_t>
{
    std::vector<std::uint8_t> value(32 + ((bytes.size() + 31) / 32) * 32);
    word(value, 0, bytes.size());
    std::ranges::copy(bytes, value.begin() + 32);
    return value;
}

auto bytesArray(std::span<const std::vector<std::uint8_t>> values) -> std::vector<std::uint8_t>
{
    std::vector<std::uint8_t> output(32 + 32 * values.size());
    word(output, 0, values.size());
    for (std::size_t i = 0; i < values.size(); ++i) {
        word(output, 32 + 32 * i, output.size() - 32);
        append(output, dynamicBytes(values[i]));
    }
    return output;
}

auto actionsFixture(std::span<const std::uint8_t> actions,
    std::span<const std::vector<std::uint8_t>> parameters) -> std::vector<std::uint8_t>
{
    const auto commands = dynamicBytes(actions);
    std::vector<std::uint8_t> output(64);
    word(output, 0, 64);
    word(output, 32, 64 + commands.size());
    append(output, commands);
    append(output, bytesArray(parameters));
    return output;
}

class PoolHashFixture final : public onchain::crypto::KeccakProvider {
public:
    mutable std::vector<std::uint8_t> input;

    auto digest(
        std::span<const std::byte> data) const -> std::expected<core::Hash256, onchain::crypto::Error> override
    {
        input.clear();
        for (const auto byte : data) {
            input.push_back(std::to_integer<std::uint8_t>(byte));
        }
        return core::Hash256::fromHex("0xb5ea8ddef4e3db41e212cb7f2b274c27071725aa3d3e6a2b48f02503bca5c023")
            .value();
    }
};

int v4()
{
    namespace v4 = defi::uniswap_v4;
    const v4::PoolKey pool{address(1), address(2), 3000, 60, address(0)};
    std::vector<std::uint8_t> key(160);
    addressWord(key, 0, 1);
    addressWord(key, 32, 2);
    word(key, 64, 3000);
    word(key, 96, 60);
    const PoolHashFixture hash;
    const auto id = v4::poolId(pool, hash);
    if (!id || hash.input != key ||
        *id != core::Hash256::fromHex("0xb5ea8ddef4e3db41e212cb7f2b274c27071725aa3d3e6a2b48f02503bca5c023")
                   .value()) {
        return 31;
    }
    std::vector<std::uint8_t> swap(384);
    word(swap, 0, 32);
    std::ranges::copy(key, swap.begin() + 32);
    word(swap, 192, 1);
    word(swap, 224, 100);
    word(swap, 256, 90);
    word(swap, 288, 7);
    word(swap, 320, 320);
    std::vector<std::uint8_t> debt(64), credit(64);
    addressWord(debt, 0, 1);
    word(debt, 32, 100);
    addressWord(credit, 0, 2);
    word(credit, 32, 90);
    const std::array<std::uint8_t, 1> command{0x10};
    const auto execute = [&](std::span<const std::uint8_t> payload) {
        std::vector<std::uint8_t> expected(100);
        selector(expected, {0x35, 0x93, 0x56, 0x4c});
        word(expected, 4, 96);
        word(expected, 36, 160);
        word(expected, 68, 1200);
        append(expected, dynamicBytes(command));
        const std::array inputs{std::vector<std::uint8_t>{payload.begin(), payload.end()}};
        append(expected, bytesArray(inputs));
        return expected;
    };
    const std::array<std::uint8_t, 3> exactIn{0x06, 0x0c, 0x0f};
    const auto input =
        v4::swapExactInput(target(), pool, true, number("100"), number("90"), number("7"), {1000, 1200});
    const std::array inputParams{swap, debt, credit};
    if (!input || input->calldata != execute(actionsFixture(exactIn, inputParams))) {
        return 32;
    }
    word(swap, 192, 0);
    word(swap, 224, 90);
    word(swap, 256, 100);
    addressWord(debt, 0, 2);
    addressWord(credit, 0, 1);
    const std::array<std::uint8_t, 3> exactOut{0x08, 0x0c, 0x0f};
    const auto output =
        v4::swapExactOutput(target(), pool, false, number("90"), number("100"), number("7"), {1000, 1200});
    const std::array outputParams{swap, debt, credit};
    if (!output || output->calldata != execute(actionsFixture(exactOut, outputParams))) {
        return 33;
    }
    const auto position = [&](std::span<const std::uint8_t> payload) {
        std::vector<std::uint8_t> expected(68);
        selector(expected, {0xdd, 0x46, 0x50, 0x8f});
        word(expected, 4, 64);
        word(expected, 36, 1200);
        append(expected, dynamicBytes(payload));
        return expected;
    };
    std::vector<std::uint8_t> mint(416);
    std::ranges::copy(key, mint.begin());
    std::ranges::fill(std::span{mint}.subspan(160, 32), 0xff);
    mint[191] = 0x88;
    word(mint, 192, 120);
    word(mint, 224, 10);
    word(mint, 256, 100);
    word(mint, 288, 200);
    addressWord(mint, 320, 4);
    word(mint, 352, 384);
    std::vector<std::uint8_t> pair(64);
    addressWord(pair, 0, 1);
    addressWord(pair, 32, 2);
    const std::array<std::uint8_t, 2> mintActions{0x02, 0x0d};
    const std::array mintParams{mint, pair};
    const auto created = v4::mint(
        target(), pool, -120, 120, number("10"), number("100"), number("200"), address(4), {1000, 1200});
    if (!created || created->calldata != position(actionsFixture(mintActions, mintParams))) {
        return 34;
    }
    std::vector<std::uint8_t> modify(192);
    word(modify, 0, 7);
    word(modify, 32, 10);
    word(modify, 64, 100);
    word(modify, 96, 200);
    word(modify, 128, 160);
    std::vector<std::uint8_t> close0(32), close1(32);
    addressWord(close0, 0, 1);
    addressWord(close1, 0, 2);
    const std::array<std::uint8_t, 3> increaseActions{0x00, 0x12, 0x12};
    const std::array increaseParams{modify, close0, close1};
    const auto increased = v4::increaseLiquidity(
        target(), pool, number("7"), number("10"), number("100"), number("200"), {1000, 1200});
    if (!increased || increased->calldata != position(actionsFixture(increaseActions, increaseParams))) {
        return 35;
    }
    pair.resize(96);
    addressWord(pair, 64, 4);
    const std::array<std::uint8_t, 2> decreaseActions{0x01, 0x11};
    const std::array decreaseParams{modify, pair};
    const auto decreased = v4::decreaseLiquidity(
        target(), pool, number("7"), number("10"), number("100"), number("200"), address(4), {1000, 1200});
    if (!decreased || decreased->calldata != position(actionsFixture(decreaseActions, decreaseParams))) {
        return 36;
    }
    word(modify, 32, 0);
    word(modify, 64, 0);
    word(modify, 96, 0);
    const std::array collectParams{modify, pair};
    const auto collected = v4::collectFees(target(), pool, number("7"), address(4), {1000, 1200});
    if (!collected || collected->calldata != position(actionsFixture(decreaseActions, collectParams))) {
        return 37;
    }
    const Target spender{target().chainId, address(8)};
    const auto approval = v4::approve(target(), spender, address(1), number("100"), {1000, 1200});
    std::vector<std::uint8_t> expected(132);
    selector(expected, {0x87, 0x51, 0x7c, 0x45});
    addressWord(expected, 4, 1);
    addressWord(expected, 36, 8);
    word(expected, 68, 100);
    word(expected, 100, 1200);
    if (!approval || approval->calldata != expected) {
        return 38;
    }
    const auto query = v4::allowance(target(), address(4), address(1), spender.address);
    expected.assign(100, 0);
    selector(expected, {0x92, 0x7d, 0xa1, 0x05});
    addressWord(expected, 4, 4);
    addressWord(expected, 36, 1);
    addressWord(expected, 68, 8);
    if (!query || query->calldata != expected) {
        return 39;
    }
    expected.assign(96, 0);
    word(expected, 0, 100);
    word(expected, 32, 1200);
    word(expected, 64, 7);
    const auto allowance = v4::decodeAllowance(expected);
    if (!allowance || allowance->amount != number("100") || allowance->expiration != 1200 ||
        allowance->nonce != 7) {
        return 40;
    }
    expected[32] = 1;
    const auto overDelta = number("170141183460469231731687303715884105728");
    const auto unlimited = number("1461501637330902918203684832716283019655932542975");
    auto bad = pool;
    bad.hooks = address(8);
    if (v4::decodeAllowance(expected) || v4::poolId(bad, hash) ||
        v4::swapExactInput(target(), pool, true, overDelta, number("90"), {}, {1000, 1200}) ||
        v4::swapExactInput(target(), pool, true, {}, number("90"), {}, {1000, 1200}) ||
        v4::swapExactOutput(target(), pool, true, number("90"), number("100"), {}, {1200, 1200}) ||
        v4::mint(target(), pool, -121, 120, number("10"), number("100"), number("200"), address(4),
            {1000, 1200}) ||
        v4::approve(target(), spender, address(1), unlimited, {1000, 1200}) ||
        v4::approve(target(), spender, address(1), number("100"), {1000, 87401}) ||
        v4::approve(target(), {number("1"), spender.address}, address(1), number("100"), {1000, 1200})) {
        return 41;
    }
    return 0;
}

int v4Paths()
{
    namespace v4 = defi::uniswap_v4;
    using defi::uniswap_v3::Direction;
    const std::array pools{v4::PoolKey{address(1), address(2), 3000, 60, address(0)},
        v4::PoolKey{address(2), address(3), 500, 10, address(0)}};
    const std::array prices{number("7"), number("8")};
    const auto routeBytes = [](bool exactOutput) {
        // Dynamic array of dynamic tuples, each with an empty hookData tail.
        std::vector<std::uint8_t> path(480);
        word(path, 0, 2);
        word(path, 32, 64);
        word(path, 64, 256);
        addressWord(path, 96, exactOutput ? 1 : 2);
        word(path, 128, 3000);
        word(path, 160, 60);
        word(path, 224, 160);
        addressWord(path, 288, exactOutput ? 2 : 3);
        word(path, 320, 500);
        word(path, 352, 10);
        word(path, 416, 160);
        return path;
    };
    const auto quoteFixture = [&](bool exactOutput) {
        std::vector<std::uint8_t> expected(132);
        selector(expected, exactOutput ? std::array<std::uint8_t, 4>{0x14, 0x7d, 0x2a, 0xf9}
                                       : std::array<std::uint8_t, 4>{0xca, 0x25, 0x3d, 0xc9});
        word(expected, 4, 32);
        addressWord(expected, 36, exactOutput ? 3 : 1);
        word(expected, 68, 96);
        word(expected, 100, 100);
        append(expected, routeBytes(exactOutput));
        return expected;
    };
    const auto in = v4::quotePath(target(), pools, address(1), Direction::ExactInput, number("100"));
    const auto out = v4::quotePath(target(), pools, address(1), Direction::ExactOutput, number("100"));
    if (!in || !out || in->calldata != quoteFixture(false) || out->calldata != quoteFixture(true)) {
        return 42;
    }
    const auto swapFixture = [&](bool exactOutput) {
        std::vector<std::uint8_t> swap(192);
        word(swap, 0, 32);
        addressWord(swap, 32, exactOutput ? 3 : 1);
        word(swap, 64, 160);
        word(swap, 96, 640);
        word(swap, 128, 100);
        word(swap, 160, 90);
        append(swap, routeBytes(exactOutput));
        std::vector<std::uint8_t> priceWords(96);
        word(priceWords, 0, 2);
        word(priceWords, 32, 7);
        word(priceWords, 64, 8);
        append(swap, priceWords);
        std::vector<std::uint8_t> debt(64), credit(64);
        addressWord(debt, 0, 1);
        word(debt, 32, exactOutput ? 90 : 100);
        addressWord(credit, 0, 3);
        word(credit, 32, exactOutput ? 100 : 90);
        const std::array<std::uint8_t, 3> actions{
            static_cast<std::uint8_t>(exactOutput ? 0x09 : 0x07), 0x0c, 0x0f};
        const std::array params{swap, debt, credit};
        const auto payload = actionsFixture(actions, params);
        std::vector<std::uint8_t> expected(100);
        selector(expected, {0x35, 0x93, 0x56, 0x4c});
        word(expected, 4, 96);
        word(expected, 36, 160);
        word(expected, 68, 1200);
        const std::array<std::uint8_t, 1> command{0x10};
        append(expected, dynamicBytes(command));
        const std::array inputs{payload};
        append(expected, bytesArray(inputs));
        return expected;
    };
    const auto swapIn = v4::swapPath(target(), pools, address(1), Direction::ExactInput, number("100"),
        number("90"), prices, {1000, 1200});
    const auto swapOut = v4::swapPath(target(), pools, address(1), Direction::ExactOutput, number("100"),
        number("90"), prices, {1000, 1200});
    if (!swapIn || !swapOut || swapIn->calldata != swapFixture(false) ||
        swapOut->calldata != swapFixture(true)) {
        return 43;
    }
    const std::array cyclic{pools[0], pools[0]};
    auto invalid = pools;
    invalid[1].hooks = address(4);
    if (v4::quotePath(target(), cyclic, address(1), Direction::ExactInput, number("100")) ||
        v4::quotePath(target(), invalid, address(1), Direction::ExactInput, number("100")) ||
        v4::quotePath(target(), pools, address(4), Direction::ExactInput, number("100")) ||
        v4::swapPath(target(), pools, address(1), Direction::ExactInput, number("100"), number("90"),
            std::span{prices}.first(1), {1000, 1200})) {
        return 44;
    }
    std::vector<std::uint8_t> response(64);
    word(response, 0, 95);
    word(response, 32, 123456);
    const auto quote = v4::decodeQuote(response);
    if (!quote || quote->amount != number("95") || quote->gasEstimate != number("123456")) {
        return 45;
    }
    response[16] = 0x80;
    if (v4::decodeQuote(response)) {
        return 46;
    }
    const auto info = v4::getPoolAndPositionInfo(target(), number("7"));
    const auto liquidity = v4::getPositionLiquidity(target(), number("7"));
    std::vector<std::uint8_t> expected(36);
    word(expected, 4, 7);
    selector(expected, {0x7b, 0xa0, 0x3a, 0xad});
    if (!info || info->calldata != expected) {
        return 47;
    }
    selector(expected, {0x1e, 0xfe, 0xed, 0x33});
    if (!liquidity || liquidity->calldata != expected) {
        return 48;
    }
    expected.assign(192, 0);
    addressWord(expected, 0, 1);
    addressWord(expected, 32, 2);
    word(expected, 64, 3000);
    word(expected, 96, 60);
    const auto hash =
        core::Hash256::fromHex("0xb5ea8ddef4e3db41e212cb7f2b274c27071725aa3d3e6a2b48f02503bca5c023").value();
    const auto bytes = hash.bytes();
    std::ranges::copy(std::span{bytes}.first<25>(), expected.begin() + 160);
    expected[187] = 120;
    expected[188] = 0xff;
    expected[189] = 0xff;
    expected[190] = 0x88;
    expected[191] = 1;
    const PoolHashFixture provider;
    const auto position = v4::decodePositionInfo(expected, provider);
    if (!position || position->poolId != hash || position->tickLower != -120 || position->tickUpper != 120 ||
        !position->hasSubscriber || position->pool.currency0 != address(1) ||
        position->pool.tickSpacing != 60) {
        return 49;
    }
    expected[160] ^= 1;
    if (v4::decodePositionInfo(expected, provider)) {
        return 50;
    }
    expected[160] ^= 1;
    expected[191] = 2;
    if (v4::decodePositionInfo(expected, provider)) {
        return 51;
    }
    expected.assign(32, 0);
    word(expected, 0, 7);
    if (v4::decodePositionLiquidity(expected) != number("7")) {
        return 52;
    }
    expected[15] = 1;
    return v4::decodePositionLiquidity(expected) ? 53 : 0;
}

int router02()
{
    namespace v3 = defi::uniswap_v3;
    using v3::Direction;
    const std::array tokens{address(1), address(2), address(3)};
    constexpr std::array<std::uint32_t, 2> fees{500, 3000};
    const auto wrap = [](const std::vector<std::uint8_t>& inner) {
        std::vector<std::uint8_t> expected(68);
        selector(expected, {0x5a, 0xe4, 0x01, 0xdc});
        word(expected, 4, 1200);
        word(expected, 36, 64);
        const std::array inputs{inner};
        append(expected, bytesArray(inputs));
        return expected;
    };
    std::vector<std::uint8_t> packed(20, 1);
    packed.insert(packed.end(), {0, 1, 0xf4});
    packed.insert(packed.end(), 20, 2);
    packed.insert(packed.end(), {0, 0x0b, 0xb8});
    packed.insert(packed.end(), 20, 3);
    std::vector<std::uint8_t> inner(164);
    selector(inner, {0xb8, 0x58, 0x18, 0x3f});
    word(inner, 4, 32);
    word(inner, 36, 128);
    addressWord(inner, 68, 4);
    word(inner, 100, 100);
    word(inner, 132, 90);
    append(inner, dynamicBytes(packed));
    const auto in = v3::swapRouter02(
        target(), tokens, fees, Direction::ExactInput, number("100"), number("90"), address(4), {1000, 1200});
    if (!in || in->calldata != wrap(inner)) {
        return 54;
    }
    std::vector<std::uint8_t> reversed(20, 3);
    reversed.insert(reversed.end(), {0, 0x0b, 0xb8});
    reversed.insert(reversed.end(), 20, 2);
    reversed.insert(reversed.end(), {0, 1, 0xf4});
    reversed.insert(reversed.end(), 20, 1);
    selector(inner, {0x09, 0xb8, 0x13, 0x46});
    std::ranges::copy(reversed, inner.begin() + 196);
    const auto out = v3::swapRouter02(target(), tokens, fees, Direction::ExactOutput, number("100"),
        number("90"), address(4), {1000, 1200});
    if (!out || out->calldata != wrap(inner)) {
        return 55;
    }
    inner.assign(228, 0);
    selector(inner, {0x04, 0xe4, 0x5a, 0xaf});
    addressWord(inner, 4, 1);
    addressWord(inner, 36, 2);
    word(inner, 68, 500);
    addressWord(inner, 100, 4);
    word(inner, 132, 100);
    word(inner, 164, 90);
    word(inner, 196, 4295128740ULL);
    const auto single = v3::swapSingleRouter02(target(), address(1), address(2), 500, Direction::ExactInput,
        number("100"), number("90"), number("4295128740"), address(4), {1000, 1200});
    if (!single || single->calldata != wrap(inner)) {
        return 56;
    }
    selector(inner, {0x50, 0x23, 0xb4, 0xdf});
    word(inner, 196, 0);
    const auto singleOut = v3::swapSingleRouter02(target(), address(1), address(2), 500,
        Direction::ExactOutput, number("100"), number("90"), {}, address(4), {1000, 1200});
    if (!singleOut || singleOut->calldata != wrap(inner) ||
        v3::swapSingleRouter02(target(), address(1), address(2), 500, Direction::ExactOutput, number("100"),
            number("90"), number("4295128740"), address(4), {1000, 1200}) ||
        v3::swapRouter02(
            target(), tokens, fees, Direction::ExactInput, {}, number("90"), address(4), {1000, 1200}) ||
        v3::swapRouter02(target(), tokens, fees, Direction::ExactInput, number("100"), number("90"),
            core::Address::fromHex("0x0000000000000000000000000000000000000001").value(), {1000, 1200})) {
        return 57;
    }
    std::vector<std::uint8_t> result(160);
    word(result, 0, 32);
    word(result, 32, 1);
    word(result, 64, 32);
    word(result, 96, 32);
    word(result, 128, 95);
    if (v3::decodeRouter02Result(result, Direction::ExactInput, number("90")) != number("95") ||
        v3::decodeRouter02Result(result, Direction::ExactOutput, number("100")) != number("95") ||
        v3::decodeRouter02Result(result, Direction::ExactInput, number("96")) ||
        v3::decodeRouter02Result(result, Direction::ExactOutput, number("94"))) {
        return 58;
    }
    word(result, 96, 31);
    if (v3::decodeRouter02Result(result, Direction::ExactInput, number("90"))) {
        return 59;
    }
    const auto read = v3::positions(target(), number("7"));
    std::vector<std::uint8_t> expected(36);
    selector(expected, {0x99, 0xfb, 0xab, 0x88});
    word(expected, 4, 7);
    if (!read || read->calldata != expected) {
        return 60;
    }
    expected.assign(384, 0);
    word(expected, 0, 9);
    addressWord(expected, 32, 4);
    addressWord(expected, 64, 1);
    addressWord(expected, 96, 2);
    word(expected, 128, 3000);
    std::ranges::fill(std::span{expected}.subspan(160, 32), 0xff);
    expected[191] = 0x88;
    word(expected, 192, 120);
    word(expected, 224, 11);
    word(expected, 256, 12);
    word(expected, 288, 13);
    word(expected, 320, 14);
    word(expected, 352, 15);
    const auto position = v3::decodePosition(expected, 60);
    if (!position || position->nonce != number("9") || position->approvedOperator != address(4) ||
        position->token0 != address(1) || position->token1 != address(2) || position->fee != 3000 ||
        position->tickLower != -120 || position->tickUpper != 120 || position->liquidity != number("11") ||
        position->feeGrowthInside0LastX128 != number("12") ||
        position->feeGrowthInside1LastX128 != number("13") || position->tokensOwed0 != number("14") ||
        position->tokensOwed1 != number("15") || v3::decodePosition(expected, 7) ||
        v3::decodePosition(expected, 0)) {
        return 61;
    }
    expected[0] = 1;
    if (v3::decodePosition(expected, 60)) {
        return 62;
    }
    expected[0] = 0;
    expected[160] = 0;
    return v3::decodePosition(expected, 60) ? 63 : 0;
}

int v4Native()
{
    namespace v4 = defi::uniswap_v4;
    using defi::uniswap_v3::Direction;
    constexpr auto refund = v4::NativeRefund::EntireContractBalanceToCaller;
    constexpr auto invalidRefund = static_cast<v4::NativeRefund>(0);
    const v4::PoolKey pool{address(0), address(2), 3000, 60, address(0)};
    std::vector<std::uint8_t> key(160);
    addressWord(key, 32, 2);
    word(key, 64, 3000);
    word(key, 96, 60);
    const PoolHashFixture provider;
    if (!v4::poolId(pool, provider) || provider.input != key) {
        return 64;
    }
    const auto execute = [](std::span<const std::uint8_t> payload, bool funded) {
        std::vector<std::uint8_t> expected(100);
        selector(expected, {0x35, 0x93, 0x56, 0x4c});
        word(expected, 4, 96);
        word(expected, 36, 160);
        word(expected, 68, 1200);
        const std::vector<std::uint8_t> commands =
            funded ? std::vector<std::uint8_t>{0x10, 0x04} : std::vector<std::uint8_t>{0x10};
        append(expected, dynamicBytes(commands));
        std::vector<std::vector<std::uint8_t>> inputs{{payload.begin(), payload.end()}};
        if (funded) {
            std::vector<std::uint8_t> sweep(96);
            word(sweep, 32, 1);
            inputs.push_back(sweep);
        }
        append(expected, bytesArray(inputs));
        return expected;
    };
    std::vector<std::uint8_t> swap(384);
    word(swap, 0, 32);
    std::ranges::copy(key, swap.begin() + 32);
    word(swap, 192, 1);
    word(swap, 224, 100);
    word(swap, 256, 90);
    word(swap, 288, 7);
    word(swap, 320, 320);
    std::vector<std::uint8_t> debt(64), credit(64);
    word(debt, 32, 100);
    addressWord(credit, 0, 2);
    word(credit, 32, 90);
    const std::array<std::uint8_t, 3> inActions{0x06, 0x0c, 0x0f};
    const std::array inParams{swap, debt, credit};
    const auto funded = v4::swapNativeInput(target(), pool, Direction::ExactInput, number("100"),
        number("90"), number("7"), {1000, 1200}, refund);
    if (!funded || funded->value != number("100") ||
        funded->call.calldata != execute(actionsFixture(inActions, inParams), true) ||
        v4::swapExactInput(target(), pool, true, number("100"), number("90"), {}, {1000, 1200}) ||
        v4::swapNativeInput(target(), pool, Direction::ExactInput, number("100"), number("90"), {},
            {1000, 1200}, invalidRefund)) {
        return 65;
    }
    const std::array<std::uint8_t, 3> outActions{0x08, 0x0c, 0x0f};
    word(swap, 224, 90);
    word(swap, 256, 100);
    const std::array outParams{swap, debt, credit};
    const auto exact = v4::swapNativeInput(target(), pool, Direction::ExactOutput, number("90"),
        number("100"), number("7"), {1000, 1200}, refund);
    if (!exact || exact->value != number("100") ||
        exact->call.calldata != execute(actionsFixture(outActions, outParams), true)) {
        return 66;
    }
    word(swap, 192, 0);
    addressWord(debt, 0, 2);
    addressWord(credit, 0, 0);
    const std::array nativeOutParams{swap, debt, credit};
    const auto nativeOut =
        v4::swapExactOutput(target(), pool, false, number("90"), number("100"), number("7"), {1000, 1200});
    if (!nativeOut || nativeOut->calldata != execute(actionsFixture(outActions, nativeOutParams), false)) {
        return 67;
    }
    const std::array pools{pool, v4::PoolKey{address(2), address(3), 500, 10, address(0)}};
    const auto path = v4::swapNativeInputPath(
        target(), pools, Direction::ExactInput, number("100"), number("90"), {}, {1000, 1200}, refund);
    if (!path || path->value != number("100") ||
        v4::swapPath(target(), pools, address(0), Direction::ExactInput, number("100"), number("90"), {},
            {1000, 1200}) ||
        !v4::quotePath(target(), pools, address(0), Direction::ExactInput, number("100"))) {
        return 68;
    }
    const auto position = [](std::span<const std::uint8_t> payload) {
        std::vector<std::uint8_t> expected(68);
        selector(expected, {0xdd, 0x46, 0x50, 0x8f});
        word(expected, 4, 64);
        word(expected, 36, 1200);
        append(expected, dynamicBytes(payload));
        return expected;
    };
    std::vector<std::uint8_t> mint(416);
    std::ranges::copy(key, mint.begin());
    std::ranges::fill(std::span{mint}.subspan(160, 32), 0xff);
    mint[191] = 0x88;
    word(mint, 192, 120);
    word(mint, 224, 10);
    word(mint, 256, 100);
    word(mint, 288, 200);
    addressWord(mint, 320, 4);
    word(mint, 352, 384);
    std::vector<std::uint8_t> pair(64), sweep(64);
    addressWord(pair, 32, 2);
    word(sweep, 32, 1);
    const std::array<std::uint8_t, 3> mintActions{0x02, 0x0d, 0x14};
    const std::array mintParams{mint, pair, sweep};
    const auto created = v4::mintNative(target(), pool, -120, 120, number("10"), number("100"), number("200"),
        address(4), {1000, 1200}, refund);
    if (!created || created->value != number("100") ||
        created->call.calldata != position(actionsFixture(mintActions, mintParams)) ||
        v4::mint(target(), pool, -120, 120, number("10"), number("100"), number("200"), address(4),
            {1000, 1200})) {
        return 69;
    }
    std::vector<std::uint8_t> modify(192);
    word(modify, 0, 7);
    word(modify, 32, 10);
    word(modify, 64, 100);
    word(modify, 96, 200);
    word(modify, 128, 160);
    std::vector<std::uint8_t> close0(32), close1(32);
    addressWord(close1, 0, 2);
    const std::array<std::uint8_t, 4> increaseActions{0x00, 0x12, 0x12, 0x14};
    const std::array increaseParams{modify, close0, close1, sweep};
    const auto increased = v4::increaseNativeLiquidity(
        target(), pool, number("7"), number("10"), number("100"), number("200"), {1000, 1200}, refund);
    if (!increased || increased->value != number("100") ||
        increased->call.calldata != position(actionsFixture(increaseActions, increaseParams)) ||
        v4::increaseLiquidity(
            target(), pool, number("7"), number("10"), number("100"), number("200"), {1000, 1200})) {
        return 70;
    }
    pair.resize(96);
    addressWord(pair, 64, 4);
    const std::array<std::uint8_t, 2> decreaseActions{0x01, 0x11};
    const std::array decreaseParams{modify, pair};
    const auto decreased = v4::decreaseLiquidity(
        target(), pool, number("7"), number("10"), number("100"), number("200"), address(4), {1000, 1200});
    if (!decreased || decreased->calldata != position(actionsFixture(decreaseActions, decreaseParams)) ||
        !v4::collectFees(target(), pool, number("7"), address(4), {1000, 1200})) {
        return 71;
    }
    const v4::PoolKey invalidPool{address(2), address(0), 3000, 60, address(0)};
    return v4::poolId(invalidPool, provider) ? 72 : 0;
}

class PermitHashFixture final : public onchain::crypto::KeccakProvider {
public:
    mutable std::size_t calls{};
    bool wrongSigner{};

    auto digest(
        std::span<const std::byte> data) const -> std::expected<core::Hash256, onchain::crypto::Error> override
    {
        ++calls;
        const auto hash = [](std::string_view text) {
            return core::Hash256::fromHex(text).value();
        };
        const auto textMatches = [&](std::string_view value) {
            return std::ranges::equal(data, std::as_bytes(std::span{value.data(), value.size()}));
        };
        const auto bytesMatch = [&](const std::vector<std::uint8_t>& bytes) {
            return std::ranges::equal(data, std::as_bytes(std::span{bytes}));
        };
        const auto domainType = hash("0x8cad95687ba82c2ce50e74f7b754645e5117c3a5bec8151c0726d5857980a866");
        const auto name = hash("0x9ac997416e8ff9d2ff6bebeb7149f65cdae5e32e2b90440b566bb3044041d36a");
        const auto detailsType = hash("0x65626cad6cb96493bf6f5ebea28756c966f023ab9e8a83a7101849d5573b3678");
        const auto singleType = hash("0xf3841cd1ff0085026a6327b620b67997ce40f282c88a8e905a7a5626e310f3d0");
        const auto domain = hash("0xe86abf6abccba6682969b90cc56a53b23e82552b0b2212804211c62798467366");
        const auto details = hash("0x0194855fb2642c6a68dd917dd52ddc6ba5a246c7d7b0e166faf2de6d21a7d546");
        const auto structure = hash("0x344b3fde492a35e697995d92e66cd7b5706bf64648b14250884b91c74bf7b431");
        if (textMatches("EIP712Domain(string name,uint256 chainId,address verifyingContract)")) {
            return domainType;
        }
        if (textMatches("Permit2")) {
            return name;
        }
        if (textMatches("PermitDetails(address token,uint160 amount,uint48 expiration,uint48 nonce)")) {
            return detailsType;
        }
        if (textMatches("PermitSingle(PermitDetails details,address spender,uint256 sigDeadline)"
                        "PermitDetails(address token,uint160 amount,uint48 expiration,uint48 nonce)")) {
            return singleType;
        }
        std::vector<std::uint8_t> expected;
        append(expected, domainType.bytes());
        append(expected, name.bytes());
        expected.resize(128);
        word(expected, 64, 8453);
        addressWord(expected, 96, 9);
        if (bytesMatch(expected)) {
            return domain;
        }
        expected.assign(160, 0);
        std::ranges::copy(detailsType.bytes(), expected.begin());
        addressWord(expected, 32, 1);
        word(expected, 64, 100);
        word(expected, 96, 1200);
        word(expected, 128, 7);
        if (bytesMatch(expected)) {
            return details;
        }
        expected.assign(128, 0);
        std::ranges::copy(singleType.bytes(), expected.begin());
        std::ranges::copy(details.bytes(), expected.begin() + 32);
        addressWord(expected, 64, 8);
        word(expected, 96, 1100);
        if (bytesMatch(expected)) {
            return structure;
        }
        expected.assign({0x19, 0x01});
        append(expected, domain.bytes());
        append(expected, structure.bytes());
        if (bytesMatch(expected)) {
            return hash("0x5ede12eb07dcbf1eb12feeeb4bfff2915ed37850a2b4746c1f13e7930bef5759");
        }
        const auto batchType = hash("0xaf1b0d30d2cab0380e68f0689007e3254993c596f2fdd0aaa7f4d04f79440863");
        const auto secondDetail = hash("0xcb41b6b7b8b9efa2807b02639bc0d1126d27a521eef553427c4fc406243b0da8");
        const auto batchDetails = hash("0x904745b58400a193457cfe82ec5733bc439878316cc9208d44d37d84c78304fd");
        const auto batchStructure =
            hash("0x42ec9d91c378ee18d726dac720ab4d7dba999bf26f67281fd35001fb120ee072");
        if (textMatches("PermitBatch(PermitDetails[] details,address spender,uint256 sigDeadline)"
                        "PermitDetails(address token,uint160 amount,uint48 expiration,uint48 nonce)")) {
            return batchType;
        }
        expected.assign(160, 0);
        std::ranges::copy(detailsType.bytes(), expected.begin());
        addressWord(expected, 32, 2);
        word(expected, 64, 200);
        word(expected, 96, 1300);
        word(expected, 128, 9);
        if (bytesMatch(expected)) {
            return secondDetail;
        }
        expected.clear();
        append(expected, details.bytes());
        append(expected, secondDetail.bytes());
        if (bytesMatch(expected)) {
            return batchDetails;
        }
        expected.assign(128, 0);
        std::ranges::copy(batchType.bytes(), expected.begin());
        std::ranges::copy(batchDetails.bytes(), expected.begin() + 32);
        addressWord(expected, 64, 8);
        word(expected, 96, 1100);
        if (bytesMatch(expected)) {
            return batchStructure;
        }
        expected.assign({0x19, 0x01});
        append(expected, domain.bytes());
        append(expected, batchStructure.bytes());
        if (bytesMatch(expected)) {
            return hash("0x296456d136d549d76ce3b50af31bcceda49eb6698b71bf94f59a1f49675dc7d4");
        }
        const auto permissionType =
            hash("0x618358ac3db8dc274f0cd8829da7e234bd48cd73c4a740aede1adec9846d06a1");
        const auto transferType = hash("0x939c21a48a8dbe3a9a2404a1d46691e4d39f6583d6ec6b35714604c986d80106");
        const auto permissionHash =
            hash("0xa27f7f0286bacce6e09f2073e48fe00074d31b6a57d1e660498496bc96bbe9da");
        const auto transferHash = hash("0x3d5a5b7627dec7210c8cc555d15441ee6595c564eaf766ba45367d57eed10a4f");
        if (textMatches("TokenPermissions(address token,uint256 amount)")) {
            return permissionType;
        }
        if (textMatches(
                "PermitTransferFrom(TokenPermissions permitted,address spender,uint256 nonce,uint256 deadline)"
                "TokenPermissions(address token,uint256 amount)")) {
            return transferType;
        }
        expected.assign(96, 0);
        std::ranges::copy(permissionType.bytes(), expected.begin());
        addressWord(expected, 32, 1);
        word(expected, 64, 100);
        if (bytesMatch(expected)) {
            return permissionHash;
        }
        expected.assign(160, 0);
        std::ranges::copy(transferType.bytes(), expected.begin());
        std::ranges::copy(permissionHash.bytes(), expected.begin() + 32);
        addressWord(expected, 64, 4);
        word(expected, 96, 511);
        word(expected, 128, 1100);
        if (bytesMatch(expected)) {
            return transferHash;
        }
        expected.assign({0x19, 0x01});
        append(expected, domain.bytes());
        append(expected, transferHash.bytes());
        if (bytesMatch(expected)) {
            return hash("0xa169bdd73d1747df157b6bcf804b4f3006178ef8a4af8faaccdf002e5e48268d");
        }
        const auto transferBatchType =
            hash("0xfcf35f5ac6a2c28868dc44c302166470266239195f02b0ee408334829333b766");
        const auto permission2 = hash("0xbbbbf8e8a1f145f63c4e035093d0e74d9b636850d42146edc1211a1923755ce5");
        const auto transferBatchDetails =
            hash("0xbadb4fd2d9fea3916b6b0cc89e73b7a33123f88c273683ad5bd13788db0f3ad3");
        const auto transferBatchHash =
            hash("0x8bb79c6e0df148e77b324c98545869569cdb46e844a692ebbd3223576127f9ab");
        if (textMatches(
                "PermitBatchTransferFrom(TokenPermissions[] permitted,address spender,uint256 nonce,uint256 deadline)"
                "TokenPermissions(address token,uint256 amount)")) {
            return transferBatchType;
        }
        expected.assign(96, 0);
        std::ranges::copy(permissionType.bytes(), expected.begin());
        addressWord(expected, 32, 2);
        word(expected, 64, 200);
        if (bytesMatch(expected)) {
            return permission2;
        }
        expected.clear();
        append(expected, permissionHash.bytes());
        append(expected, permission2.bytes());
        if (bytesMatch(expected)) {
            return transferBatchDetails;
        }
        expected.assign(160, 0);
        std::ranges::copy(transferBatchType.bytes(), expected.begin());
        std::ranges::copy(transferBatchDetails.bytes(), expected.begin() + 32);
        addressWord(expected, 64, 4);
        word(expected, 96, 511);
        word(expected, 128, 1100);
        if (bytesMatch(expected)) {
            return transferBatchHash;
        }
        expected.assign({0x19, 0x01});
        append(expected, domain.bytes());
        append(expected, transferBatchHash.bytes());
        if (bytesMatch(expected)) {
            return hash("0xd3f800bfac2a236b6c7dd7838ba6956354abb127f492967c646d0546cf3ec652");
        }
        const auto witnessType = hash("0xfe32b99572031931a4b55453c81a3dd8362f52ca0ba9a2881292ae71da344056");
        const auto witness = hash("0x21af8c7292786a9f41289afd387ac08802e9a0241e3bc358817518e0f50b497d");
        const auto witnessPermitType =
            hash("0xb61d527f6dcc6ca547b9c1e9d510b4980a77b98f0af3c0f3d03ed26650e33f3c");
        const auto witnessStructure =
            hash("0xbbd036bd0683f56a6eb9b2ac20599107f7a935d6b645762d6366a3582f40b0d1");
        if (textMatches("TransferIntent(address recipient,uint256 amount)")) {
            return witnessType;
        }
        if (textMatches(
                "PermitWitnessTransferFrom(TokenPermissions permitted,address spender,uint256 nonce,uint256 deadline,"
                "TransferIntent witness)TokenPermissions(address token,uint256 amount)"
                "TransferIntent(address recipient,uint256 amount)")) {
            return witnessPermitType;
        }
        expected.assign(96, 0);
        std::ranges::copy(witnessType.bytes(), expected.begin());
        addressWord(expected, 32, 6);
        word(expected, 64, 100);
        if (bytesMatch(expected)) {
            return witness;
        }
        expected.assign(192, 0);
        std::ranges::copy(witnessPermitType.bytes(), expected.begin());
        std::ranges::copy(permissionHash.bytes(), expected.begin() + 32);
        addressWord(expected, 64, 4);
        word(expected, 96, 511);
        word(expected, 128, 1100);
        std::ranges::copy(witness.bytes(), expected.begin() + 160);
        if (bytesMatch(expected)) {
            return witnessStructure;
        }
        expected.assign({0x19, 0x01});
        append(expected, domain.bytes());
        append(expected, witnessStructure.bytes());
        if (bytesMatch(expected)) {
            return hash("0x0dfa75233417611b1101f89650d15fa4b5c28f490e318203ba340e6e1bafaaab");
        }
        const auto batchWitnessType =
            hash("0xb982160f4da26ea0e2030f156731ff6890dbbb7ec6a2354886007e5a5b0e7161");
        const auto secondWitness = hash("0x3761b51a480ef3c54441d87ec659dc9bf8af628152e7e73e4d971084c156acac");
        const auto witnessArray = hash("0xa92fd249cde31006e37b73d365b45396cb360e28324861f406d2cfab72d0cd58");
        const auto batchWitness = hash("0xf21b1246dc558c20cabbfe5b00273ee6b6777fd1cdbf9bec87e244ae5fd3b5a7");
        const auto batchWitnessPermitType =
            hash("0xfce10fd1806c7cd82fa1e6b370dba3d86697e3a447d2850c3e73cd45c2d8463f");
        const auto batchWitnessStructure =
            hash("0x6737d4edbf25281e7d37e9e50fce1514244fe7799a41779f71d100916369f17d");
        if (textMatches("BatchTransferIntent(TransferIntent[] transfers)"
                        "TransferIntent(address recipient,uint256 amount)")) {
            return batchWitnessType;
        }
        if (textMatches(
                "PermitBatchWitnessTransferFrom(TokenPermissions[] permitted,address spender,uint256 nonce,uint256 deadline,"
                "BatchTransferIntent witness)BatchTransferIntent(TransferIntent[] transfers)"
                "TokenPermissions(address token,uint256 amount)"
                "TransferIntent(address recipient,uint256 amount)")) {
            return batchWitnessPermitType;
        }
        expected.assign(96, 0);
        std::ranges::copy(witnessType.bytes(), expected.begin());
        addressWord(expected, 32, 7);
        word(expected, 64, 200);
        if (bytesMatch(expected)) {
            return secondWitness;
        }
        expected.clear();
        append(expected, witness.bytes());
        append(expected, secondWitness.bytes());
        if (bytesMatch(expected)) {
            return witnessArray;
        }
        expected.clear();
        append(expected, batchWitnessType.bytes());
        append(expected, witnessArray.bytes());
        if (bytesMatch(expected)) {
            return batchWitness;
        }
        expected.assign(192, 0);
        std::ranges::copy(batchWitnessPermitType.bytes(), expected.begin());
        std::ranges::copy(transferBatchDetails.bytes(), expected.begin() + 32);
        addressWord(expected, 64, 4);
        word(expected, 96, 511);
        word(expected, 128, 1100);
        std::ranges::copy(batchWitness.bytes(), expected.begin() + 160);
        if (bytesMatch(expected)) {
            return batchWitnessStructure;
        }
        expected.assign({0x19, 0x01});
        append(expected, domain.bytes());
        append(expected, batchWitnessStructure.bytes());
        if (bytesMatch(expected)) {
            return hash("0xc065cc733f1631c3104f615311b7b7ff45d28d1199ae8251faf3fada56ccd090");
        }
        // Deliberately fake recovery boundary; not real curve or provider qualification.
        if (bytesMatch(std::vector<std::uint8_t>(64, 5))) {
            core::Hash256::Bytes result{};
            std::ranges::fill(std::span{result}.last<20>(), wrongSigner ? 6 : 4);
            return core::Hash256{result};
        }
        return std::unexpected{onchain::crypto::Error::InvalidInput};
    }
};

class PermitRecoveryFixture final : public onchain::crypto::RecoveryProvider {
public:
    mutable std::size_t calls{};

    auto recover(const core::Hash256& digest, const onchain::crypto::Signature&) const
        -> std::expected<onchain::crypto::PublicKey, onchain::crypto::Error> override
    {
        ++calls;
        if (digest !=
                core::Hash256::fromHex("0x5ede12eb07dcbf1eb12feeeb4bfff2915ed37850a2b4746c1f13e7930bef5759")
                    .value() &&
            digest !=
                core::Hash256::fromHex("0x296456d136d549d76ce3b50af31bcceda49eb6698b71bf94f59a1f49675dc7d4")
                    .value() &&
            digest !=
                core::Hash256::fromHex("0xa169bdd73d1747df157b6bcf804b4f3006178ef8a4af8faaccdf002e5e48268d")
                    .value() &&
            digest !=
                core::Hash256::fromHex("0xd3f800bfac2a236b6c7dd7838ba6956354abb127f492967c646d0546cf3ec652")
                    .value() &&
            digest !=
                core::Hash256::fromHex("0x0dfa75233417611b1101f89650d15fa4b5c28f490e318203ba340e6e1bafaaab")
                    .value() &&
            digest !=
                core::Hash256::fromHex("0xc065cc733f1631c3104f615311b7b7ff45d28d1199ae8251faf3fada56ccd090")
                    .value()) {
            return std::unexpected{onchain::crypto::Error::InvalidSignature};
        }
        onchain::crypto::PublicKey::Bytes key{};
        key.fill(5);
        key.front() = 4;
        return onchain::crypto::PublicKey::fromUncompressed(key);
    }
};

int permit2()
{
    namespace v4 = defi::uniswap_v4;
    const Target spender{target().chainId, address(8)};
    const v4::PermitTerms terms{target(), spender, address(4), address(1), number("100"), 1200, 7, 1100};
    const auto domain =
        core::Hash256::fromHex("0xe86abf6abccba6682969b90cc56a53b23e82552b0b2212804211c62798467366").value();
    const v4::PermitObservation observed{target(), address(4), address(1), address(8),
        core::Hash256::fromHex("0x1111111111111111111111111111111111111111111111111111111111111111").value(),
        99, 1000, domain, {number("5"), 1020, 7}};
    PermitHashFixture keccak;
    PermitRecoveryFixture recovery;
    const auto review = v4::PermitReview::capture(terms, observed, 1000, keccak);
    if (!review || keccak.calls != 8 ||
        review->hashes().digest !=
            core::Hash256::fromHex("0x5ede12eb07dcbf1eb12feeeb4bfff2915ed37850a2b4746c1f13e7930bef5759")
                .value()) {
        return 73;
    }
    onchain::crypto::Signature::Bytes compact{};
    compact[31] = 1;
    compact[63] = 2;
    const auto signature = onchain::crypto::Signature::fromCompact(compact, 1).value();
    auto changed = observed;
    changed.allowance.nonce = 8;
    if (review->prepare(changed, 1001, v4::PermitDecision::Approve, signature, keccak, recovery) ||
        review->prepare(observed, 1001, v4::PermitDecision::Reject, signature, keccak, recovery) ||
        review->prepare(observed, 1100, v4::PermitDecision::Approve, signature, keccak, recovery) ||
        review->prepare(observed, 999, v4::PermitDecision::Approve, signature, keccak, recovery) ||
        recovery.calls != 0) {
        return 74;
    }
    keccak.wrongSigner = true;
    if (review->prepare(observed, 1001, v4::PermitDecision::Approve, signature, keccak, recovery)) {
        return 75;
    }
    keccak.wrongSigner = false;
    const auto permit =
        review->prepare(observed, 1001, v4::PermitDecision::Approve, signature, keccak, recovery);
    std::vector<std::uint8_t> expected(388);
    selector(expected, {0x2b, 0x67, 0xb5, 0x70});
    addressWord(expected, 4, 4);
    addressWord(expected, 36, 1);
    word(expected, 68, 100);
    word(expected, 100, 1200);
    word(expected, 132, 7);
    addressWord(expected, 164, 8);
    word(expected, 196, 1100);
    word(expected, 228, 256);
    word(expected, 260, 65);
    std::ranges::copy(compact, expected.begin() + 292);
    expected[356] = 28;
    if (!permit || permit->calldata != expected || recovery.calls != 2) {
        return 76;
    }
    auto invalid = terms;
    invalid.nonce = (std::uint64_t{1} << 48) - 1;
    changed = observed;
    changed.allowance.nonce = invalid.nonce;
    if (v4::PermitReview::capture(invalid, changed, 1000, keccak) ||
        v4::PermitReview::capture(terms, observed, 1121, keccak)) {
        return 77;
    }
    changed = observed;
    changed.domainSeparator = observed.blockHash;
    if (v4::PermitReview::capture(terms, changed, 1000, keccak)) {
        return 78;
    }
    const auto query = v4::permitDomain(target());
    const auto domainBytes = domain.bytes();
    if (!query || query->calldata != std::vector<std::uint8_t>{0x36, 0x44, 0xe5, 0x15} ||
        v4::decodePermitDomain(domainBytes) != domain || v4::decodePermitDomain(core::Hash256::Bytes{})) {
        return 79;
    }
    const auto revoke = v4::revokeAllowance(target(), spender, address(1));
    expected.assign(132, 0);
    selector(expected, {0x87, 0x51, 0x7c, 0x45});
    addressWord(expected, 4, 1);
    addressWord(expected, 36, 8);
    if (!revoke || revoke->calldata != expected) {
        return 80;
    }
    const auto invalidate = v4::invalidatePermitNonce(target(), spender, address(1), 7, 8);
    expected.resize(100);
    selector(expected, {0x65, 0xd9, 0x72, 0x3c});
    word(expected, 68, 8);
    if (!invalidate || invalidate->calldata != expected ||
        v4::invalidatePermitNonce(target(), spender, address(1), 7, 7) ||
        v4::invalidatePermitNonce(target(), spender, address(1), 7, 65543)) {
        return 81;
    }
    return 0;
}

class HookHashFixture final : public onchain::crypto::KeccakProvider {
public:
    explicit HookHashFixture(core::Hash256 result = core::Hash256::fromHex(
                                 "0xd57d6027b8dcb9ef6f4840a5af958a9994bf9ec1fd525a4b5fe8ba4b4d2778b0")
                                                        .value())
        : m_result{result}
    {
    }

    mutable std::vector<std::uint8_t> input;

    auto digest(std::span<const std::byte> bytes) const
        -> std::expected<core::Hash256, onchain::crypto::Error> override
    {
        input.clear();
        for (const auto byte : bytes) {
            input.push_back(std::to_integer<std::uint8_t>(byte));
        }
        return m_result;
    }

private:
    core::Hash256 m_result;
};

int v4Hooks()
{
    namespace v4 = defi::uniswap_v4;
    using defi::uniswap_v3::Direction;
    const auto hook = core::Address::fromHex("0x0000000000000000000000000000000000000080").value();
    const v4::PoolKey pool{address(1), address(2), v4::dynamicFeeFlag, 60, hook};
    auto invalid = pool;
    invalid.hooks = core::Address::fromHex("0x0000000000000000000000000000000000000088").value();
    if (!v4::beforeSwapHookPool(pool) || v4::beforeSwapHookPool(invalid) ||
        v4::swapExactInput(target(), pool, true, number("100"), number("90"), number("7"), {1000, 1100})) {
        return 82;
    }
    invalid = pool;
    invalid.hooks = address(0);
    const HookHashFixture provider;
    if (v4::poolId(invalid, provider)) {
        return 83;
    }
    const auto id = v4::poolId(pool, provider);
    std::vector<std::uint8_t> key(160);
    addressWord(key, 0, 1);
    addressWord(key, 32, 2);
    word(key, 64, v4::dynamicFeeFlag);
    word(key, 96, 60);
    word(key, 128, 128);
    if (!id || provider.input != key) {
        return 84;
    }
    const auto view = v4::getSlot0(target(), *id);
    std::vector<std::uint8_t> expected(36);
    selector(expected, {0xc8, 0x15, 0x64, 0x1c});
    std::ranges::copy(id->bytes(), expected.begin() + 4);
    if (!view || view->calldata != expected) {
        return 85;
    }
    std::vector<std::uint8_t> result(128);
    result[19] = 1; // 2^96.
    word(result, 64, (200u << 12u) | 100u);
    word(result, 96, 500);
    const auto slot = v4::decodeSlot0(result);
    if (!slot || slot->sqrtPriceX96 != number("79228162514264337593543950336") || slot->tick != 0 ||
        slot->lpFee != 500 || slot->protocolFee != ((200u << 12u) | 100u)) {
        return 86;
    }
    word(result, 64, 1001);
    if (v4::decodeSlot0(result)) {
        return 87;
    }
    const auto codeHash =
        core::Hash256::fromHex("0x1111111111111111111111111111111111111111111111111111111111111111").value();
    const auto blockHash =
        core::Hash256::fromHex("0x2222222222222222222222222222222222222222222222222222222222222222").value();
    const Target manager{target().chainId, address(8)};
    const v4::HookSwapTerms terms{target(), manager, pool, address(4), codeHash, true, Direction::ExactInput,
        number("100"), number("90"), number("7"), 600, 1100};
    const v4::HookObservation observed{target(), manager, *id, codeHash, blockHash, 99, 1000, *slot};
    const auto review = v4::HookSwapReview::capture(terms, observed, 1000, provider);
    if (!review || review->prepare(observed, 1001, v4::HookDecision::Reject) ||
        review->prepare(observed, 999, v4::HookDecision::Approve) ||
        review->prepare(observed, 1100, v4::HookDecision::Approve)) {
        return 88;
    }
    auto changed = observed;
    changed.slot.lpFee = 601;
    if (review->prepare(changed, 1001, v4::HookDecision::Approve) ||
        v4::HookSwapReview::capture(terms, changed, 1001, provider)) {
        return 89;
    }
    changed = observed;
    changed.hookCodeHash = blockHash;
    if (v4::HookSwapReview::capture(terms, changed, 1001, provider)) {
        return 90;
    }
    auto unbounded = terms;
    unbounded.minimumHopPriceX36 = {};
    if (v4::HookSwapReview::capture(unbounded, observed, 1000, provider)) {
        return 91;
    }
    const auto call = review->prepare(observed, 1001, v4::HookDecision::Approve);
    std::vector<std::uint8_t> swap(384);
    word(swap, 0, 32);
    std::ranges::copy(key, swap.begin() + 32);
    word(swap, 192, 1);
    word(swap, 224, 100);
    word(swap, 256, 90);
    word(swap, 288, 7);
    word(swap, 320, 320);
    std::vector<std::uint8_t> debt(64), credit(64);
    addressWord(debt, 0, 1);
    word(debt, 32, 100);
    addressWord(credit, 0, 2);
    word(credit, 32, 90);
    const std::array<std::uint8_t, 3> actions{0x06, 0x0c, 0x0f};
    const std::array params{swap, debt, credit};
    const auto payload = actionsFixture(actions, params);
    expected.assign(100, 0);
    selector(expected, {0x35, 0x93, 0x56, 0x4c});
    word(expected, 4, 96);
    word(expected, 36, 160);
    word(expected, 68, 1100);
    const std::array<std::uint8_t, 1> command{0x10};
    append(expected, dynamicBytes(command));
    const std::array inputs{payload};
    append(expected, bytesArray(inputs));
    if (!call || call->calldata != expected) {
        return 92;
    }
    auto exactOutput = terms;
    exactOutput.direction = Direction::ExactOutput;
    exactOutput.amount = number("90");
    exactOutput.limit = number("100");
    const auto exactReview = v4::HookSwapReview::capture(exactOutput, observed, 1000, provider);
    return exactReview && exactReview->prepare(observed, 1001, v4::HookDecision::Approve) ? 0 : 93;
}

int permit2Batch()
{
    namespace v4 = defi::uniswap_v4;
    const Target spender{target().chainId, address(8)};
    const auto domain =
        core::Hash256::fromHex("0xe86abf6abccba6682969b90cc56a53b23e82552b0b2212804211c62798467366").value();
    const auto block =
        core::Hash256::fromHex("0x1111111111111111111111111111111111111111111111111111111111111111").value();
    const std::array terms{
        v4::PermitTerms{target(), spender, address(4), address(1), number("100"), 1200, 7, 1100},
        v4::PermitTerms{target(), spender, address(4), address(2), number("200"), 1300, 9, 1100}};
    const std::array observed{v4::PermitObservation{target(), address(4), address(1), address(8), block, 99,
                                  1000, domain, {number("5"), 1020, 7}},
        v4::PermitObservation{
            target(), address(4), address(2), address(8), block, 99, 1000, domain, {number("6"), 1030, 9}}};
    PermitHashFixture keccak;
    PermitRecoveryFixture recovery;
    const auto review = v4::PermitBatchReview::capture(terms, observed, 1000, keccak);
    const auto expectedDigest =
        core::Hash256::fromHex("0x296456d136d549d76ce3b50af31bcceda49eb6698b71bf94f59a1f49675dc7d4").value();
    if (!review || review->hashes().digest != expectedDigest || keccak.calls != 10 ||
        review->terms().size() != 2 || review->observations()[1].allowance.nonce != 9) {
        return 94;
    }
    auto copied = review->terms();
    copied[0].amount = number("999");
    if (review->terms()[0].amount != number("100")) {
        return 95;
    }
    onchain::crypto::Signature::Bytes compact{};
    compact[31] = 1;
    compact[63] = 2;
    const auto signature = onchain::crypto::Signature::fromCompact(compact, 1).value();
    auto changed = observed;
    changed[1].allowance.nonce = 10;
    if (review->prepare(changed, 1001, v4::PermitDecision::Approve, signature, keccak, recovery) ||
        review->prepare(observed, 1001, v4::PermitDecision::Reject, signature, keccak, recovery) ||
        review->prepare(observed, 1100, v4::PermitDecision::Approve, signature, keccak, recovery) ||
        review->prepare(
            std::span{observed}.first(1), 1001, v4::PermitDecision::Approve, signature, keccak, recovery) ||
        recovery.calls != 0) {
        return 96;
    }
    keccak.wrongSigner = true;
    if (review->prepare(observed, 1001, v4::PermitDecision::Approve, signature, keccak, recovery)) {
        return 97;
    }
    keccak.wrongSigner = false;
    const auto call =
        review->prepare(observed, 1001, v4::PermitDecision::Approve, signature, keccak, recovery);
    std::vector<std::uint8_t> expected(612);
    selector(expected, {0x2a, 0x2d, 0x80, 0xd1});
    addressWord(expected, 4, 4);
    word(expected, 36, 96);
    word(expected, 68, 480);
    word(expected, 100, 96);
    addressWord(expected, 132, 8);
    word(expected, 164, 1100);
    word(expected, 196, 2);
    addressWord(expected, 228, 1);
    word(expected, 260, 100);
    word(expected, 292, 1200);
    word(expected, 324, 7);
    addressWord(expected, 356, 2);
    word(expected, 388, 200);
    word(expected, 420, 1300);
    word(expected, 452, 9);
    word(expected, 484, 65);
    std::ranges::copy(compact, expected.begin() + 516);
    expected[580] = 28;
    if (!call || call->calldata != expected || recovery.calls != 2) {
        return 98;
    }
    auto invalid = terms;
    invalid[1].token = invalid[0].token;
    changed = observed;
    changed[1].token = changed[0].token;
    if (v4::PermitBatchReview::capture(invalid, changed, 1000, keccak) ||
        v4::PermitBatchReview::capture(std::span{terms}.first(1), observed, 1000, keccak)) {
        return 99;
    }
    changed = observed;
    ++changed[1].blockNumber;
    if (v4::PermitBatchReview::capture(terms, changed, 1000, keccak)) {
        return 100;
    }
    invalid = terms;
    invalid[1].signatureDeadline = 1150;
    if (v4::PermitBatchReview::capture(invalid, observed, 1000, keccak)) {
        return 101;
    }
    changed = observed;
    std::swap(changed[0], changed[1]);
    if (review->prepare(changed, 1001, v4::PermitDecision::Approve, signature, keccak, recovery)) {
        return 102;
    }
    const std::array tokens{address(1), address(2)};
    const auto lockdown = v4::revokeAllowances(target(), spender, tokens);
    expected.assign(196, 0);
    selector(expected, {0xcc, 0x53, 0x28, 0x7f});
    word(expected, 4, 32);
    word(expected, 36, 2);
    addressWord(expected, 68, 1);
    addressWord(expected, 100, 8);
    addressWord(expected, 132, 2);
    addressWord(expected, 164, 8);
    if (!lockdown || lockdown->calldata != expected ||
        v4::revokeAllowances(target(), spender, std::array{address(1), address(1)}) ||
        v4::revokeAllowances(target(), spender, std::span{tokens}.first(1))) {
        return 103;
    }
    return 0;
}

int signatureTransfer()
{
    namespace v4 = defi::uniswap_v4;
    const auto nonce = number("511");
    const auto split = v4::splitTransferNonce(nonce);
    core::UInt256::Bytes topBit{};
    topBit.front() = 0x80;
    const core::UInt256 expectedMask{topBit};
    if (split.word != number("1") || split.bit != 255 || split.mask != expectedMask ||
        !v4::transferNonceUsed(nonce, expectedMask) || v4::transferNonceUsed(nonce, number("1"))) {
        return 104;
    }
    const auto first = v4::splitTransferNonce({});
    core::UInt256::Bytes maximum{};
    maximum.fill(0xff);
    const auto last = v4::splitTransferNonce(core::UInt256{maximum});
    maximum.front() = 0;
    if (first.word != core::UInt256{} || first.bit != 0 || first.mask != number("1") ||
        last.word != core::UInt256{maximum} || last.bit != 255 || last.mask != expectedMask) {
        return 105;
    }
    const auto read = v4::transferNonceBitmap(target(), address(4), nonce);
    std::vector<std::uint8_t> expected(68);
    selector(expected, {0x4f, 0xe0, 0x2b, 0x44});
    addressWord(expected, 4, 4);
    word(expected, 36, 1);
    if (!read || read->calldata != expected || v4::decodeTransferNonceBitmap(topBit) != expectedMask ||
        v4::decodeTransferNonceBitmap(std::span{topBit}.first(31))) {
        return 106;
    }
    const auto cancel = v4::invalidateTransferNonce(target(), nonce);
    expected.assign(68, 0);
    selector(expected, {0x3f, 0xf9, 0xdc, 0xb1});
    word(expected, 4, 1);
    expected[36] = 0x80;
    if (!cancel || cancel->calldata != expected) {
        return 107;
    }
    const auto domain =
        core::Hash256::fromHex("0xe86abf6abccba6682969b90cc56a53b23e82552b0b2212804211c62798467366").value();
    const auto block =
        core::Hash256::fromHex("0x1111111111111111111111111111111111111111111111111111111111111111").value();
    const v4::SignatureTransferTerms terms{target(), {target().chainId, address(4)}, address(4), address(1),
        address(6), number("100"), nonce, 1100};
    const v4::SignatureTransferObservation observed{
        target(), address(4), nonce, block, 99, 1000, domain, number("1")};
    PermitHashFixture keccak;
    PermitRecoveryFixture recovery;
    const auto review = v4::SignatureTransferReview::capture(terms, observed, 1000, keccak);
    if (!review ||
        review->hashes().digest !=
            core::Hash256::fromHex("0xa169bdd73d1747df157b6bcf804b4f3006178ef8a4af8faaccdf002e5e48268d")
                .value() ||
        keccak.calls != 8 || review->terms().recipient != address(6)) {
        return 108;
    }
    auto invalid = terms;
    invalid.spender.address = address(8);
    auto used = observed;
    used.bitmap = expectedMask;
    if (v4::SignatureTransferReview::capture(invalid, observed, 1000, keccak) ||
        v4::SignatureTransferReview::capture(terms, used, 1000, keccak) ||
        v4::SignatureTransferReview::capture(terms, observed, 1100, keccak)) {
        return 109;
    }
    onchain::crypto::Signature::Bytes compact{};
    compact[31] = 1;
    compact[63] = 2;
    const auto signature = onchain::crypto::Signature::fromCompact(compact, 1).value();
    if (review->prepare(used, 1001, v4::PermitDecision::Approve, signature, keccak, recovery) ||
        review->prepare(observed, 1001, v4::PermitDecision::Reject, signature, keccak, recovery) ||
        review->prepare(observed, 999, v4::PermitDecision::Approve, signature, keccak, recovery) ||
        recovery.calls != 0) {
        return 110;
    }
    keccak.wrongSigner = true;
    if (review->prepare(observed, 1001, v4::PermitDecision::Approve, signature, keccak, recovery)) {
        return 111;
    }
    keccak.wrongSigner = false;
    const auto call =
        review->prepare(observed, 1001, v4::PermitDecision::Approve, signature, keccak, recovery);
    expected.assign(388, 0);
    selector(expected, {0x30, 0xf2, 0x8b, 0x7a});
    addressWord(expected, 4, 1);
    word(expected, 36, 100);
    word(expected, 68, 511);
    word(expected, 100, 1100);
    addressWord(expected, 132, 6);
    word(expected, 164, 100);
    addressWord(expected, 196, 4);
    word(expected, 228, 256);
    word(expected, 260, 65);
    std::ranges::copy(compact, expected.begin() + 292);
    expected[356] = 28;
    return call && call->requiredSender == address(4) && call->call.calldata == expected &&
                   recovery.calls == 2
               ? 0
               : 112;
}

int signatureTransferBatch()
{
    namespace v4 = defi::uniswap_v4;
    const auto nonce = number("511");
    const auto domain =
        core::Hash256::fromHex("0xe86abf6abccba6682969b90cc56a53b23e82552b0b2212804211c62798467366").value();
    const auto block =
        core::Hash256::fromHex("0x1111111111111111111111111111111111111111111111111111111111111111").value();
    const Target spender{target().chainId, address(4)};
    const std::array terms{v4::SignatureTransferTerms{target(), spender, address(4), address(1), address(6),
                               number("100"), nonce, 1100},
        v4::SignatureTransferTerms{
            target(), spender, address(4), address(2), address(7), number("200"), nonce, 1100}};
    const v4::SignatureTransferObservation observed{
        target(), address(4), nonce, block, 99, 1000, domain, number("1")};
    PermitHashFixture keccak;
    PermitRecoveryFixture recovery;
    const auto review = v4::SignatureTransferBatchReview::capture(terms, observed, 1000, keccak);
    if (!review ||
        review->hashes().digest !=
            core::Hash256::fromHex("0xd3f800bfac2a236b6c7dd7838ba6956354abb127f492967c646d0546cf3ec652")
                .value() ||
        keccak.calls != 10 || review->terms().size() != 2) {
        return 113;
    }
    auto copied = review->terms();
    copied[1].recipient = address(8);
    if (review->terms()[1].recipient != address(7)) {
        return 114;
    }
    auto invalid = terms;
    invalid[1].token = invalid[0].token;
    auto used = observed;
    used.bitmap = v4::splitTransferNonce(nonce).mask;
    if (v4::SignatureTransferBatchReview::capture(invalid, observed, 1000, keccak) ||
        v4::SignatureTransferBatchReview::capture(terms, used, 1000, keccak) ||
        v4::SignatureTransferBatchReview::capture(std::span{terms}.first(1), observed, 1000, keccak)) {
        return 115;
    }
    invalid = terms;
    invalid[1].nonce = number("512");
    if (v4::SignatureTransferBatchReview::capture(invalid, observed, 1000, keccak)) {
        return 116;
    }
    invalid = terms;
    invalid[1].deadline = 1101;
    if (v4::SignatureTransferBatchReview::capture(invalid, observed, 1000, keccak)) {
        return 117;
    }
    onchain::crypto::Signature::Bytes compact{};
    compact[31] = 1;
    compact[63] = 2;
    const auto signature = onchain::crypto::Signature::fromCompact(compact, 1).value();
    if (review->prepare(used, 1001, v4::PermitDecision::Approve, signature, keccak, recovery) ||
        review->prepare(observed, 1001, v4::PermitDecision::Reject, signature, keccak, recovery) ||
        review->prepare(observed, 1100, v4::PermitDecision::Approve, signature, keccak, recovery) ||
        recovery.calls != 0) {
        return 118;
    }
    keccak.wrongSigner = true;
    if (review->prepare(observed, 1001, v4::PermitDecision::Approve, signature, keccak, recovery)) {
        return 119;
    }
    keccak.wrongSigner = false;
    const auto call =
        review->prepare(observed, 1001, v4::PermitDecision::Approve, signature, keccak, recovery);
    // Four-word top-level head, eight-word permit, five-word transfers, four-word signature.
    std::vector<std::uint8_t> expected(676);
    selector(expected, {0xed, 0xd9, 0x44, 0x4b});
    word(expected, 4, 128);
    word(expected, 36, 384);
    addressWord(expected, 68, 4);
    word(expected, 100, 544);
    word(expected, 132, 96);
    word(expected, 164, 511);
    word(expected, 196, 1100);
    word(expected, 228, 2);
    addressWord(expected, 260, 1);
    word(expected, 292, 100);
    addressWord(expected, 324, 2);
    word(expected, 356, 200);
    word(expected, 388, 2);
    addressWord(expected, 420, 6);
    word(expected, 452, 100);
    addressWord(expected, 484, 7);
    word(expected, 516, 200);
    word(expected, 548, 65);
    std::ranges::copy(compact, expected.begin() + 580);
    expected[644] = 28;
    return call && call->requiredSender == address(4) && call->call.calldata == expected &&
                   recovery.calls == 2
               ? 0
               : 120;
}

int signatureTransferWitness()
{
    namespace v4 = defi::uniswap_v4;
    const auto nonce = number("511");
    const auto domain =
        core::Hash256::fromHex("0xe86abf6abccba6682969b90cc56a53b23e82552b0b2212804211c62798467366").value();
    const auto block =
        core::Hash256::fromHex("0x1111111111111111111111111111111111111111111111111111111111111111").value();
    const v4::SignatureTransferTerms terms{target(), {target().chainId, address(4)}, address(4), address(1),
        address(6), number("100"), nonce, 1100};
    const v4::SignatureTransferObservation observed{
        target(), address(4), nonce, block, 99, 1000, domain, number("1")};
    PermitHashFixture keccak;
    PermitRecoveryFixture recovery;
    const auto review = v4::SignatureTransferReview::captureWitness(terms, observed, 1000, keccak);
    const auto witness =
        core::Hash256::fromHex("0x21af8c7292786a9f41289afd387ac08802e9a0241e3bc358817518e0f50b497d").value();
    if (!review || review->witness() != witness || keccak.calls != 10 ||
        review->hashes().digest !=
            core::Hash256::fromHex("0x0dfa75233417611b1101f89650d15fa4b5c28f490e318203ba340e6e1bafaaab")
                .value()) {
        return 121;
    }
    auto invalid = terms;
    invalid.spender.address = address(8);
    auto used = observed;
    used.bitmap = v4::splitTransferNonce(nonce).mask;
    if (v4::SignatureTransferReview::captureWitness(invalid, observed, 1000, keccak) ||
        v4::SignatureTransferReview::captureWitness(terms, used, 1000, keccak)) {
        return 122;
    }
    onchain::crypto::Signature::Bytes compact{};
    compact[31] = 1;
    compact[63] = 2;
    const auto signature = onchain::crypto::Signature::fromCompact(compact, 1).value();
    if (review->prepare(used, 1001, v4::PermitDecision::Approve, signature, keccak, recovery) ||
        review->prepare(observed, 1001, v4::PermitDecision::Reject, signature, keccak, recovery) ||
        review->prepare(observed, 1100, v4::PermitDecision::Approve, signature, keccak, recovery) ||
        recovery.calls != 0) {
        return 123;
    }
    keccak.wrongSigner = true;
    if (review->prepare(observed, 1001, v4::PermitDecision::Approve, signature, keccak, recovery)) {
        return 124;
    }
    keccak.wrongSigner = false;
    const auto call =
        review->prepare(observed, 1001, v4::PermitDecision::Approve, signature, keccak, recovery);
    std::vector<std::uint8_t> expected(612);
    selector(expected, {0x13, 0x7c, 0x29, 0xfe});
    addressWord(expected, 4, 1);
    word(expected, 36, 100);
    word(expected, 68, 511);
    word(expected, 100, 1100);
    addressWord(expected, 132, 6);
    word(expected, 164, 100);
    addressWord(expected, 196, 4);
    std::ranges::copy(witness.bytes(), expected.begin() + 228);
    word(expected, 260, 320);
    word(expected, 292, 480);
    constexpr std::string_view stub{"TransferIntent witness)TokenPermissions(address token,uint256 amount)"
                                    "TransferIntent(address recipient,uint256 amount)"};
    word(expected, 324, stub.size());
    std::ranges::copy(stub, expected.begin() + 356);
    word(expected, 484, 65);
    std::ranges::copy(compact, expected.begin() + 516);
    expected[580] = 28;
    if (!call || call->requiredSender != address(4) || call->call.calldata != expected ||
        recovery.calls != 2) {
        return 125;
    }
    const auto standard = v4::SignatureTransferReview::capture(terms, observed, 1000, keccak);
    return standard && !standard->witness() && standard->hashes().digest != review->hashes().digest ? 0 : 126;
}

int signatureTransferBatchWitness()
{
    namespace v4 = defi::uniswap_v4;
    const auto nonce = number("511");
    const auto domain =
        core::Hash256::fromHex("0xe86abf6abccba6682969b90cc56a53b23e82552b0b2212804211c62798467366").value();
    const auto block =
        core::Hash256::fromHex("0x1111111111111111111111111111111111111111111111111111111111111111").value();
    const Target spender{target().chainId, address(4)};
    const std::array terms{v4::SignatureTransferTerms{target(), spender, address(4), address(1), address(6),
                               number("100"), nonce, 1100},
        v4::SignatureTransferTerms{
            target(), spender, address(4), address(2), address(7), number("200"), nonce, 1100}};
    const v4::SignatureTransferObservation observed{
        target(), address(4), nonce, block, 99, 1000, domain, number("1")};
    PermitHashFixture keccak;
    PermitRecoveryFixture recovery;
    const auto review = v4::SignatureTransferBatchReview::captureWitness(terms, observed, 1000, keccak);
    const auto witness =
        core::Hash256::fromHex("0xf21b1246dc558c20cabbfe5b00273ee6b6777fd1cdbf9bec87e244ae5fd3b5a7").value();
    if (!review || review->witness() != witness || keccak.calls != 17 ||
        review->hashes().digest !=
            core::Hash256::fromHex("0xc065cc733f1631c3104f615311b7b7ff45d28d1199ae8251faf3fada56ccd090")
                .value()) {
        return 127;
    }
    auto invalid = terms;
    invalid[1].token = invalid[0].token;
    auto used = observed;
    used.bitmap = v4::splitTransferNonce(nonce).mask;
    if (v4::SignatureTransferBatchReview::captureWitness(invalid, observed, 1000, keccak) ||
        v4::SignatureTransferBatchReview::captureWitness(terms, used, 1000, keccak) ||
        v4::SignatureTransferBatchReview::captureWitness(std::span{terms}.first(1), observed, 1000, keccak)) {
        return 128;
    }
    onchain::crypto::Signature::Bytes compact{};
    compact[31] = 1;
    compact[63] = 2;
    const auto signature = onchain::crypto::Signature::fromCompact(compact, 1).value();
    if (review->prepare(used, 1001, v4::PermitDecision::Approve, signature, keccak, recovery) ||
        review->prepare(observed, 1001, v4::PermitDecision::Reject, signature, keccak, recovery) ||
        review->prepare(observed, 1100, v4::PermitDecision::Approve, signature, keccak, recovery) ||
        recovery.calls != 0) {
        return 129;
    }
    keccak.wrongSigner = true;
    if (review->prepare(observed, 1001, v4::PermitDecision::Approve, signature, keccak, recovery)) {
        return 130;
    }
    keccak.wrongSigner = false;
    const auto call =
        review->prepare(observed, 1001, v4::PermitDecision::Approve, signature, keccak, recovery);
    std::vector<std::uint8_t> expected(964);
    selector(expected, {0xfe, 0x8e, 0xc1, 0xa7});
    word(expected, 4, 192);
    word(expected, 36, 448);
    addressWord(expected, 68, 4);
    std::ranges::copy(witness.bytes(), expected.begin() + 100);
    word(expected, 132, 608);
    word(expected, 164, 832);
    word(expected, 196, 96);
    word(expected, 228, 511);
    word(expected, 260, 1100);
    word(expected, 292, 2);
    addressWord(expected, 324, 1);
    word(expected, 356, 100);
    addressWord(expected, 388, 2);
    word(expected, 420, 200);
    word(expected, 452, 2);
    addressWord(expected, 484, 6);
    word(expected, 516, 100);
    addressWord(expected, 548, 7);
    word(expected, 580, 200);
    constexpr std::string_view stub{
        "BatchTransferIntent witness)BatchTransferIntent(TransferIntent[] transfers)"
        "TokenPermissions(address token,uint256 amount)"
        "TransferIntent(address recipient,uint256 amount)"};
    word(expected, 612, stub.size());
    std::ranges::copy(stub, expected.begin() + 644);
    word(expected, 836, 65);
    std::ranges::copy(compact, expected.begin() + 868);
    expected[932] = 28;
    if (!call || call->requiredSender != address(4) || call->call.calldata != expected ||
        recovery.calls != 2) {
        return 131;
    }
    const auto standard = v4::SignatureTransferBatchReview::capture(terms, observed, 1000, keccak);
    return standard && !standard->witness() && standard->hashes().digest != review->hashes().digest ? 0 : 132;
}

class HookPathHashFixture final : public onchain::crypto::KeccakProvider {
public:
    auto digest(std::span<const std::byte> bytes) const
        -> std::expected<core::Hash256, onchain::crypto::Error> override
    {
        std::vector<std::uint8_t> key(160);
        addressWord(key, 0, 1);
        addressWord(key, 32, 2);
        word(key, 64, defi::uniswap_v4::dynamicFeeFlag);
        word(key, 96, 60);
        word(key, 128, 128);
        if (std::ranges::equal(bytes, std::as_bytes(std::span{key}))) {
            return core::Hash256::fromHex("0xd57d6027b8dcb9ef6f4840a5af958a9994bf9ec1fd525a4b5fe8ba4b4d2778b0")
                .value();
        }
        key.assign(160, 0);
        addressWord(key, 0, 2);
        addressWord(key, 32, 3);
        word(key, 64, 500);
        word(key, 96, 10);
        if (std::ranges::equal(bytes, std::as_bytes(std::span{key}))) {
            return core::Hash256::fromHex("0xaff61504c684166e13d82c0b5a36e05d33d12f0f878d11a049de34164c42cdfe")
                .value();
        }
        return std::unexpected{onchain::crypto::Error::InvalidInput};
    }
};

int v4HookPaths()
{
    namespace v4 = defi::uniswap_v4;
    using defi::uniswap_v3::Direction;
    const auto hook = core::Address::fromHex("0x0000000000000000000000000000000000000080").value();
    const auto codeHash =
        core::Hash256::fromHex("0x1111111111111111111111111111111111111111111111111111111111111111").value();
    const auto block =
        core::Hash256::fromHex("0x2222222222222222222222222222222222222222222222222222222222222222").value();
    const core::Hash256 noHook{core::Hash256::Bytes{}};
    const std::array pools{v4::PoolKey{address(1), address(2), v4::dynamicFeeFlag, 60, hook},
        v4::PoolKey{address(2), address(3), 500, 10, address(0)}};
    const Target manager{target().chainId, address(8)};
    const HookPathHashFixture provider;
    const v4::Slot0 slot{number("79228162514264337593543950336"), 0, 100, 500};
    const std::array observations{
        v4::HookObservation{
            target(), manager, v4::poolId(pools[0], provider).value(), codeHash, block, 99, 1000, slot},
        v4::HookObservation{
            target(), manager, v4::poolId(pools[1], provider).value(), noHook, block, 99, 1000, slot}};
    const v4::HookPathTerms terms{target(), manager, address(4), address(1), Direction::ExactInput,
        number("100"), number("90"), 1100,
        {{pools[0], codeHash, number("7"), 600}, {pools[1], noHook, number("8"), 500}}};
    const auto review = v4::HookPathReview::capture(terms, observations, 1000, provider);
    if (!review || review->prepare(observations, 1001, v4::HookDecision::Reject) ||
        review->prepare(observations, 999, v4::HookDecision::Approve) ||
        review->prepare(observations, 1100, v4::HookDecision::Approve)) {
        return 133;
    }
    auto changed = observations;
    ++changed[1].blockNumber;
    if (v4::HookPathReview::capture(terms, changed, 1000, provider) ||
        review->prepare(changed, 1001, v4::HookDecision::Approve)) {
        return 134;
    }
    changed = observations;
    changed[1].slot.lpFee = 501;
    if (v4::HookPathReview::capture(terms, changed, 1000, provider)) {
        return 135;
    }
    changed = observations;
    std::swap(changed[0], changed[1]);
    if (v4::HookPathReview::capture(terms, changed, 1000, provider) ||
        review->prepare(changed, 1001, v4::HookDecision::Approve)) {
        return 136;
    }
    auto invalid = terms;
    invalid.hops[1].minimumHopPriceX36 = {};
    if (v4::HookPathReview::capture(invalid, observations, 1000, provider)) {
        return 137;
    }
    invalid = terms;
    invalid.hops[1].pool = pools[0];
    if (v4::HookPathReview::capture(invalid, observations, 1000, provider)) {
        return 138;
    }
    const auto expected = [&](bool exactOutput) {
        std::vector<std::uint8_t> path(480);
        word(path, 0, 2);
        word(path, 32, 64);
        word(path, 64, 256);
        addressWord(path, 96, exactOutput ? 1 : 2);
        word(path, 128, v4::dynamicFeeFlag);
        word(path, 160, 60);
        word(path, 192, 128);
        word(path, 224, 160);
        addressWord(path, 288, exactOutput ? 2 : 3);
        word(path, 320, 500);
        word(path, 352, 10);
        word(path, 416, 160);
        std::vector<std::uint8_t> swap(192);
        word(swap, 0, 32);
        addressWord(swap, 32, exactOutput ? 3 : 1);
        word(swap, 64, 160);
        word(swap, 96, 640);
        word(swap, 128, 100);
        word(swap, 160, 90);
        append(swap, path);
        std::vector<std::uint8_t> prices(96);
        word(prices, 0, 2);
        word(prices, 32, 7);
        word(prices, 64, 8);
        append(swap, prices);
        std::vector<std::uint8_t> debt(64), credit(64);
        addressWord(debt, 0, 1);
        word(debt, 32, exactOutput ? 90 : 100);
        addressWord(credit, 0, 3);
        word(credit, 32, exactOutput ? 100 : 90);
        const std::array<std::uint8_t, 3> actions{
            static_cast<std::uint8_t>(exactOutput ? 0x09 : 0x07), 0x0c, 0x0f};
        const std::array params{swap, debt, credit};
        const auto payload = actionsFixture(actions, params);
        std::vector<std::uint8_t> result(100);
        selector(result, {0x35, 0x93, 0x56, 0x4c});
        word(result, 4, 96);
        word(result, 36, 160);
        word(result, 68, 1100);
        const std::array<std::uint8_t, 1> command{0x10};
        append(result, dynamicBytes(command));
        const std::array inputs{payload};
        append(result, bytesArray(inputs));
        return result;
    };
    const auto input = review->prepare(observations, 1001, v4::HookDecision::Approve);
    auto outputTerms = terms;
    outputTerms.direction = Direction::ExactOutput;
    const auto outputReview = v4::HookPathReview::capture(outputTerms, observations, 1000, provider);
    if (!input || input->requiredSender != address(4) || input->call.calldata != expected(false) ||
        !outputReview) {
        return 139;
    }
    const auto output = outputReview->prepare(observations, 1001, v4::HookDecision::Approve);
    const std::array prices{number("7"), number("8")};
    if (!output || output->call.calldata != expected(true) ||
        v4::swapPath(target(), pools, address(1), Direction::ExactInput, number("100"), number("90"), prices,
            {1000, 1100})) {
        return 140;
    }
    auto copy = review->terms();
    copy.hops.clear();
    return review->terms().hops.size() == 2 ? 0 : 141;
}

int v4HookLiquidity()
{
    namespace v4 = defi::uniswap_v4;
    const auto hook = core::Address::fromHex("0x0000000000000000000000000000000000000a00").value();
    const auto codeHash =
        core::Hash256::fromHex("0x1111111111111111111111111111111111111111111111111111111111111111").value();
    const auto block =
        core::Hash256::fromHex("0x2222222222222222222222222222222222222222222222222222222222222222").value();
    const v4::PoolKey pool{address(1), address(2), 3000, 60, hook};
    const Target poolManager{target().chainId, address(8)};
    const auto expectedId =
        core::Hash256::fromHex("0x6fc1b3b70161609d3e1f28df706e4bc3e3b18882c0206a5f1a3ba26dfd1e4161").value();
    const HookHashFixture provider{expectedId};
    const auto id = v4::poolId(pool, provider);
    std::vector<std::uint8_t> key(160);
    addressWord(key, 0, 1);
    addressWord(key, 32, 2);
    word(key, 64, 3000);
    word(key, 96, 60);
    word(key, 128, 0x0a00);
    if (!id || *id != expectedId || provider.input != key || !v4::liquidityHookPool(pool) ||
        v4::mint(target(), pool, -120, 120, number("10"), number("100"), number("200"), address(4),
            {1000, 1100})) {
        return 142;
    }
    auto packed = key;
    packed.resize(192);
    const auto hashBytes = expectedId.bytes();
    std::ranges::copy(std::span{hashBytes}.first<25>(), packed.begin() + 160);
    packed[187] = 120;
    packed[188] = 0xff;
    packed[189] = 0xff;
    packed[190] = 0x88;
    const auto info = v4::decodePositionInfo(packed, provider);
    if (!info || info->poolId != expectedId || info->tickLower != -120 || info->tickUpper != 120 ||
        info->hasSubscriber) {
        return 155;
    }
    packed[160] ^= 1;
    if (v4::decodePositionInfo(packed, provider)) {
        return 156;
    }
    auto invalidPool = pool;
    invalidPool.hooks = core::Address::fromHex("0x0000000000000000000000000000000000000a01").value();
    if (v4::liquidityHookPool(invalidPool)) {
        return 143;
    }
    const v4::Slot0 slot{number("79228162514264337593543950336"), 0, 100, 3000};
    const v4::HookLiquidityObservation observed{
        target(), poolManager, *id, codeHash, block, 99, 1000, slot, {}};
    const v4::HookLiquidityTerms terms{target(), poolManager, pool, address(4), codeHash,
        v4::HookLiquidityAction::Mint, {}, -120, 120, number("10"), number("100"), number("200"), 1100};
    const auto review = v4::HookLiquidityReview::capture(terms, observed, 1000, provider);
    if (!review || review->prepare(observed, 1001, v4::HookDecision::Reject) ||
        review->prepare(observed, 999, v4::HookDecision::Approve) ||
        review->prepare(observed, 1100, v4::HookDecision::Approve)) {
        return 144;
    }
    const auto position = [](std::span<const std::uint8_t> payload) {
        std::vector<std::uint8_t> expected(68);
        selector(expected, {0xdd, 0x46, 0x50, 0x8f});
        word(expected, 4, 64);
        word(expected, 36, 1100);
        append(expected, dynamicBytes(payload));
        return expected;
    };
    std::vector<std::uint8_t> mint(416);
    std::ranges::copy(key, mint.begin());
    std::ranges::fill(std::span{mint}.subspan(160, 32), 0xff);
    mint[191] = 0x88;
    word(mint, 192, 120);
    word(mint, 224, 10);
    word(mint, 256, 100);
    word(mint, 288, 200);
    addressWord(mint, 320, 4);
    word(mint, 352, 384);
    std::vector<std::uint8_t> pair(64);
    addressWord(pair, 0, 1);
    addressWord(pair, 32, 2);
    const std::array<std::uint8_t, 2> mintActions{0x02, 0x0d};
    const std::array mintParams{mint, pair};
    const auto created = review->prepare(observed, 1001, v4::HookDecision::Approve);
    if (!created || created->requiredSender != address(4) ||
        created->call.calldata != position(actionsFixture(mintActions, mintParams))) {
        return 145;
    }
    auto existing = observed;
    existing.position =
        v4::HookPositionState{number("7"), address(4), {pool, *id, -120, 120, false}, number("50")};
    auto change = terms;
    change.tokenId = number("7");
    change.action = v4::HookLiquidityAction::Increase;
    const auto increased = v4::HookLiquidityReview::capture(change, existing, 1000, provider);
    if (!increased) {
        return 146;
    }
    auto changed = existing;
    changed.position->owner = address(5);
    if (increased->prepare(changed, 1001, v4::HookDecision::Approve) ||
        v4::HookLiquidityReview::capture(change, changed, 1000, provider)) {
        return 147;
    }
    changed = existing;
    changed.position->info.hasSubscriber = true;
    if (v4::HookLiquidityReview::capture(change, changed, 1000, provider)) {
        return 148;
    }
    core::UInt256::Bytes maxLiquidity{};
    std::ranges::fill(std::span{maxLiquidity}.last<16>(), 0xff);
    changed = existing;
    changed.position->liquidity = core::UInt256{maxLiquidity};
    if (v4::HookLiquidityReview::capture(change, changed, 1000, provider)) {
        return 149;
    }
    std::vector<std::uint8_t> modify(192);
    word(modify, 0, 7);
    word(modify, 32, 10);
    word(modify, 64, 100);
    word(modify, 96, 200);
    word(modify, 128, 160);
    std::vector<std::uint8_t> close0(32), close1(32);
    addressWord(close0, 0, 1);
    addressWord(close1, 0, 2);
    const std::array<std::uint8_t, 3> increaseActions{0x00, 0x12, 0x12};
    const std::array increaseParams{modify, close0, close1};
    const auto addition = increased->prepare(existing, 1001, v4::HookDecision::Approve);
    if (!addition || addition->call.calldata != position(actionsFixture(increaseActions, increaseParams))) {
        return 150;
    }
    change.action = v4::HookLiquidityAction::Decrease;
    const auto decrease = v4::HookLiquidityReview::capture(change, existing, 1000, provider);
    if (!decrease) {
        return 151;
    }
    pair.resize(96);
    addressWord(pair, 64, 4);
    const std::array<std::uint8_t, 2> decreaseActions{0x01, 0x11};
    const std::array decreaseParams{modify, pair};
    const auto removal = decrease->prepare(existing, 1001, v4::HookDecision::Approve);
    change.liquidity = number("51");
    if (!removal || removal->call.calldata != position(actionsFixture(decreaseActions, decreaseParams)) ||
        v4::HookLiquidityReview::capture(change, existing, 1000, provider)) {
        return 152;
    }
    change.action = v4::HookLiquidityAction::Collect;
    change.liquidity = {};
    change.limit0 = {};
    change.limit1 = {};
    const auto collect = v4::HookLiquidityReview::capture(change, existing, 1000, provider);
    word(modify, 32, 0);
    word(modify, 64, 0);
    word(modify, 96, 0);
    const std::array collectParams{modify, pair};
    if (!collect) {
        return 153;
    }
    const auto payout = collect->prepare(existing, 1001, v4::HookDecision::Approve);
    return payout && payout->call.calldata == position(actionsFixture(decreaseActions, collectParams)) ? 0
                                                                                                       : 154;
}

}

int main(int argc, char** argv)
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
    if (mode == "v4") {
        return v4();
    }
    if (mode == "v4-paths") {
        return v4Paths();
    }
    if (mode == "router02") {
        return router02();
    }
    if (mode == "v4-native") {
        return v4Native();
    }
    if (mode == "permit2") {
        return permit2();
    }
    if (mode == "v4-hooks") {
        return v4Hooks();
    }
    if (mode == "permit2-batch") {
        return permit2Batch();
    }
    if (mode == "signature-transfer") {
        return signatureTransfer();
    }
    if (mode == "signature-transfer-batch") {
        return signatureTransferBatch();
    }
    if (mode == "signature-transfer-witness") {
        return signatureTransferWitness();
    }
    if (mode == "signature-transfer-batch-witness") {
        return signatureTransferBatchWitness();
    }
    if (mode == "v4-hook-paths") {
        return v4HookPaths();
    }
    if (mode == "v4-hook-liquidity") {
        return v4HookLiquidity();
    }
    return 17;
}
