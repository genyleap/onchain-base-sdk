#include <array>
#include <expected>
#include <string>

import onchain.core;
import onchain.crypto;
import onchain.payment.x402;
import onchain.payment.x402.authorization;
import onchain.payment.x402.digest;
import onchain.crypto.keccak;

namespace {

namespace core = onchain::core;
namespace crypto = onchain::crypto;
namespace x402 = onchain::payment::x402;
namespace auth = x402::authorization;
namespace digest = x402::digest;

auto prepared() -> std::expected<auth::PreparedAuthorization, auth::Failure>
{
    const x402::Policy policy{
        .chainId = *core::UInt256::fromDecimal("84532"),
        .asset = *core::Address::fromHex("0x0000000000000000000000000000000000000011"),
        .recipient = *core::Address::fromHex("0x0000000000000000000000000000000000000022"),
        .maximumAmount = *core::UInt256::fromDecimal("10000"),
        .maximumTimeoutSeconds = 60,
        .resource = "https://example.invalid/test",
        .domainName = "Fixture Token",
        .domainVersion = "1"};
    const auto payer = *core::Address::fromHex("0x0000000000000000000000000000000000000033");
    return auth::PreparedAuthorization::capture({
        .chainId = policy.chainId, .asset = policy.asset, .recipient = policy.recipient,
        .amount = policy.maximumAmount, .maxTimeoutSeconds = policy.maximumTimeoutSeconds,
        .resource = std::string{policy.resource}, .domainName = std::string{policy.domainName},
        .domainVersion = std::string{policy.domainVersion}}, {
        .payer = payer,
        .nonce = *core::Hash256::fromHex(
            "0x0000000000000000000000000000000000000000000000000000000000000001"),
        .validAfter = 970, .validBefore = 1060}, {
        .requirement = policy, .expectedPayer = payer, .nowUnixSeconds = 1000,
        .maximumBackdateSeconds = 30});
}

}

int main()
{
    // Synthetic fixture independently calculated using a standalone Keccak-f
    // reference checked against the empty/abc and ERC-3009 type-hash vectors.
    const auto input = prepared();
    if (!input) {
        return 1;
    }
    const crypto::EthashKeccak provider{};
    const auto result = digest::derive(*input, provider);
    return result &&
                   result->domainSeparator.toHex() ==
                       "0xbaad5974b639d841acde14362d8fc69838e59541debe3d6c10f3191198fe3098" &&
                   result->structHash.toHex() ==
                       "0xd1aa068b90fad5bd0c9ffdc369af00affac561d4ea17fa7ad4c955dd4060153e" &&
                   result->value.toHex() ==
                       "0xe5ffe7fa2a861049f136a1deeb04a41dda71e62fe29dbf8430d9f1840cc6b6e6"
               ? 0 : 2;
}
