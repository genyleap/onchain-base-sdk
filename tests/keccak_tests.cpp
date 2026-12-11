#include <array>
#include <cstddef>
#include <expected>
#include <span>
#include <string>
#include <string_view>
#include <vector>

import onchain.core;
import onchain.crypto;
import onchain.crypto.keccak;
import onchain.evm.transaction;
import onchain.evm.transaction.signing;

namespace {

namespace crypto = onchain::crypto;

using onchain::core::Hash256;

bool matches(
    const crypto::EthashKeccak& provider,
    std::span<const std::byte> input,
    std::string_view expectedHex)
{
    const auto expected = Hash256::fromHex(expectedHex);
    const auto actual = provider.digest(input);
    return expected && actual && *expected == *actual;
}

}

int main()
{
    const crypto::EthashKeccak provider{};
    constexpr std::string_view abc{"abc"};
    constexpr std::string_view transfer{"transfer(address,uint256)"};
    if (!matches(
            provider, {}, "0xc5d2460186f7233c927e7db2dcc703c0e500b653ca82273b7bfad8045d85a470") ||
        !matches(
            provider,
            std::as_bytes(std::span{abc}),
            "0x4e03657aea45a94fc7d47ba826c8d667c0d1e6e33a64a036ec44f58fa12d6c45") ||
        !matches(
            provider,
            std::as_bytes(std::span{transfer}),
            "0xa9059cbb2ab09eb219583f4a59a5d0623ade346d962bcd4e46b11da047c9049b")) {
        return 1;
    }
    // Independent numeric-pattern multiblock vector from noir-lang/keccak256 tests.nr.
    std::string longText{"123456789"};
    for (int index{1}; index < 14; ++index) {
        longText += " 123456789";
    }
    if (longText.size() != 139 ||
        !matches(
            provider,
            std::as_bytes(std::span{longText}),
            "0x1dcaebdfd9d624671c1816da0d8aeba875712c0c89e02502e8b65e160555e440")) {
        return 2;
    }
    const std::array unaligned{std::byte{0}, std::byte{0xbd}};
    if (!matches(
            provider,
            std::span{unaligned}.subspan(1),
            "0x5a502f9fca467b266d5b7833651937e805270ca3f3af1c0dd2462dca4b3b1abf")) {
        return 3;
    }
    const auto selector = crypto::deriveFunctionSelector(provider, transfer);
    if (!selector || *selector != crypto::Selector{0xa9, 0x05, 0x9c, 0xbb}) {
        return 4;
    }

    namespace tx = onchain::evm::transaction;
    const auto chain = onchain::core::UInt256::fromQuantity("0x1");
    const auto expectedDigest =
        Hash256::fromHex("0xd1105519f56c57e63dd7f0bf743feda38357b3649d76c82251687a1bd71ecd12");
    if (!chain || !expectedDigest) {
        return 7;
    }
    const tx::Fields fields{.chainId = *chain, .gasLimit = 1};
    const auto signing = tx::signing::deriveSigningDigest(*chain, fields, provider);
    if (!signing || signing->value != *expectedDigest) {
        return 8;
    }

    std::vector<std::byte> bounded(crypto::maximumKeccakInputSize, std::byte{0});
    if (!provider.digest(bounded)) {
        return 5;
    }
    bounded.push_back(std::byte{0});
    const auto oversized = provider.digest(bounded);
    return !oversized && oversized.error() == crypto::Error::SizeLimit ? 0 : 6;
}
