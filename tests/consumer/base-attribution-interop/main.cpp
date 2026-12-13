#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <print>
#include <string>
#include <string_view>
#include <vector>

import onchain.core;
import onchain.base.attribution;

namespace {
namespace attr = onchain::base::attribution;
using onchain::core::Address;
using onchain::core::UInt256;
using attr::Attribution;
using attr::Bytes;
using attr::Registry;
using attr::StructuredAttribution;

constexpr std::string_view digits{"0123456789abcdef"};
constexpr std::string_view prefix{"deadbeef"};

auto bytes(std::string_view text) -> std::optional<Bytes>
{
    if (!text.starts_with("0x") || text.size() > 2 * (attr::maximumCborSize + 23) + 2 ||
        text.size() % 2 != 0) {
        return std::nullopt;
    }
    text.remove_prefix(2);
    Bytes result;
    result.reserve(text.size() / 2);
    for (std::size_t i{}; i < text.size(); i += 2) {
        const auto high = digits.find(text[i]);
        const auto low = digits.find(text[i + 1]);
        if (high == std::string_view::npos || low == std::string_view::npos) {
            return std::nullopt;
        }
        result.push_back(static_cast<std::uint8_t>((high << 4) | low));
    }
    return result;
}

auto hex(const Bytes& value) -> std::string
{
    std::string result{"0x"};
    result.reserve(2 + 2 * value.size());
    for (const auto byte : value) {
        result.push_back(digits[byte >> 4]);
        result.push_back(digits[byte & 15]);
    }
    return result;
}

auto registry() -> Registry
{
    return {UInt256::fromQuantity("0x2105").value(),
            Address::fromHex("0xcccccccccccccccccccccccccccccccccccccccc").value()};
}

auto compact(std::string_view name) -> std::optional<Attribution>
{
    if (name == "compact") {
        return Attribution{{"baseapp", "morpho"}, std::nullopt};
    }
    if (name == "custom") {
        return Attribution{{"baseapp", "morpho"}, registry()};
    }
    if (name == "compact-limit") {
        return Attribution{{std::string(255, 'x')}, std::nullopt};
    }
    return std::nullopt;
}

auto structured(std::string_view name) -> std::optional<StructuredAttribution>
{
    if (name != "structured") {
        return std::nullopt;
    }
    StructuredAttribution result;
    result.application = "baseapp";
    result.wallet = "privy";
    result.services = {"flashbots", "titan"};
    result.applicationRegistry = registry();
    // {"source": "webapp"}: one text-keyed CBOR map.
    result.metadata = bytes("0xa166736f7572636566776562617070").value();
    return result;
}

auto encode(std::string_view name) -> std::optional<Bytes>
{
    if (const auto value = compact(name)) {
        const auto result = attr::encode(*value);
        if (result) {
            return *result;
        }
    } else if (const auto value = structured(name)) {
        const auto result = attr::encodeStructured(*value);
        if (result) {
            return *result;
        }
    }
    return std::nullopt;
}

bool check(std::string_view name, std::string_view data)
{
    if (!data.starts_with("0xdeadbeef")) {
        return false;
    }
    const auto input = bytes(data);
    if (!input) {
        return false;
    }
    if (const auto value = compact(name)) {
        const auto result = attr::decode(*input);
        return result && *result && (**result).suffixOffset == prefix.size() / 2 &&
               (**result).attribution == *value;
    }
    if (const auto value = structured(name)) {
        const auto result = attr::decodeStructured(*input);
        return result && *result && (**result).suffixOffset == prefix.size() / 2 &&
               (**result).attribution == *value;
    }
    return false;
}

int selfTest()
{
    for (const std::string_view name : {"compact", "custom", "compact-limit", "structured"}) {
        const auto suffix = encode(name);
        if (!suffix) {
            return 1;
        }
        const auto data = "0x" + std::string{prefix} + hex(*suffix).substr(2);
        if (!check(name, data) || check(name, data.substr(0, data.size() - 2)) ||
            check(name, "0xdeadbeefgg") || check(name, "0xdeadbeef0") ||
            check(name, "0xfeedbeef" + hex(*suffix).substr(2))) {
            return 2;
        }
    }
    return encode("unknown") || check("unknown", "0xdeadbeef") ? 3 : 0;
}
}

int main(int argc, char** argv)
{
    if (argc == 2 && std::string_view{argv[1]} == "self-test") {
        return selfTest();
    }
    if (argc == 3 && std::string_view{argv[1]} == "emit") {
        if (const auto suffix = encode(argv[2])) {
            std::println("{}", hex(*suffix));
            return 0;
        }
    }
    if (argc == 4 && std::string_view{argv[1]} == "check") {
        return check(argv[2], argv[3]) ? 0 : 4;
    }
    return 5;
}
