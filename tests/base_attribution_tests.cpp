#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

import onchain.core;
import onchain.base.attribution;

namespace {

namespace attr = onchain::base::attribution;
using onchain::core::UInt256;
using onchain::core::Address;
using attr::Error;

auto hex(std::string_view text) -> attr::Bytes
{
    attr::Bytes result;
    for (std::size_t i{}; i < text.size(); i += 2) {
        result.push_back(static_cast<std::uint8_t>(std::stoi(std::string{text.substr(i, 2)}, nullptr, 16)));
    }
    return result;
}

constexpr std::string_view marker{"80218021802180218021802180218021"};

int vectors()
{
    const attr::Attribution zero{{"baseapp"}, std::nullopt};
    const attr::Attribution one{{"baseapp", "morpho"}, attr::Registry{
        UInt256::fromQuantity("0x2105").value(),
        Address::fromHex("0xcccccccccccccccccccccccccccccccccccccccc").value()}};
    const std::array values{zero, one};
    const std::array expected{
        hex("626173656170700700" + std::string{marker}),
        hex("cccccccccccccccccccccccccccccccccccccccc210502626173656170702c6d6f7270686f0e01" + std::string{marker})};
    for (std::size_t i{}; i < values.size(); ++i) {
        const auto encoded = attr::encode(values[i]);
        if (!encoded || *encoded != expected[i]) {
            return 1;
        }
        auto data = hex("dddddddd");
        data.insert(data.end(), expected[i].begin(), expected[i].end());
        const auto decoded = attr::decode(data);
        if (!decoded || !*decoded || (**decoded).suffixOffset != 4 ||
            (**decoded).attribution != values[i]) {
            return 2;
        }
    }
    return 0;
}

template<class T>
bool fails(const std::expected<T, Error>& value, Error expected)
{
    return !value && value.error() == expected;
}

int boundaries()
{
    const attr::Attribution max{{std::string(255, 'x')}, std::nullopt};
    const auto encoded = attr::encode(max);
    if (!encoded || encoded->size() != 273) {
        return 3;
    }
    const auto decoded = attr::decode(*encoded);
    if (!decoded || !*decoded || (**decoded).attribution != max ||
        !fails(attr::encode({{std::string(256, 'x')}, {}}), Error::SizeLimit) ||
        !fails(attr::encode({{std::string(255, 'x'), "a"}, {}}), Error::SizeLimit)) {
        return 4;
    }
    UInt256::Bytes full{};
    full.fill(0xff);
    const attr::Attribution custom{{"x"}, attr::Registry{UInt256{full}, Address{Address::Bytes{}}}};
    const auto wide = attr::encode(custom);
    if (!wide) {
        return 5;
    }
    const auto roundtrip = attr::decode(*wide);
    return roundtrip && *roundtrip && (**roundtrip).attribution == custom ? 0 : 6;
}

int invalid()
{
    for (const auto& codes : {std::vector<std::string>{}, std::vector<std::string>{""},
                              std::vector<std::string>{"a,b"}, std::vector<std::string>{"\x80"},
                              std::vector<std::string>{"a\n"}}) {
        if (!fails(attr::encode({codes, {}}), Error::InvalidCode)) {
            return 7;
        }
    }
    const auto none = attr::decode(hex("dddddddd"));
    if (!none || *none || !fails(attr::decode(hex(std::string{marker})), Error::Truncated) ||
        !fails(attr::decode(hex("ff" + std::string{marker})), Error::UnsupportedSchema) ||
        !fails(attr::decode(hex("02" + std::string{marker})), Error::UnsupportedSchema) ||
        !fails(attr::decode(hex("ff00" + std::string{marker})), Error::Truncated) ||
        !fails(attr::decode(hex("0000" + std::string{marker})), Error::InvalidCode) ||
        !fails(attr::decode(hex("2c0100" + std::string{marker})), Error::InvalidCode) ||
        !fails(attr::decode(hex("612c0200" + std::string{marker})), Error::InvalidCode) ||
        !fails(attr::decode(hex("8061010200" + std::string{marker})), Error::InvalidCode) ||
        !fails(attr::decode(hex("610101" + std::string{marker})), Error::Truncated) ||
        !fails(attr::decode(hex("00610101" + std::string{marker})), Error::InvalidRegistry)) {
        return 8;
    }
    return fails(attr::encode({{"a"}, attr::Registry{UInt256{}, Address{Address::Bytes{}}}}),
                 Error::InvalidRegistry) ? 0 : 9;
}

}

int main(int argc, char** argv)
{
    if (argc != 2) {
        return 100;
    }
    const std::string_view test{argv[1]};
    if (test == "vectors") return vectors();
    if (test == "boundaries") return boundaries();
    if (test == "invalid") return invalid();
    return 101;
}
