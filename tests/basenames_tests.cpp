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

bool rejects(std::string_view name, crypto::Error error)
{
    Probe provider;
    const auto result = names::nameHash(name, provider);
    return !result && result.error() == error && provider.calls == 0;
}

int run(std::string_view scenario)
{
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
