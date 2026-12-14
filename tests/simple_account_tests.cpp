#include <algorithm>
#include <array>
#include <cstdint>
#include <expected>
#include <string_view>
#include <vector>

import onchain.core;
import onchain.evm.contract;
import onchain.evm.contract.simple_account;

namespace {

namespace core = onchain::core;
namespace account = onchain::evm::contract::simple_account;
using onchain::evm::contract::Target;

auto address(std::uint8_t marker) -> core::Address
{
    core::Address::Bytes bytes{};
    bytes.fill(marker);
    return core::Address{bytes};
}

auto quantity(std::string_view text) -> core::UInt256
{
    return core::UInt256::fromQuantity(text).value();
}

auto vectors() -> int
{
    const Target target{quantity("0x2105"), address(1)};
    constexpr std::array<std::uint8_t, 3> data{0x12, 0x34, 0x00};
    const auto call = account::execute(target, address(2), quantity("0x1234"), data);
    std::vector<std::uint8_t> expected(164);
    expected[0] = 0xb6;
    expected[1] = 0x1d;
    expected[2] = 0x27;
    expected[3] = 0xf6;
    std::fill_n(expected.begin() + 16, 20, 2);
    expected[66] = 0x12;
    expected[67] = 0x34;
    expected[99] = 0x60;
    expected[131] = 3;
    expected[132] = 0x12;
    expected[133] = 0x34;
    if (!call || call->target.address != target.address ||
        call->target.chainId != target.chainId || call->calldata != expected) {
        return 1;
    }
    const auto create = account::createAccount(target, address(2), quantity("0x1234"));
    const auto read = account::getAddress(target, address(2), quantity("0x1234"));
    expected.resize(68);
    expected[0] = 0x5f;
    expected[1] = 0xbf;
    expected[2] = 0xb9;
    expected[3] = 0xcf;
    if (!create || create->calldata != expected) {
        return 2;
    }
    expected[0] = 0x8c;
    expected[1] = 0xb8;
    expected[2] = 0x4e;
    expected[3] = 0x18;
    if (!read || read->calldata != expected) {
        return 3;
    }
    std::array<std::uint8_t, 32> result{};
    std::fill_n(result.begin() + 12, 20, 2);
    const auto decoded = account::decodeAddress(result);
    if (!decoded || *decoded != address(2)) {
        return 4;
    }
    result.front() = 1;
    if (account::decodeAddress(result) ||
        account::decodeAddress(std::array<std::uint8_t, 32>{}) ||
        account::decodeAddress(data)) {
        return 5;
    }
    return 0;
}

auto limits() -> int
{
    const Target target{quantity("0x2105"), address(1)};
    const std::vector<std::uint8_t> bound(130912);
    const auto valid = account::execute(target, address(2), {}, bound);
    const std::vector<std::uint8_t> above(bound.size() + 1);
    if (!valid || valid->calldata.size() != 131044 ||
        account::execute(target, address(2), {}, above) ||
        account::execute(target, address(0), {}, {}) ||
        account::execute({{}, address(1)}, address(2), {}, {}) ||
        account::createAccount({target.chainId, address(0)}, address(2), {}) ||
        account::getAddress(target, address(0), {})) {
        return 6;
    }
    return 0;
}

}

auto main(int argc, char** argv) -> int
{
    if (argc != 2) {
        return 7;
    }
    const std::string_view mode{argv[1]};
    if (mode == "vectors") {
        return vectors();
    }
    if (mode == "limits") {
        return limits();
    }
    return 8;
}
