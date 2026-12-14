#include <expected>
#include <string>
#include <string_view>

import onchain.core;
import onchain.crypto;
import onchain.crypto.keccak;
import onchain.identity.basenames;
import onchain.identity.basenames.ensip15;

namespace {

namespace names = onchain::identity::basenames;

namespace core = onchain::core;

namespace crypto = onchain::crypto;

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
        const names::ensip15::NativeEnsNormalizer normalizer;
        const auto expected = core::Hash256::fromHex(argv[3]);
        const auto actual = names::nameHashNormalizedUtf8(argv[2], normalizer, provider);
        const auto strict = names::nameHash(argv[2], provider);
        const auto extended = names::nameHashExtendedAscii(argv[2], provider);
        return expected && actual && *expected == *actual && !strict && !extended ? 0 : 6;
    }
    if (argc == 5 && std::string_view{argv[1]} == "normalize-hash") {
        const names::ensip15::NativeEnsNormalizer normalizer;
        const auto expected = core::Hash256::fromHex(argv[4]);
        const auto normalized = names::normalizeUtf8Name(argv[2], normalizer);
        const auto noncanonical = names::nameHashNormalizedUtf8(argv[2], normalizer, provider);
        if (!expected || !normalized || *normalized != argv[3] || noncanonical ||
            noncanonical.error() != crypto::Error::InvalidInput) {
            return 7;
        }
        const auto actual = names::nameHashNormalizedUtf8(*normalized, normalizer, provider);
        return actual && *actual == *expected ? 0 : 8;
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
