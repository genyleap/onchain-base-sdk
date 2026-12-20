#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <vector>
#include <utility>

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
    const attr::Attribution one{
        {"baseapp", "morpho"}, attr::Registry{UInt256::fromQuantity("0x2105").value(),
                                   Address::fromHex("0xcccccccccccccccccccccccccccccccccccccccc").value()}};
    const std::array values{zero, one};
    const std::array expected{hex("626173656170700700" + std::string{marker}),
        hex("cccccccccccccccccccccccccccccccccccccccc210502626173656170702c6d6f7270686f0e01" +
            std::string{marker})};
    for (std::size_t i{}; i < values.size(); ++i) {
        const auto encoded = attr::encode(values[i]);
        if (!encoded || *encoded != expected[i]) {
            return 1;
        }
        auto data = hex("dddddddd");
        data.insert(data.end(), expected[i].begin(), expected[i].end());
        const auto decoded = attr::decode(data);
        if (!decoded || !*decoded || (**decoded).suffixOffset != 4 || (**decoded).attribution != values[i]) {
            return 2;
        }
    }
    return 0;
}

template <class T>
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
    for (const auto& codes :
        {std::vector<std::string>{}, std::vector<std::string>{""}, std::vector<std::string>{"a,b"},
            std::vector<std::string>{"\x80"}, std::vector<std::string>{"a\n"}}) {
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
               Error::InvalidRegistry)
               ? 0
               : 9;
}

auto framed(attr::Bytes payload) -> attr::Bytes
{
    const auto size = payload.size();
    payload.push_back(static_cast<std::uint8_t>(size >> 8u));
    payload.push_back(static_cast<std::uint8_t>(size));
    payload.push_back(2);
    const auto magic = hex(marker);
    payload.insert(payload.end(), magic.begin(), magic.end());
    return payload;
}

int structured()
{
    attr::StructuredAttribution simple;
    simple.application = "baseapp";
    const auto encoded = attr::encodeStructured(simple);
    const auto golden = hex("a161616762617365617070000b02" + std::string{marker});
    if (!encoded || *encoded != golden) {
        return 11;
    }
    // Independent draft vector: app, wallet and service codes in non-sorted key order.
    auto external = hex("a361616762617365617070617765707269767961738269666c617368626f747365746974616e002602" +
                        std::string{marker});
    auto full = hex("deadbeef");
    full.insert(full.end(), external.begin(), external.end());
    const auto decoded = attr::decodeStructured(full);
    if (!decoded || !*decoded || (**decoded).suffixOffset != 4 ||
        (**decoded).attribution.application != "baseapp" || (**decoded).attribution.wallet != "privy" ||
        (**decoded).attribution.services != std::vector<std::string>{"flashbots", "titan"}) {
        return 12;
    }
    auto complex = (**decoded).attribution;
    complex.applicationRegistry = attr::Registry{UInt256::fromQuantity("0x2105").value(),
        Address::fromHex("0xBcf2B9598Ec0781eE49230CaACF0FB3C881B5195").value()};
    complex.walletRegistry = attr::Registry{UInt256::fromQuantity("0x14a34").value(),
        Address::fromHex("0xcccccccccccccccccccccccccccccccccccccccc").value()};
    // Metadata: {"x": [true, null, -1, 256, h'00ff', "é", {"k": 1}]}.
    complex.metadata = hex("a1617887f5f6201901004200ff62c3a9a1616b01");
    const auto bytes = attr::encodeStructured(complex);
    if (!bytes) {
        return 13;
    }
    const auto round = attr::decodeStructured(*bytes);
    if (!round || !*round || (**round).suffixOffset != 0 || (**round).attribution != complex) {
        return 14;
    }
    const auto empty = attr::encodeStructured({});
    return empty && *empty == framed(hex("a0")) ? 0 : 15;
}

// Pinned ox upstream test snapshots and ERC-8021 draft test vectors.
// See ADR-0069 for immutable source and deliberately stricter SDK boundaries.
int referenceVectors()
{
    struct CompactVector final {
        attr::Attribution value;
        std::string_view suffix;
    };

    const std::array compact{CompactVector{{{"baseapp", "morpho"}, {}},
                                 "626173656170702c6d6f7270686f0e0080218021802180218021802180218021"},
        CompactVector{{{"base", "uniswap", "cowswap"}, {}},
            "626173652c756e69737761702c636f7773776170140080218021802180218021802180218021"},
        CompactVector{
            {{"app123", "test456"}, {}}, "6170703132332c746573743435360e0080218021802180218021802180218021"},
        CompactVector{{{"app-name", "test_code"}, {}},
            "6170702d6e616d652c746573745f636f6465120080218021802180218021802180218021"},
        CompactVector{{{"BaseApp", "MorphoProtocol"}, {}},
            "426173654170702c4d6f7270686f50726f746f636f6c160080218021802180218021802180218021"},
        CompactVector{{{"baseapp", "morpho"},
                          attr::Registry{UInt256::fromQuantity("0x2105").value(),
                              Address::fromHex("0xcccccccccccccccccccccccccccccccccccccccc").value()}},
            "cccccccccccccccccccccccccccccccccccccccc210502626173656170702c6d6f7270686f0e01"
            "80218021802180218021802180218021"}};
    for (const auto& item : compact) {
        const auto encoded = attr::encode(item.value);
        const auto suffix = hex(item.suffix);
        if (!encoded || *encoded != suffix) {
            return 26;
        }
        auto data = hex("dddddddd");
        data.insert(data.end(), suffix.begin(), suffix.end());
        const auto decoded = attr::decode(data);
        if (!decoded || !*decoded || (**decoded).suffixOffset != 4 || (**decoded).attribution != item.value) {
            return 27;
        }
    }

    // The shared full draft/ox vector uses noncanonical map order and mixed-case address text.
    const auto full =
        hex("dddddddda46161676261736561707061776570726976796172a16161a26163663078323130356161782a"
            "307842636632423935393845633037383165453439323330436141434630464233433838314235313935"
            "616da26c75746d5f63616d706169676e6c77696e7465722d70726f6d6f66736f7572636566776562617070"
            "007b0280218021802180218021802180218021");
    const attr::StructuredAttribution expected{.application = "baseapp",
        .wallet = "privy",
        .applicationRegistry = attr::Registry{UInt256::fromQuantity("0x2105").value(),
            Address::fromHex("0xBcf2B9598Ec0781eE49230CaACF0FB3C881B5195").value()},
        .metadata = hex("a26c75746d5f63616d706169676e6c77696e7465722d70726f6d6f"
                        "66736f7572636566776562617070")};
    const auto decoded = attr::decodeStructured(full);
    if (!decoded || !*decoded || (**decoded).suffixOffset != 4 || (**decoded).attribution != expected) {
        return 28;
    }
    const auto encoded = attr::encodeStructured(expected);
    if (!encoded || encoded->size() != 123 + 19) {
        return 29;
    }
    const auto redecoded = attr::decodeStructured(*encoded);
    if (!redecoded || !*redecoded || (**redecoded).suffixOffset != 0 ||
        (**redecoded).attribution != expected) {
        return 30;
    }

    // The upstream empty-list snapshot is intentionally outside the SDK profile.
    if (!fails(attr::decode(hex("000080218021802180218021802180218021")), Error::InvalidCode)) {
        return 31;
    }
    return 0;
}

int structuredInvalid()
{
    for (const auto& [payload, error] : std::array{std::pair{"a26161617861616179", Error::InvalidCbor},
             std::pair{"a1616160", Error::InvalidCode}, std::pair{"a1616163612c62", Error::InvalidCode},
             std::pair{"a1616101", Error::InvalidCbor}, std::pair{"a161736178", Error::InvalidCbor},
             std::pair{"a161738101", Error::InvalidCbor}, std::pair{"a1617a00", Error::UnsupportedField},
             std::pair{"a16172a1617a00", Error::UnsupportedField},
             std::pair{"a16172a16161a0", Error::InvalidRegistry}, std::pair{"a1616d80", Error::InvalidCbor},
             std::pair{"a1616da2617801617802", Error::InvalidCbor},
             std::pair{"a1616da1617862c080", Error::InvalidCbor},
             std::pair{"a1616da161781801", Error::InvalidCbor},
             std::pair{"a1616da161789f01ff", Error::InvalidCbor},
             std::pair{"a1616da16178f93c00", Error::InvalidCbor},
             std::pair{"a1616da16178c001", Error::InvalidCbor}, std::pair{"a000", Error::InvalidCbor},
             std::pair{"a161616578", Error::Truncated}}) {
        if (!fails(attr::decodeStructured(framed(hex(payload))), error)) {
            return 16;
        }
    }
    const auto absent = attr::decodeStructured(hex("deadbeef"));
    if (!absent || *absent ||
        !fails(attr::decodeStructured(hex("02" + std::string{marker})), Error::Truncated) ||
        !fails(attr::decodeStructured(hex("ffff02" + std::string{marker})), Error::Truncated) ||
        !fails(attr::decodeStructured(hex("00" + std::string{marker})), Error::UnsupportedSchema)) {
        return 17;
    }
    attr::StructuredAttribution invalid;
    invalid.metadata = hex("a000");
    if (!fails(attr::encodeStructured(invalid), Error::InvalidCbor)) {
        return 18;
    }
    invalid.metadata.reset();
    invalid.application = "bad,code";
    if (!fails(attr::encodeStructured(invalid), Error::InvalidCode)) {
        return 19;
    }
    invalid.application.reset();
    invalid.applicationRegistry = attr::Registry{UInt256{}, Address{Address::Bytes{}}};
    return fails(attr::encodeStructured(invalid), Error::InvalidRegistry) ? 0 : 20;
}

int structuredLimits()
{
    attr::StructuredAttribution value;

    // Each canonical CBOR text-head width transition retains exact framing.
    struct Boundary final {
        std::size_t textSize;
        std::size_t headSize;
    };

    constexpr std::array boundaries{Boundary{23, 1}, Boundary{24, 2}, Boundary{255, 2}, Boundary{256, 3}};
    for (const auto& boundary : boundaries) {
        value.application = std::string(boundary.textSize, 'x');
        const auto bytes = attr::encodeStructured(value);
        if (!bytes || bytes->size() != 3 + boundary.headSize + boundary.textSize + 19) {
            return 26;
        }
        const auto round = attr::decodeStructured(*bytes);
        if (!round || !*round || (**round).attribution != value) {
            return 27;
        }
    }
    // Map, key and 3-byte text head consume six bytes.
    value.application = std::string(attr::maximumCborSize - 6, 'x');
    const auto encoded = attr::encodeStructured(value);
    if (!encoded || encoded->size() != attr::maximumCborSize + 19) {
        return 21;
    }
    const auto decoded = attr::decodeStructured(*encoded);
    if (!decoded || !*decoded || (**decoded).attribution != value) {
        return 22;
    }
    value.application->push_back('x');
    if (!fails(attr::encodeStructured(value), Error::SizeLimit)) {
        return 23;
    }
    // Account for the additional map key and container head at the same limit.
    value.application = std::string(attr::maximumCborSize - 11, 'x');
    value.services = {"x"};
    const auto aggregate = attr::encodeStructured(value);
    if (!aggregate || aggregate->size() != attr::maximumCborSize + 19) {
        return 28;
    }
    const auto aggregateRound = attr::decodeStructured(*aggregate);
    if (!aggregateRound || !*aggregateRound || (**aggregateRound).attribution != value) {
        return 29;
    }
    value.application->push_back('x');
    if (!fails(attr::encodeStructured(value), Error::SizeLimit)) {
        return 30;
    }
    value.application.reset();
    value.services.assign(4096, "x");
    if (!fails(attr::encodeStructured(value), Error::SizeLimit)) {
        return 24;
    }
    value.services.clear();
    auto deep = hex("a16178");
    deep.insert(deep.end(), 17, 0x81);
    deep.push_back(0xf6);
    value.metadata = deep;
    return fails(attr::encodeStructured(value), Error::SizeLimit) ? 0 : 25;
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
    if (test == "structured") return structured();
    if (test == "reference_vectors") {
        return referenceVectors();
    }
    if (test == "structured_invalid") return structuredInvalid();
    if (test == "structured_limits") return structuredLimits();
    return 101;
}
