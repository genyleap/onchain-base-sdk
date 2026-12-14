#include <array>
#include <cstdint>
#include <expected>
#include <optional>
#include <string_view>
#include <vector>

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

auto matchesTyped(const operation::PackedOperation& input, const core::Address& entry,
    const core::UInt256& chain, const std::optional<core::Address>& delegate,
    std::string_view expected, bool v09) -> bool
{
    const onchain::crypto::EthashKeccak provider;
    const auto result = v09
        ? operation::hashV09(input, entry, chain, delegate, provider)
        : operation::hashV08(input, entry, chain, delegate, provider);
    const auto oracle = core::Hash256::fromHex(expected);
    return result && oracle && *result == *oracle;
}

auto typedVectors(operation::PackedOperation input,
    const std::vector<std::uint8_t>& factory, const std::vector<std::uint8_t>& paymaster) -> int
{
    const auto entry = address(0x22);
    const auto chain = quantity("8453");
    input.initCode = {};
    input.paymasterAndData = {};
    for (const bool v09 : {false, true}) {
        if (!matchesTyped(input, entry, chain, {},
                "0x323053968331786af1ff75b45f51408d7efb1dd890e93e1a7f0b51a13ecffe9e", v09)) {
            return 4;
        }
        input.initCode = factory;
        input.paymasterAndData = paymaster;
        if (!matchesTyped(input, entry, chain, {},
                "0x8b6eaaea97f84074b8a2a7b2d11549e9f9d26e7508cb69e63dd29f8fbe74b92f", v09) ||
            !matchesTyped(input, entry, quantity("84532"), {},
                "0x356fcd0637fa0cbeb0f023b588dcc58a9ab018dd2b33930a0dd7d72fa76b36b6", v09) ||
            !matchesTyped(input, address(0x23), chain, {},
                "0xc3918e39b34c17d8c77345a0a7b8814cdb06a063ca957b1b5b9c8fb534ba5138", v09)) {
            return 5;
        }
        constexpr std::array<std::uint8_t, 1> data{0x99};
        const auto delegated = operation::packDelegatedInitCode(data);
        const auto marker = operation::packDelegatedInitCode({});
        if (!delegated || !marker) {
            return 6;
        }
        input.initCode = *delegated;
        if (!matchesTyped(input, entry, chain, address(0x55),
                "0xf02891757d38138fa110c1d2a7e9591907277145ef925493037ebaf316d209a3", v09)) {
            return 7;
        }
        input.initCode = *marker;
        if (!matchesTyped(input, entry, chain, address(0x55),
                "0xb9ea37499c5d764fa3411852856714649ef788dc031a48c2256fbbdbdf61270b", v09)) {
            return 8;
        }
        input.initCode = {};
        input.paymasterAndData = {};
    }

    input.initCode = factory;
    constexpr std::array<std::uint8_t, 8> magic{0x22, 0xe3, 0x25, 0xa2, 0x97, 0x43, 0x96, 0x56};
    auto signedPaymaster = paymaster;
    signedPaymaster.insert(signedPaymaster.end(), {0xaa, 0xbb, 0xcc, 0, 3});
    signedPaymaster.insert(signedPaymaster.end(), magic.begin(), magic.end());
    input.paymasterAndData = signedPaymaster;
    if (!matchesTyped(input, entry, chain, {},
            "0x2f2a4fc5da6be861e12821be4ccaa7e235f76a343b76c942596de165c2a0939a", false) ||
        !matchesTyped(input, entry, chain, {},
            "0x963ab8e4a59f91d64a345817b82dd466247058f06da328e212c97092b33537e1", true)) {
        return 9;
    }

    signedPaymaster = paymaster;
    signedPaymaster.insert(signedPaymaster.end(), {0xdd, 0, 1});
    signedPaymaster.insert(signedPaymaster.end(), magic.begin(), magic.end());
    input.paymasterAndData = signedPaymaster;
    if (!matchesTyped(input, entry, chain, {},
            "0x963ab8e4a59f91d64a345817b82dd466247058f06da328e212c97092b33537e1", true)) {
        return 10;
    }
    signedPaymaster = paymaster;
    signedPaymaster.insert(signedPaymaster.end(), {0, 0});
    signedPaymaster.insert(signedPaymaster.end(), magic.begin(), magic.end());
    input.paymasterAndData = signedPaymaster;
    if (!matchesTyped(input, entry, chain, {},
            "0xf5f04a833f3ddb5cf822605a9e505bab7bebc902f452bdcf01a7b9cbc52bb9ce", true)) {
        return 11;
    }
    return 0;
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
    return typedVectors(input, *init, *paymaster);
}
