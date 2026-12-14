#include <array>
#include <cstdint>
#include <expected>
#include <string_view>

import onchain.core;
import onchain.crypto.keccak;
import onchain.evm.account.operation;

namespace {

namespace core = onchain::core;
namespace operation = onchain::evm::account::operation;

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

auto matches(const operation::UnsignedV07& input, const core::Address& entryPoint,
    const core::UInt256& chain, std::string_view expected) -> bool
{
    const onchain::crypto::EthashKeccak provider;
    const auto hash = operation::hashV07(input, entryPoint, chain, provider);
    const auto oracle = core::Hash256::fromHex(expected);
    return hash && oracle && *hash == *oracle;
}

}

auto main() -> int
{
    constexpr std::array<std::uint8_t, 2> call{0xab, 0xcd};
    constexpr std::array<std::uint8_t, 1> data{0x99};
    operation::UnsignedV07 input{address(0x11), quantity("7"), {}, call,
        quantity("100000"), quantity("200000"), quantity("50000"),
        quantity("100"), quantity("200"), {}};
    if (!matches(input, address(0x22), quantity("8453"),
            "0x83bb8884be7dae83385cc195c3c7476da16a6164eb11ca08410b3aabc9e130cc")) {
        return 1;
    }
    const auto init = operation::packFactory(address(0x33), data);
    const auto paymaster = operation::packPaymaster(address(0x44), quantity("300"),
        quantity("400"), data);
    if (!init || !paymaster) {
        return 2;
    }
    input.initCode = *init;
    input.paymasterAndData = *paymaster;
    if (!matches(input, address(0x22), quantity("8453"),
            "0x7facfc421b6f4c5b0b959596faa4c77c0da8d7541301757bf611d6b6c770d71a") ||
        !matches(input, address(0x22), quantity("84532"),
            "0xc0dfee1fde4469c7147f155fb2f7c0e74ccdd9df3ae0829cfef947d19fa786f3") ||
        !matches(input, address(0x23), quantity("8453"),
            "0xaa2b67fde2bd5d39945d5b5fd68d2f1914ac0236c1700aee3f8da084b78ad054")) {
        return 3;
    }
    return 0;
}
