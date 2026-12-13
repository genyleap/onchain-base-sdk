#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <string>
#include <string_view>

import onchain.core;
import onchain.crypto;
import onchain.identity.basenames;

namespace {

namespace names = onchain::identity::basenames;

namespace core = onchain::core;

namespace crypto = onchain::crypto;

class Probe final : public crypto::KeccakProvider {
public:
    mutable std::size_t calls{};
    std::size_t failAt{};
    mutable bool valid{true};
    bool inspect{};

    auto digest(std::span<const std::byte> bytes) const
        -> std::expected<core::Hash256, crypto::Error> override
    {
        ++calls;
        if (inspect) {
            switch (calls) {
            case 1:
                valid = valid && std::ranges::equal(bytes, std::as_bytes(std::span{"eth", 3}));
                break;
            case 2:
            case 4: {
                std::array<std::byte, 64> expected{};
                if (calls == 4) {
                    std::fill_n(expected.begin(), 32, std::byte{2});
                }
                std::fill_n(expected.begin() + 32, 32, static_cast<std::byte>(calls - 1));
                valid = valid && std::ranges::equal(bytes, expected);
                break;
            }
            case 3:
                valid = valid && std::ranges::equal(bytes, std::as_bytes(std::span{"a", 1}));
                break;
            default:
                valid = false;
                break;
            }
        }
        if (calls == failAt) {
            return std::unexpected{crypto::Error::ProviderUnavailable};
        }
        core::Hash256::Bytes output{};
        output.fill(static_cast<std::uint8_t>(calls));
        return core::Hash256{output};
    }
};

class Normalizer final : public names::NameNormalizer {
public:
    mutable std::size_t calls{};
    std::expected<std::string, crypto::Error> output{std::string{}};

    auto normalize(std::string_view) const -> std::expected<std::string, crypto::Error> override
    {
        ++calls;
        return output;
    }
};

int utf8Provider()
{
    Normalizer normalizer;
    Probe provider;
    constexpr std::string_view canonical{"\xc3\xa9.base.eth"};
    normalizer.output = std::string{canonical};
    std::string input{"e\xcc\x81.base.eth"};
    const auto normalized = names::normalizeUtf8Name(input, normalizer);
    const auto noncanonical = names::nameHashNormalizedUtf8(input, normalizer, provider);
    input.clear();
    if (!normalized || *normalized != canonical || noncanonical ||
        noncanonical.error() != crypto::Error::InvalidInput || provider.calls != 0) {
        return 27;
    }
    const auto hashed = names::nameHashNormalizedUtf8(canonical, normalizer, provider);
    if (!hashed || provider.calls != 6 || normalizer.calls != 3) {
        return 28;
    }
    const auto root = names::nameHashNormalizedUtf8("", normalizer, provider);
    if (!root || *root != core::Hash256{core::Hash256::Bytes{}} || provider.calls != 6 ||
        normalizer.calls != 3) {
        return 29;
    }
    for (const auto malformed :
         {"\xc0\xaf",
          "\x80",
          "\xe0\x80\x80",
          "\xed\xa0\x80",
          "\xf4\x90\x80\x80",
          "\xf0\x9f\x98",
          "\xc2\x85",
          "a\r",
          "\x7f",
          "\xe2\x28\xa1"}) {
        const auto previousCalls = normalizer.calls;
        const auto rejected = names::nameHashNormalizedUtf8(malformed, normalizer, provider);
        if (rejected || rejected.error() != crypto::Error::InvalidInput ||
            normalizer.calls != previousCalls || provider.calls != 6) {
            return 30;
        }
        normalizer.output = std::string{malformed};
        const auto invalidOutput = names::normalizeUtf8Name("a", normalizer);
        if (invalidOutput || invalidOutput.error() != crypto::Error::ProviderFailure ||
            normalizer.calls != previousCalls + 1) {
            return 31;
        }
    }
    for (const auto bad : {"", ".", "a.", ".a", "a..b"}) {
        normalizer.output = std::string{bad};
        const auto result = names::nameHashNormalizedUtf8("a", normalizer, provider);
        if (result || result.error() != crypto::Error::ProviderFailure || provider.calls != 6) {
            return 32;
        }
    }
    const auto calls = normalizer.calls;
    const auto large = names::normalizeUtf8Name(std::string(256, 'a'), normalizer);
    if (large || large.error() != crypto::Error::SizeLimit || normalizer.calls != calls) {
        return 33;
    }
    for (const auto size : {64u, 256u}) {
        normalizer.output = std::string(size, 'a');
        const auto result = names::nameHashNormalizedUtf8("a", normalizer, provider);
        if (result || result.error() != crypto::Error::SizeLimit || provider.calls != 6) {
            return 34;
        }
    }
    normalizer.output = std::unexpected{crypto::Error::ProviderUnavailable};
    const auto failed = names::nameHashNormalizedUtf8("a", normalizer, provider);
    if (failed || failed.error() != crypto::Error::ProviderUnavailable || provider.calls != 6) {
        return 35;
    }
    normalizer.output = std::string{canonical};
    provider.failAt = 7;
    const auto unavailable = names::nameHashNormalizedUtf8(canonical, normalizer, provider);
    return !unavailable && unavailable.error() == crypto::Error::ProviderUnavailable &&
                   provider.calls == 7
               ? 0
               : 36;
}

bool rejects(std::string_view name, crypto::Error error)
{
    Probe provider;
    const auto result = names::nameHash(name, provider);
    return !result && result.error() == error && provider.calls == 0;
}

int run(std::string_view scenario)
{
    if (scenario == "utf8-provider") {
        return utf8Provider();
    }
    if (scenario == "order") {
        Probe provider;
        provider.inspect = true;
        const auto root = names::nameHash("", provider);
        if (!root || *root != core::Hash256{core::Hash256::Bytes{}} || provider.calls != 0) {
            return 1;
        }
        const auto result = names::nameHash("a.eth", provider);
        core::Hash256::Bytes expected{};
        expected.fill(4);
        return result && *result == core::Hash256{expected} && provider.valid && provider.calls == 4
                   ? 0
                   : 2;
    }
    if (scenario == "invalid") {
        for (const auto name :
             {".",
              ".eth",
              "eth.",
              "a..eth",
              "A.eth",
              "a-b.eth",
              "a_b.eth",
              "a b.eth",
              "a/eth",
              "a\r.eth",
              "\xc3\xa9.eth"}) {
            if (!rejects(name, crypto::Error::InvalidInput)) {
                return 3;
            }
        }
        if (!rejects(std::string_view{"a\0.eth", 6}, crypto::Error::InvalidInput) ||
            !rejects(std::string(64, 'a'), crypto::Error::SizeLimit) ||
            !rejects(std::string(256, 'a'), crypto::Error::SizeLimit)) {
            return 4;
        }
        Probe provider;
        const auto address = *core::Address::fromHex("0x0000000000000000000000000000000000000033");
        const auto result = names::reverseNode(address, *core::UInt256::fromDecimal("1"), provider);
        return !result && result.error() == crypto::Error::InvalidInput && provider.calls == 0 ? 0
                                                                                               : 5;
    }
    if (scenario == "limits") {
        Probe provider;
        const std::string label(63, 'a');
        const auto maximum = label + "." + label + "." + label + "." + label;
        if (maximum.size() != names::maximumNameSize || !names::nameHash(maximum, provider) ||
            provider.calls != 8) {
            return 6;
        }
        return rejects(maximum + "a", crypto::Error::SizeLimit) ? 0 : 7;
    }
    if (scenario == "normalization") {
        for (const auto input : {"", "Fixture.Base.ETH", "aBc123", "BASE", "a.b"}) {
            const auto normalized = names::normalizeAsciiName(input);
            if (!normalized) {
                return 11;
            }
            const auto repeated = names::normalizeAsciiName(*normalized);
            Probe provider;
            if (!repeated || *repeated != *normalized || !names::nameHash(*normalized, provider)) {
                return 12;
            }
        }
        const auto example = names::normalizeAsciiName("Fixture.Base.ETH");
        if (!example || *example != "fixture.base.eth" ||
            !rejects("Fixture.Base.ETH", crypto::Error::InvalidInput)) {
            return 13;
        }
        for (unsigned value{}; value <= 255; ++value) {
            const char character = static_cast<char>(value);
            const std::string input(1, character);
            const auto normalized = names::normalizeAsciiName(input);
            const bool upper = value >= 65 && value <= 90;
            const bool lower = value >= 97 && value <= 122;
            const bool digit = value >= 48 && value <= 57;
            if (upper || lower || digit) {
                if (!normalized || normalized->size() != 1 ||
                    normalized->front() != static_cast<char>(upper ? value + 32 : value)) {
                    return 14;
                }
            } else if (normalized || normalized.error() != crypto::Error::InvalidInput) {
                return 15;
            }
        }
        for (const auto input : {"A..B", ".A", "A.", " A", "A ", "xn--abc", "A-B", "A_B"}) {
            const auto rejected = names::normalizeAsciiName(input);
            if (rejected || rejected.error() != crypto::Error::InvalidInput) {
                return 16;
            }
        }
        for (const auto& input : {std::string(64, 'A'), std::string(256, 'A')}) {
            const auto rejected = names::normalizeAsciiName(input);
            if (rejected || rejected.error() != crypto::Error::SizeLimit) {
                return 17;
            }
        }
        const std::string label(63, 'A');
        const auto maximum =
            names::normalizeAsciiName(label + "." + label + "." + label + "." + label);
        return maximum && maximum->size() == names::maximumNameSize ? 0 : 18;
    }
    if (scenario == "extended-ascii") {
        const auto canonical = names::normalizeExtendedAsciiName("__A-B.$XYZ.Base.ETH");
        if (!canonical || *canonical != "__a-b.$xyz.base.eth" ||
            names::normalizeExtendedAsciiName(*canonical) != canonical ||
            !rejects(*canonical, crypto::Error::InvalidInput)) {
            return 19;
        }
        for (const auto input : {"", "___", "---a", "ab-c", "_$a", "abc$123", "-a-"}) {
            const auto normalized = names::normalizeExtendedAsciiName(input);
            Probe provider;
            if (!normalized || *normalized != input ||
                !names::nameHashExtendedAscii(input, provider) ||
                provider.calls != (std::string_view{input}.empty() ? 0 : 2)) {
                return 20;
            }
        }
        for (const auto input :
             {"abc__", "_abc_", "xn--abc", "----", ".a", "a.", "a..b", "a b", "a/b", "\xc3\xa9"}) {
            Probe provider;
            const auto normalized = names::normalizeExtendedAsciiName(input);
            const auto hashed = names::nameHashExtendedAscii(input, provider);
            if (normalized || normalized.error() != crypto::Error::InvalidInput || hashed ||
                hashed.error() != crypto::Error::InvalidInput || provider.calls != 0) {
                return 21;
            }
        }
        for (unsigned value{}; value <= 255; ++value) {
            const std::string input(1, static_cast<char>(value));
            const auto normalized = names::normalizeExtendedAsciiName(input);
            const bool upper = value >= 'A' && value <= 'Z';
            const bool lower = value >= 'a' && value <= 'z';
            const bool digit = value >= '0' && value <= '9';
            if (upper || lower || digit || value == '_' || value == '-' || value == '$') {
                if (!normalized || normalized->size() != 1 ||
                    normalized->front() != static_cast<char>(upper ? value + 32 : value)) {
                    return 22;
                }
            } else if (normalized || normalized.error() != crypto::Error::InvalidInput) {
                return 23;
            }
        }
        Probe provider;
        if (names::nameHashExtendedAscii("A.eth", provider) || provider.calls != 0) {
            return 24;
        }
        const auto oversized = names::normalizeExtendedAsciiName(std::string(64, '_'));
        if (oversized || oversized.error() != crypto::Error::SizeLimit) {
            return 25;
        }
        provider.failAt = 2;
        const auto failure = names::nameHashExtendedAscii("a-b.eth", provider);
        return !failure && failure.error() == crypto::Error::ProviderUnavailable &&
                       provider.calls == 2
                   ? 0
                   : 26;
    }
    if (scenario == "provider") {
        for (std::size_t index{1}; index <= 4; ++index) {
            Probe provider;
            provider.failAt = index;
            const auto result = names::nameHash("a.eth", provider);
            if (result || result.error() != crypto::Error::ProviderUnavailable ||
                provider.calls != index) {
                return 8;
            }
        }
        return 0;
    }
    return 9;
}

}

int main(int argc, char** argv)
{
    return argc == 2 ? run(argv[1]) : 10;
}
