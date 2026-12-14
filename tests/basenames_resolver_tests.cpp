#include <array>
#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

import onchain.core;
import onchain.encoding.abi;
import onchain.evm.contract;
import onchain.identity.basenames.resolver;

namespace {

namespace resolver = onchain::identity::basenames::resolver;

namespace core = onchain::core;

namespace abi = onchain::encoding::abi;

namespace contract = onchain::evm::contract;

std::string hex(const std::vector<std::uint8_t>& bytes)
{
    constexpr std::string_view digits{"0123456789abcdef"};
    std::string output{"0x"};
    for (const auto byte : bytes) {
        output += digits[byte >> 4];
        output += digits[byte & 15];
    }
    return output;
}

int calls()
{
    const auto node = core::Hash256::fromHex(
        "0x0ce0cf417d89dba37069e17c423071dc8f71c1e403238b29e38a95808dd85894");
    const auto account = core::Address::fromHex("0x0000000000000000000000000000000000000033");
    if (!node || !account) {
        return 1;
    }
    for (const auto chain : {"8453", "84532"}) {
        const auto chainId = core::UInt256::fromDecimal(chain);
        if (!chainId) {
            return 2;
        }
        const contract::Target target{*chainId, *account};
        const auto registry = resolver::getResolver(target, *node);
        const auto address = resolver::getAddress(target, *node);
        const auto name = resolver::getName(target, *node);
        const auto suffix = std::string_view{chain} == "8453" ? "80002105" : "80014a34";
        if (!registry || !address || !name) {
            return 3;
        }
        if (hex(registry->calldata) != "0x0178b8bf" + node->toHex().substr(2) ||
            hex(name->calldata) != "0x691f3431" + node->toHex().substr(2) ||
            hex(address->calldata) !=
                "0xf1cb7e06" + node->toHex().substr(2) + std::string(56, '0') + suffix) {
            return 4;
        }
        for (const auto* call : {&*registry, &*address, &*name}) {
            if (call->target.chainId != *chainId || call->target.address != *account) {
                return 5;
            }
        }
    }
    return 0;
}

int registrar()
{
    const auto account =
        core::Address::fromHex("0x1234567890abcdef1234567890abcdef12345678").value();
    const auto destination =
        core::Address::fromHex("0x0000000000000000000000000000000000000033").value();
    const core::Address zero{core::Address::Bytes{}};
    for (const auto chain : {"8453", "84532"}) {
        const auto chainId = core::UInt256::fromDecimal(chain).value();
        const contract::Target target{chainId, destination};
        const auto call = resolver::getRegistrarName(target, account);
        if (!call || call->target.chainId != chainId || call->target.address != destination ||
            hex(call->calldata) !=
                "0x4ec3bd23" + std::string(24, '0') + account.toHex().substr(2)) {
            return 25;
        }
        const auto missingAccount = resolver::getRegistrarName(target, zero);
        const auto missingTarget = resolver::getRegistrarName({chainId, zero}, account);
        if (missingAccount ||
            missingAccount.error() != resolver::Failure{resolver::Error::ZeroAccount} ||
            missingTarget ||
            missingTarget.error() != resolver::Failure{resolver::Error::ZeroDestination}) {
            return 26;
        }
    }
    const auto unsupported =
        resolver::getRegistrarName({core::UInt256::fromDecimal("1").value(), destination}, account);
    return !unsupported &&
                   unsupported.error() == resolver::Failure{resolver::Error::UnsupportedChain}
               ? 0
               : 27;
}

int invalid()
{
    const core::Hash256 node{core::Hash256::Bytes{}};
    core::Address::Bytes address{};
    address.back() = 1;
    const auto wrongChain = core::UInt256::fromDecimal("1");
    const auto base = core::UInt256::fromDecimal("8453");
    if (!wrongChain || !base) {
        return 6;
    }
    const contract::Target unsupported{*wrongChain, core::Address{address}};
    const contract::Target zero{*base, core::Address{core::Address::Bytes{}}};
    for (const auto& result :
         {resolver::getResolver(unsupported, node),
          resolver::getAddress(unsupported, node),
          resolver::getName(unsupported, node)}) {
        if (result || result.error() != resolver::Failure{resolver::Error::UnsupportedChain}) {
            return 7;
        }
    }
    for (const auto& result :
         {resolver::getResolver(zero, node),
          resolver::getAddress(zero, node),
          resolver::getName(zero, node)}) {
        if (result || result.error() != resolver::Failure{resolver::Error::ZeroDestination}) {
            return 8;
        }
    }
    return 0;
}

int addresses()
{
    std::vector<std::uint8_t> registry(32);
    auto absent = resolver::decodeResolver(registry);
    if (!absent || absent->has_value()) {
        return 9;
    }
    registry.back() = 0x33;
    const auto expected = core::Address::fromHex("0x0000000000000000000000000000000000000033");
    const auto present = resolver::decodeResolver(registry);
    if (!expected || !present || *present != expected) {
        return 10;
    }
    registry.front() = 1;
    if (resolver::decodeResolver(registry) || resolver::decodeResolver({})) {
        return 11;
    }
    std::vector<std::uint8_t> dynamic(64);
    dynamic[31] = 32;
    absent = resolver::decodeAddress(dynamic);
    if (!absent || absent->has_value()) {
        return 12;
    }
    dynamic.resize(96);
    dynamic[63] = 20;
    dynamic[83] = 0x33;
    const auto decoded = resolver::decodeAddress(dynamic);
    if (!decoded || *decoded != expected) {
        return 13;
    }
    dynamic[83] = 0;
    if (resolver::decodeAddress(dynamic)) {
        return 14;
    }
    dynamic[63] = 19;
    if (resolver::decodeAddress(dynamic)) {
        return 15;
    }
    dynamic[63] = 20;
    dynamic[95] = 1;
    if (resolver::decodeAddress(dynamic)) {
        return 16;
    }
    dynamic.push_back(0);
    return resolver::decodeAddress(dynamic) ? 17 : 0;
}

int names()
{
    const std::array schema{abi::ScalarType{abi::ScalarKind::String, 0}};
    for (const auto& text :
         {std::string{}, std::string{"fixture.base.eth"}, std::string(255, 'a')}) {
        const std::array<abi::ScalarValue, 1> values{text};
        const auto encoded = abi::encodeScalars(schema, values);
        if (!encoded) {
            return 18;
        }
        const auto result = resolver::decodeName(*encoded);
        if (!result || (text.empty() ? result->has_value() : !*result || **result != text)) {
            return 19;
        }
    }
    const std::array<abi::ScalarValue, 1> oversized{std::string(256, 'a')};
    const auto encoded = abi::encodeScalars(schema, oversized);
    if (!encoded || resolver::decodeName(*encoded)) {
        return 20;
    }
    std::vector<std::uint8_t> malformed(96);
    malformed[31] = 32;
    malformed[63] = 1;
    malformed[64] = 0xff;
    if (resolver::decodeName(malformed) || resolver::decodeName({})) {
        return 21;
    }
    malformed[64] = 'a';
    malformed[95] = 1;
    return resolver::decodeName(malformed) ? 22 : 0;
}

}

int main(int argc, char** argv)
{
    if (argc != 2) {
        return 23;
    }
    const std::string_view scenario{argv[1]};
    if (scenario == "calls") {
        return calls();
    }
    if (scenario == "registrar") {
        return registrar();
    }
    if (scenario == "invalid") {
        return invalid();
    }
    if (scenario == "addresses") {
        return addresses();
    }
    if (scenario == "names") {
        return names();
    }
    return 24;
}
