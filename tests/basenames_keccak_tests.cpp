#include <expected>
#include <string>
#include <string_view>

import onchain.core;
import onchain.crypto;
import onchain.crypto.keccak;
import onchain.identity.basenames;

namespace {

namespace names = onchain::identity::basenames;

namespace core = onchain::core;

namespace crypto = onchain::crypto;

/** @brief Frozen byte fixtures only; not a production ENSIP-15 normalizer. */
class FixtureNormalizer final : public names::NameNormalizer {
public:
    auto normalize(std::string_view name) const
        -> std::expected<std::string, crypto::Error> override
    {
        if (name == "\xc3\xa9.base.eth" || name == "\xe7\x8c\xab.base.eth" ||
            name == "\xf0\x9f\x98\x80.base.eth") {
            return std::string{name};
        }
        return std::unexpected{crypto::Error::InvalidInput};
    }
};

int run(int argc, char** argv)
{
    const crypto::EthashKeccak provider;
    if (argc == 4 && std::string_view{argv[1]} == "hash") {
        const auto expected = core::Hash256::fromHex(argv[3]);
        const auto actual = names::nameHash(argv[2], provider);
        const auto extended = names::nameHashExtendedAscii(argv[2], provider);
        return expected && actual && extended && *expected == *actual && *actual == *extended ? 0
                                                                                              : 1;
    }
    if (argc == 4 && std::string_view{argv[1]} == "extended") {
        const auto expected = core::Hash256::fromHex(argv[3]);
        const auto strict = names::nameHash(argv[2], provider);
        const auto actual = names::nameHashExtendedAscii(argv[2], provider);
        return expected && actual && *expected == *actual && !strict &&
                       strict.error() == crypto::Error::InvalidInput
                   ? 0
                   : 5;
    }
    if (argc == 4 && std::string_view{argv[1]} == "utf8") {
        const FixtureNormalizer normalizer;
        const auto expected = core::Hash256::fromHex(argv[3]);
        const auto actual = names::nameHashNormalizedUtf8(argv[2], normalizer, provider);
        const auto strict = names::nameHash(argv[2], provider);
        const auto extended = names::nameHashExtendedAscii(argv[2], provider);
        return expected && actual && *expected == *actual && !strict && !extended ? 0 : 6;
    }
    if (argc == 5 && std::string_view{argv[1]} == "reverse") {
        const auto account = core::Address::fromHex(argv[2]);
        const auto chain = core::UInt256::fromDecimal(argv[3]);
        const auto expected = core::Hash256::fromHex(argv[4]);
        if (!account || !chain || !expected) {
            return 2;
        }
        const auto actual = names::reverseNode(*account, *chain, provider);
        return actual && *actual == *expected ? 0 : 3;
    }
    return 4;
}

}

int main(int argc, char** argv)
{
    return run(argc, argv);
}
