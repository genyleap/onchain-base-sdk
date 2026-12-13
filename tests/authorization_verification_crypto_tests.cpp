#include <array>
#include <cstdint>
#include <expected>
#include <string>
#include <string_view>
#include <variant>

import onchain.core;
import onchain.crypto;
import onchain.crypto.keccak;
import onchain.crypto.secp256k1;
import onchain.payment.x402;
import onchain.payment.x402.authorization;
import onchain.payment.x402.digest;
import onchain.payment.x402.approval;
import onchain.payment.x402.verification;

namespace {

namespace core = onchain::core;
namespace crypto = onchain::crypto;
namespace x402 = onchain::payment::x402;
namespace auth = x402::authorization;
namespace approval = x402::approval;
namespace verification = x402::verification;

// Public synthetic fixture: independently calculated EIP-712 digest and
// disposable offline ECDSA test signature. Expired Unix time, fictional token
// and recipient. No private key retained, signer invoked, or network access.
constexpr crypto::Signature::Bytes compact{
    0xd6, 0xe2, 0x5b, 0x5a, 0x43, 0x76, 0x7b, 0x3a,
    0x10, 0xe3, 0x51, 0x74, 0x85, 0x7d, 0x1e, 0x14,
    0x8d, 0xf2, 0xeb, 0xa4, 0x02, 0xbc, 0x58, 0x0b,
    0xa1, 0x47, 0x02, 0xc6, 0x1f, 0xbe, 0xea, 0x55,
    0x09, 0xa0, 0x8b, 0x2e, 0xd3, 0x1f, 0x95, 0x85,
    0xf8, 0x26, 0x9b, 0x09, 0xe0, 0x1d, 0x93, 0x41,
    0x68, 0x75, 0x6e, 0xc6, 0x6b, 0xb8, 0xaa, 0xb4,
    0xf5, 0xb6, 0x70, 0x4e, 0x45, 0x22, 0x43, 0xa9};

auto policy() -> approval::Policy
{
    return {.authorization = {
        .requirement = {
            .chainId = *core::UInt256::fromDecimal("84532"),
            .asset = *core::Address::fromHex("0x0000000000000000000000000000000000000011"),
            .recipient = *core::Address::fromHex("0x0000000000000000000000000000000000000022"),
            .maximumAmount = *core::UInt256::fromDecimal("10000"),
            .maximumTimeoutSeconds = 60,
            .resource = "https://example.invalid/test",
            .domainName = "Fixture Token",
            .domainVersion = "1"},
        .expectedPayer = *core::Address::fromHex("0xc681fe3625bd62461e1140977ef9e0030920af1a"),
        .nowUnixSeconds = 1000,
        .maximumBackdateSeconds = 40},
        .maximumObservationAgeSeconds = 10};
}

auto observation(const approval::Policy& constraints) -> approval::Observation
{
    return {
        .chainId = constraints.authorization.requirement.chainId,
        .blockNumber = 42,
        .blockHash = *core::Hash256::fromHex(
            "0x0000000000000000000000000000000000000000000000000000000000000002"),
        .blockUnixSeconds = 998,
        .asset = constraints.authorization.requirement.asset,
        .payer = constraints.authorization.expectedPayer,
        .nonce = *core::Hash256::fromHex(
            "0x0000000000000000000000000000000000000000000000000000000000000001"),
        .domainSeparator = *core::Hash256::fromHex(
            "0xbaad5974b639d841acde14362d8fc69838e59541debe3d6c10f3191198fe3098"),
        .nonceState = approval::NonceState::Unused};
}

auto reviewed(const approval::Policy& constraints, const approval::Observation& observed,
              const crypto::KeccakProvider& keccak, const core::UInt256& amount)
    -> std::expected<approval::Review, approval::Failure>
{
    const auto& r = constraints.authorization.requirement;
    const auto prepared = auth::PreparedAuthorization::capture({
        .chainId = r.chainId, .asset = r.asset, .recipient = r.recipient,
        .amount = amount, .maxTimeoutSeconds = r.maximumTimeoutSeconds,
        .resource = std::string{r.resource}, .domainName = std::string{r.domainName},
        .domainVersion = std::string{r.domainVersion}}, {
        .payer = constraints.authorization.expectedPayer, .nonce = observed.nonce,
        .validAfter = 970, .validBefore = 1060}, constraints.authorization);
    if (!prepared) {
        return std::unexpected{approval::Failure{prepared.error()}};
    }
    return approval::Review::capture(*prepared, observed, constraints, keccak);
}

int run(std::string_view scenario)
{
    const crypto::EthashKeccak keccak{};
    const crypto::Secp256k1Recovery recovery{};
    const auto constraints = policy();
    const auto observed = observation(constraints);
    const auto review = reviewed(constraints, observed, keccak, constraints.authorization.requirement.maximumAmount);
    if (!review ||
        review->hashes().domainSeparator != observed.domainSeparator ||
        review->hashes().structHash.toHex() !=
            "0x8aff5098bd3bb9f04f538d228357962fba5e34e2302cf3c3513c44ddd689c44e" ||
        review->hashes().value.toHex() !=
            "0x93be9b89d1de8b320e64cb9a40318991f0f6c18daf139586820f739305e6ab4d") {
        return 1;
    }
    const auto approved = approval::ApprovedAuthorization::approve(
        *review, observed, constraints, approval::Decision::Approve);
    const auto signature = crypto::Signature::fromCompact(compact, 0);
    if (!approved || !signature) {
        return 2;
    }
    const auto verified = verification::VerifiedAuthorization::verify(
        *approved, observed, constraints, *signature, keccak, recovery);
    if (!verified || verified->signature() != *signature ||
        verified->approved().review().hashes().value != review->hashes().value ||
        verified->approved().review().prepared().requirement().resource !=
            constraints.authorization.requirement.resource) {
        return 3;
    }
    if (scenario == "valid") {
        return 0;
    }
    if (scenario == "signature") {
        const auto otherParity = crypto::Signature::fromCompact(compact, 1);
        if (!otherParity) {
            return 4;
        }
        const auto wrong = verification::VerifiedAuthorization::verify(
            *approved, observed, constraints, *otherParity, keccak, recovery);
        if (wrong || wrong.error() != verification::Failure{verification::Error::PayerMismatch}) {
            return 5;
        }
        const auto other = reviewed(constraints, observed, keccak, *core::UInt256::fromDecimal("9999"));
        if (!other || other->hashes().value == review->hashes().value) {
            return 6;
        }
        const auto otherApproval = approval::ApprovedAuthorization::approve(
            *other, observed, constraints, approval::Decision::Approve);
        if (!otherApproval) {
            return 7;
        }
        const auto wrongAmount = verification::VerifiedAuthorization::verify(
            *otherApproval, observed, constraints, *signature, keccak, recovery);
        return !wrongAmount && wrongAmount.error() ==
            verification::Failure{verification::Error::PayerMismatch} ? 0 : 8;
    }
    if (scenario == "policy") {
        auto otherPolicy = constraints;
        otherPolicy.authorization.requirement.resource = "https://example.invalid/other";
        const auto wrongResource = verification::VerifiedAuthorization::verify(
            *approved, observed, otherPolicy, *signature, keccak, recovery);
        if (wrongResource || wrongResource.error() != verification::Failure{
                approval::Failure{auth::Failure{x402::Error::ResourceMismatch}}}) {
            return 9;
        }
        auto changed = observed;
        changed.nonceState = approval::NonceState::Used;
        const auto consumed = verification::VerifiedAuthorization::verify(
            *approved, changed, constraints, *signature, keccak, recovery);
        if (consumed || consumed.error() != verification::Failure{
                approval::Failure{approval::Error::ObservationChanged}}) {
            return 10;
        }
        otherPolicy = constraints;
        otherPolicy.authorization.nowUnixSeconds = 1009;
        const auto stale = verification::VerifiedAuthorization::verify(
            *approved, observed, otherPolicy, *signature, keccak, recovery);
        return !stale && stale.error() == verification::Failure{
            approval::Failure{approval::Error::StaleObservation}} ? 0 : 11;
    }
    return 12;
}

}

int main(int argc, char** argv)
{
    return argc == 2 ? run(argv[1]) : 2;
}
