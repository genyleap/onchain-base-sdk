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

#include "support/x402_crypto_fixture.hpp"

int run(std::string_view scenario)
{
    const crypto::EthashKeccak keccak{};
    const crypto::Secp256k1Recovery recovery{};
    const auto constraints = policy();
    const auto observed = observation(constraints);
    const auto review =
        reviewed(constraints, observed, keccak, constraints.authorization.requirement.maximumAmount);
    if (!review || review->hashes().domainSeparator != observed.domainSeparator ||
        review->hashes().structHash.toHex() !=
            "0x8aff5098bd3bb9f04f538d228357962fba5e34e2302cf3c3513c44ddd689c44e" ||
        review->hashes().value.toHex() !=
            "0x93be9b89d1de8b320e64cb9a40318991f0f6c18daf139586820f739305e6ab4d") {
        return 1;
    }
    const auto approved =
        approval::ApprovedAuthorization::approve(*review, observed, constraints, approval::Decision::Approve);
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
        return !wrongAmount &&
                       wrongAmount.error() == verification::Failure{verification::Error::PayerMismatch}
                   ? 0
                   : 8;
    }
    if (scenario == "policy") {
        auto otherPolicy = constraints;
        otherPolicy.authorization.requirement.resource = "https://example.invalid/other";
        const auto wrongResource = verification::VerifiedAuthorization::verify(
            *approved, observed, otherPolicy, *signature, keccak, recovery);
        if (wrongResource || wrongResource.error() != verification::Failure{approval::Failure{
                                                          auth::Failure{x402::Error::ResourceMismatch}}}) {
            return 9;
        }
        auto changed = observed;
        changed.nonceState = approval::NonceState::Used;
        const auto consumed = verification::VerifiedAuthorization::verify(
            *approved, changed, constraints, *signature, keccak, recovery);
        if (consumed || consumed.error() !=
                            verification::Failure{approval::Failure{approval::Error::ObservationChanged}}) {
            return 10;
        }
        otherPolicy = constraints;
        otherPolicy.authorization.nowUnixSeconds = 1009;
        const auto stale = verification::VerifiedAuthorization::verify(
            *approved, observed, otherPolicy, *signature, keccak, recovery);
        return !stale && stale.error() ==
                             verification::Failure{approval::Failure{approval::Error::StaleObservation}}
                   ? 0
                   : 11;
    }
    return 12;
}

}

int main(int argc, char** argv)
{
    return argc == 2 ? run(argv[1]) : 2;
}
