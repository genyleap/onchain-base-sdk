#include <array>
#include <expected>
#include <string>
#include <string_view>
#include <variant>

import onchain.core;
import onchain.crypto;
import onchain.payment.x402;
import onchain.payment.x402.authorization;
import onchain.payment.x402.digest;
import onchain.payment.x402.approval;
import onchain.crypto.keccak;

namespace {

namespace core = onchain::core;
namespace crypto = onchain::crypto;
namespace x402 = onchain::payment::x402;
namespace auth = x402::authorization;
namespace digest = x402::digest;
namespace approval = x402::approval;

auto policy() -> approval::Policy
{
    const x402::Policy requirement{.chainId = *core::UInt256::fromDecimal("84532"),
        .asset = *core::Address::fromHex("0x0000000000000000000000000000000000000011"),
        .recipient = *core::Address::fromHex("0x0000000000000000000000000000000000000022"),
        .maximumAmount = *core::UInt256::fromDecimal("10000"),
        .maximumTimeoutSeconds = 60,
        .resource = "https://example.invalid/test",
        .domainName = "Fixture Token",
        .domainVersion = "1"};
    const auto payer = *core::Address::fromHex("0x0000000000000000000000000000000000000033");
    return {.authorization = {.requirement = requirement,
                .expectedPayer = payer,
                .nowUnixSeconds = 1000,
                .maximumBackdateSeconds = 30},
        .maximumObservationAgeSeconds = 10};
}

auto prepared(const approval::Policy& constraints) -> std::expected<auth::PreparedAuthorization, auth::Failure>
{
    const auto& requirement = constraints.authorization.requirement;
    return auth::PreparedAuthorization::capture({.chainId = requirement.chainId,
                                                    .asset = requirement.asset,
                                                    .recipient = requirement.recipient,
                                                    .amount = requirement.maximumAmount,
                                                    .maxTimeoutSeconds = requirement.maximumTimeoutSeconds,
                                                    .resource = std::string{requirement.resource},
                                                    .domainName = std::string{requirement.domainName},
                                                    .domainVersion = std::string{requirement.domainVersion}},
        {.payer = constraints.authorization.expectedPayer,
            .nonce =
                *core::Hash256::fromHex("0x0000000000000000000000000000000000000000000000000000000000000001"),
            .validAfter = 970,
            .validBefore = 1060},
        constraints.authorization);
}

int digestVector()
{
    // Synthetic fixture independently calculated using a standalone Keccak-f
    // reference checked against the empty/abc and ERC-3009 type-hash vectors.
    const auto input = prepared(policy());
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
               ? 0
               : 2;
}

int approvalVector()
{
    auto constraints = policy();
    const auto input = prepared(constraints);
    if (!input) {
        return 3;
    }
    const auto requirement = input->requirement();
    const auto fields = input->fields();
    const approval::Observation observed{.chainId = requirement.chainId,
        .blockNumber = 42,
        .blockHash =
            *core::Hash256::fromHex("0x0000000000000000000000000000000000000000000000000000000000000002"),
        .blockUnixSeconds = 998,
        .asset = requirement.asset,
        .payer = fields.payer,
        .nonce = fields.nonce,
        .domainSeparator =
            *core::Hash256::fromHex("0xbaad5974b639d841acde14362d8fc69838e59541debe3d6c10f3191198fe3098"),
        .nonceState = approval::NonceState::Unused};
    const crypto::EthashKeccak provider{};
    const auto review = approval::Review::capture(*input, observed, constraints, provider);
    if (!review || review->hashes().domainSeparator != observed.domainSeparator ||
        review->hashes().value.toHex() !=
            "0xe5ffe7fa2a861049f136a1deeb04a41dda71e62fe29dbf8430d9f1840cc6b6e6") {
        return 4;
    }
    const auto approved =
        approval::ApprovedAuthorization::approve(*review, observed, constraints, approval::Decision::Approve);
    if (!approved || !approved->checkCurrent(observed, constraints)) {
        return 5;
    }

    // EIP-3009 does not sign the resource. Equal digests must not make
    // distinct application intents interchangeable at the approval boundary.
    auto otherPolicy = constraints;
    otherPolicy.authorization.requirement.resource = "https://example.invalid/other";
    const auto other = prepared(otherPolicy);
    if (!other) {
        return 6;
    }
    const auto otherReview = approval::Review::capture(*other, observed, otherPolicy, provider);
    if (!otherReview || otherReview->hashes().value != review->hashes().value ||
        otherReview->prepared().requirement().resource == review->prepared().requirement().resource) {
        return 7;
    }
    const auto resourceMismatch = approved->checkCurrent(observed, otherPolicy);
    if (resourceMismatch ||
        resourceMismatch.error() != approval::Failure{auth::Failure{x402::Error::ResourceMismatch}}) {
        return 8;
    }

    auto changed = observed;
    changed.domainSeparator = observed.blockHash;
    const auto invalid = approval::Review::capture(*input, changed, constraints, provider);
    if (invalid || invalid.error() != approval::Failure{approval::Error::DomainMismatch}) {
        return 9;
    }
    changed = observed;
    changed.nonceState = approval::NonceState::Used;
    const auto consumed = approved->checkCurrent(changed, constraints);
    if (consumed || consumed.error() != approval::Failure{approval::Error::ObservationChanged}) {
        return 10;
    }
    constraints.authorization.nowUnixSeconds = 1001;
    const auto backdated = approved->checkCurrent(observed, constraints);
    return !backdated &&
                   backdated.error() == approval::Failure{auth::Failure{auth::Error::BackdateExceedsLimit}}
               ? 0
               : 11;
}

}

int main(int argc, char** argv)
{
    if (argc == 1) {
        return digestVector();
    }
    if (argc == 2 && std::string_view{argv[1]} == "approval") {
        return approvalVector();
    }
    return 2;
}
