#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <string_view>
#include <variant>
#include <vector>

import onchain.core;
import onchain.crypto;
import onchain.evm.contract;
import onchain.base.bridge;

namespace {

namespace core = onchain::core;
namespace bridge = onchain::base::bridge;

auto quantity(std::string_view text) -> core::UInt256
{
    return core::UInt256::fromDecimal(text).value();
}

auto address(std::uint8_t marker) -> core::Address
{
    core::Address::Bytes bytes{};
    bytes.fill(marker);
    return core::Address{bytes};
}

auto route() -> bridge::Route
{
    return {{quantity("1"), address(1)}, {quantity("8453"), address(2)}};
}

auto transfers() -> int
{
    const auto pair = route();
    constexpr std::array<std::uint8_t, 3> data{0x12, 0x00, 0xab};
    const auto eth = bridge::bridgeETHTo(pair, address(3), quantity("9"), 100000, data);
    std::vector<std::uint8_t> expected(164);
    expected[0] = 0xe1;
    expected[1] = 0x10;
    expected[2] = 0x13;
    expected[3] = 0xdd;
    std::fill_n(expected.begin() + 16, 20, 3);
    expected[65] = 1;
    expected[66] = 0x86;
    expected[67] = 0xa0;
    expected[99] = 0x60;
    expected[131] = 3;
    expected[132] = 0x12;
    expected[134] = 0xab;
    if (!eth || eth->call.calldata != expected || eth->call.target.address != address(1) ||
        eth->call.target.chainId != quantity("1") || eth->remoteBridge.address != address(2) ||
        eth->remoteBridge.chainId != quantity("8453") || eth->value != quantity("9")) {
        return 1;
    }
    const auto token = bridge::bridgeERC20To(pair, {address(4), address(5)}, address(3),
        quantity("9"), 100000, data);
    expected.assign(260, 0);
    expected[0] = 0x54;
    expected[1] = 0x0a;
    expected[2] = 0xbf;
    expected[3] = 0x73;
    std::fill_n(expected.begin() + 16, 20, 4);
    std::fill_n(expected.begin() + 48, 20, 5);
    std::fill_n(expected.begin() + 80, 20, 3);
    expected[131] = 9;
    expected[161] = 1;
    expected[162] = 0x86;
    expected[163] = 0xa0;
    expected[195] = 0xc0;
    expected[227] = 3;
    expected[228] = 0x12;
    expected[230] = 0xab;
    if (!token || token->call.calldata != expected || token->value != core::UInt256{}) {
        return 2;
    }
    const bridge::Route reverse{pair.remote, pair.local};
    const bridge::Route testnet{{quantity("11155111"), address(1)},
        {quantity("84532"), address(2)}};
    if (!bridge::bridgeETHTo(reverse, address(3), quantity("9"), 100000, {}) ||
        !bridge::bridgeERC20To(testnet, {address(4), address(5)}, address(3),
            quantity("9"), 100000, {}) ||
        !bridge::bridgeETHTo({testnet.remote, testnet.local}, address(3),
            quantity("9"), 100000, {})) {
        return 3;
    }
    return 0;
}

auto rejection() -> int
{
    const auto pair = route();
    const auto amount = quantity("9");
    auto wrong = pair;
    wrong.remote.chainId = quantity("84532");
    if (bridge::bridgeETHTo(wrong, address(3), amount, 100000, {}) ||
        bridge::bridgeETHTo(pair, address(0), amount, 100000, {}) ||
        bridge::bridgeETHTo(pair, pair.remote.address, amount, 100000, {}) ||
        bridge::bridgeETHTo(pair, address(3), {}, 100000, {}) ||
        bridge::bridgeETHTo(pair, address(3), amount, 0, {}) ||
        bridge::bridgeERC20To(pair, {address(0), address(5)}, address(3), amount, 100000, {})) {
        return 4;
    }
    const std::vector<std::uint8_t> bound(bridge::maximumExtraData);
    const std::vector<std::uint8_t> above(bound.size() + 1);
    if (!bridge::bridgeETHTo(pair, address(3), amount, 100000, bound) ||
        bridge::bridgeETHTo(pair, address(3), amount, 100000, above)) {
        return 5;
    }
    return 0;
}

class RecordingHash final : public onchain::crypto::KeccakProvider {
public:
    mutable std::vector<std::uint8_t> input;
    bool fail{};

    auto digest(std::span<const std::byte> data) const
        -> std::expected<core::Hash256, onchain::crypto::Error> override
    {
        input.clear();
        for (const auto byte : data) {
            input.push_back(std::to_integer<std::uint8_t>(byte));
        }
        if (fail) {
            return std::unexpected{onchain::crypto::Error::ProviderFailure};
        }
        core::Hash256::Bytes bytes{};
        bytes.fill(1);
        return core::Hash256{bytes};
    }
};

auto withdrawal() -> int
{
    constexpr std::array<std::uint8_t, 3> data{0x12, 0x00, 0xab};
    const bridge::Withdrawal fields{quantity("7"), address(2), address(3),
        quantity("9"), quantity("100000"), data};
    RecordingHash provider;
    const auto hash = bridge::hashWithdrawal(fields, provider);
    std::vector<std::uint8_t> expected(256);
    expected[31] = 7;
    std::fill_n(expected.begin() + 44, 20, 2);
    std::fill_n(expected.begin() + 76, 20, 3);
    expected[127] = 9;
    expected[157] = 1;
    expected[158] = 0x86;
    expected[159] = 0xa0;
    expected[191] = 0xc0;
    expected[223] = 3;
    expected[224] = 0x12;
    expected[226] = 0xab;
    if (!hash || provider.input != expected) {
        return 6;
    }
    const auto pair = route();
    const auto sent = bridge::sentMessages(pair.remote, *hash);
    const auto finalized = bridge::finalizedWithdrawals(pair.local, *hash);
    if (!sent || !finalized || sent->calldata.size() != 36 ||
        finalized->calldata.size() != 36 || sent->calldata[0] != 0x82 ||
        finalized->calldata[0] != 0xa1 ||
        bridge::sentMessages(pair.local, *hash) ||
        bridge::finalizedWithdrawals(pair.remote, *hash) ||
        bridge::sentMessages(pair.remote, core::Hash256{core::Hash256::Bytes{}})) {
        return 7;
    }
    constexpr std::array<std::uint8_t, 4> sentSelector{0x82, 0xe3, 0x70, 0x2d};
    constexpr std::array<std::uint8_t, 4> finalizedSelector{0xa1, 0x42, 0x38, 0xe7};
    if (!std::ranges::equal(std::span{sent->calldata}.first(4), sentSelector) ||
        !std::ranges::equal(std::span{finalized->calldata}.first(4), finalizedSelector) ||
        !std::ranges::equal(std::span{sent->calldata}.subspan(4), hash->bytes()) ||
        !std::ranges::equal(std::span{finalized->calldata}.subspan(4), hash->bytes())) {
        return 8;
    }
    std::array<std::uint8_t, 32> flag{};
    const auto no = bridge::decodeFlag(flag);
    flag.back() = 1;
    const auto yes = bridge::decodeFlag(flag);
    flag.back() = 2;
    if (!no || *no || !yes || !*yes || bridge::decodeFlag(flag) || bridge::decodeFlag(data)) {
        return 9;
    }
    provider.fail = true;
    const auto failure = bridge::hashWithdrawal(fields, provider);
    if (failure || failure.error() != bridge::Failure{onchain::crypto::Error::ProviderFailure}) {
        return 10;
    }
    const std::vector<std::uint8_t> oversized(bridge::maximumWithdrawalData + 1);
    auto invalid = fields;
    invalid.data = oversized;
    if (bridge::hashWithdrawal(invalid, provider)) {
        return 11;
    }
    return 0;
}

}

auto main(int argc, char** argv) -> int
{
    if (argc != 2) {
        return 12;
    }
    const std::string_view mode{argv[1]};
    if (mode == "transfers") {
        return transfers();
    }
    if (mode == "rejection") {
        return rejection();
    }
    if (mode == "withdrawal") {
        return withdrawal();
    }
    return 13;
}
