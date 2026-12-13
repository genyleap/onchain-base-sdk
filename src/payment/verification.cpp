module;

#include <array>
#include <expected>
#include <variant>

module onchain.payment.x402.verification;

import onchain.core;
import onchain.crypto;
import onchain.payment.x402.authorization;
import onchain.payment.x402.digest;
import onchain.payment.x402.approval;

namespace onchain::payment::x402::verification {

VerifiedAuthorization::VerifiedAuthorization(
    const approval::ApprovedAuthorization& approved, crypto::Signature signature)
    : m_approved(approved), m_signature(signature)
{
}

auto VerifiedAuthorization::verify(
    const approval::ApprovedAuthorization& approved,
    const approval::Observation& current, const approval::Policy& policy,
    crypto::Signature signature, const crypto::KeccakProvider& keccak,
    const crypto::RecoveryProvider& recovery)
    -> std::expected<VerifiedAuthorization, Failure>
{
    const auto snapshot = approved;
    if (const auto checked = snapshot.checkCurrent(current, policy); !checked) {
        return std::unexpected{Failure{checked.error()}};
    }
    const auto review = snapshot.review();
    const auto prepared = review.prepared();
    const auto expected = review.hashes();
    const auto hashes = digest::derive(prepared, keccak);
    if (!hashes) {
        return std::unexpected{Failure{hashes.error()}};
    }
    if (hashes->domainSeparator != expected.domainSeparator ||
        hashes->structHash != expected.structHash || hashes->value != expected.value) {
        return std::unexpected{Failure{Error::DigestMismatch}};
    }
    const auto payer = crypto::recoverAddress(recovery, keccak, hashes->value, signature);
    if (!payer) {
        return std::unexpected{Failure{payer.error()}};
    }
    if (*payer != prepared.fields().payer) {
        return std::unexpected{Failure{Error::PayerMismatch}};
    }
    return VerifiedAuthorization{snapshot, signature};
}

auto VerifiedAuthorization::approved() const -> approval::ApprovedAuthorization
{
    return m_approved;
}

auto VerifiedAuthorization::signature() const noexcept -> crypto::Signature
{
    return m_signature;
}

}
