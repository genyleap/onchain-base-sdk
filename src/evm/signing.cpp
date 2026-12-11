module;

#include <array>
#include <cstdint>
#include <expected>
#include <memory>
#include <span>
#include <utility>

module onchain.evm.transaction.signing;

import onchain.core;
import onchain.crypto;
import onchain.evm.transaction;
import onchain.encoding.rlp;

namespace onchain::evm::transaction::signing {

PreparedTransaction::PreparedTransaction(std::shared_ptr<const State> state) noexcept
    : m_state{std::move(state)}
{
}

auto PreparedTransaction::capture(
    const core::UInt256& expectedChainId,
    const transaction::Fields& fields,
    const core::Address& expectedSigner,
    const crypto::KeccakProvider& provider) -> std::expected<PreparedTransaction, DigestError>
{
    // Capture metadata before crossing the caller-selected provider boundary.
    const auto chainId = expectedChainId;
    const auto signer = expectedSigner;
    auto bytes = transaction::prepare(chainId, fields);
    if (!bytes) {
        return std::unexpected{DigestError{bytes.error()}};
    }
    const auto hash = provider.digest(std::as_bytes(std::span{*bytes}));
    if (!hash) {
        return std::unexpected{DigestError{hash.error()}};
    }
    return PreparedTransaction{std::make_shared<const State>(State{
        .chainId = chainId,
        .expectedSigner = signer,
        .signingDigest = SigningDigest{.value = *hash},
        .preimage = std::move(*bytes)})};
}

auto PreparedTransaction::chainId() const noexcept -> core::UInt256
{
    return m_state->chainId;
}

auto PreparedTransaction::expectedSigner() const noexcept -> core::Address
{
    return m_state->expectedSigner;
}

auto PreparedTransaction::signingDigest() const noexcept -> SigningDigest
{
    return m_state->signingDigest;
}

auto PreparedTransaction::preimage() const -> transaction::Preimage
{
    return m_state->preimage;
}

auto PreparedTransaction::sameCapture(const PreparedTransaction& other) const noexcept -> bool
{
    return m_state == other.m_state;
}

SimulationEvidence::SimulationEvidence(
    const PreparedTransaction& prepared,
    const BlockObservation& block) noexcept
    : m_prepared{prepared}, m_block{block}
{
}

auto SimulationEvidence::record(
    const PreparedTransaction& prepared,
    const BlockObservation& block,
    SimulationOutcome outcome) noexcept -> std::expected<SimulationEvidence, ApprovalError>
{
    if (prepared.chainId() != block.chainId) {
        return std::unexpected{ApprovalError::ChainMismatch};
    }
    if (outcome != SimulationOutcome::Succeeded) {
        return std::unexpected{ApprovalError::SimulationUnsuccessful};
    }
    return SimulationEvidence{prepared, block};
}

auto SimulationEvidence::prepared() const noexcept -> PreparedTransaction
{
    return m_prepared;
}

auto SimulationEvidence::block() const noexcept -> BlockObservation
{
    return m_block;
}

ApprovedTransaction::ApprovedTransaction(const SimulationEvidence& evidence) noexcept
    : m_evidence{evidence}
{
}

auto ApprovedTransaction::approve(
    const PreparedTransaction& prepared,
    const SimulationEvidence& evidence,
    const BlockObservation& current,
    ApprovalDecision decision) noexcept -> std::expected<ApprovedTransaction, ApprovalError>
{
    if (decision != ApprovalDecision::Approve) {
        return std::unexpected{ApprovalError::NotApproved};
    }
    if (!prepared.sameCapture(evidence.prepared())) {
        return std::unexpected{ApprovalError::SnapshotMismatch};
    }
    const ApprovedTransaction candidate{evidence};
    if (const auto checked = candidate.checkCurrent(current); !checked) {
        return std::unexpected{checked.error()};
    }
    return candidate;
}

auto ApprovedTransaction::prepared() const noexcept -> PreparedTransaction
{
    return m_evidence.prepared();
}

auto ApprovedTransaction::evidence() const noexcept -> SimulationEvidence
{
    return m_evidence;
}

auto ApprovedTransaction::checkCurrent(const BlockObservation& current) const noexcept
    -> std::expected<void, ApprovalError>
{
    const auto approvedBlock = m_evidence.block();
    if (approvedBlock.chainId != current.chainId) {
        return std::unexpected{ApprovalError::ChainMismatch};
    }
    if (approvedBlock != current) {
        return std::unexpected{ApprovalError::BlockChanged};
    }
    return {};
}

VerifiedSignature::VerifiedSignature(
    const ApprovedTransaction& approved,
    const crypto::Signature& signature) noexcept
    : m_approved{approved}, m_signature{signature}
{
}

auto VerifiedSignature::request(
    ApprovedTransaction approved,
    BlockObservation current,
    Signer& signer,
    const crypto::KeccakProvider& keccak,
    const crypto::RecoveryProvider& recovery) -> std::expected<VerifiedSignature, SigningError>
{
    if (const auto checked = approved.checkCurrent(current); !checked) {
        return std::unexpected{SigningError{checked.error()}};
    }
    const auto prepared = approved.prepared();
    const auto preimage = prepared.preimage();
    const auto digest = keccak.digest(std::as_bytes(std::span{preimage}));
    if (!digest) {
        return std::unexpected{SigningError{DigestProviderError{digest.error()}}};
    }
    if (*digest != prepared.signingDigest().value) {
        return std::unexpected{SigningError{SignatureVerificationError::DigestMismatch}};
    }
    const auto signature = signer.sign(approved);
    if (!signature) {
        return std::unexpected{SigningError{signature.error()}};
    }
    const auto address = crypto::recoverAddress(recovery, keccak, *digest, *signature);
    if (!address) {
        return std::unexpected{SigningError{RecoveryProviderError{address.error()}}};
    }
    if (*address != prepared.expectedSigner()) {
        return std::unexpected{SigningError{SignatureVerificationError::SignerMismatch}};
    }
    return VerifiedSignature{approved, *signature};
}

auto VerifiedSignature::approval() const noexcept -> ApprovedTransaction
{
    return m_approved;
}

auto VerifiedSignature::signature() const noexcept -> crypto::Signature
{
    return m_signature;
}

SignedTransaction::SignedTransaction(std::shared_ptr<const State> state) noexcept
    : m_state{std::move(state)}
{
}

auto SignedTransaction::assemble(
    VerifiedSignature verified,
    const crypto::KeccakProvider& keccak) -> std::expected<SignedTransaction, EnvelopeFailure>
{
    namespace rlp = onchain::encoding::rlp;

    const auto prepared = verified.approval().prepared();
    const auto preimage = prepared.preimage();
    if (preimage.size() < 2 || preimage.front() != 0x02) {
        return std::unexpected{EnvelopeFailure{EnvelopeError::InvalidPreimage}};
    }
    auto items = rlp::decodeList(std::span{preimage}.subspan(1));
    if (!items || items->size() != 9) {
        return std::unexpected{EnvelopeFailure{EnvelopeError::InvalidPreimage}};
    }
    const auto nonceBytes = rlp::decodeUnsigned((*items)[1]);
    if (!nonceBytes || nonceBytes->size() > 8) {
        return std::unexpected{EnvelopeFailure{EnvelopeError::InvalidPreimage}};
    }
    std::uint64_t nonce{};
    for (const auto byte : *nonceBytes) {
        nonce = (nonce << 8U) | byte;
    }

    const auto digest = keccak.digest(std::as_bytes(std::span{preimage}));
    if (!digest) {
        return std::unexpected{EnvelopeFailure{DigestProviderError{digest.error()}}};
    }
    if (*digest != prepared.signingDigest().value) {
        return std::unexpected{EnvelopeFailure{EnvelopeError::DigestMismatch}};
    }

    const auto signature = verified.signature();
    const auto compact = signature.bytes();
    const std::array parity{signature.parity()};
    const auto scalars = std::span{compact};
    std::array suffix{
        rlp::encodeUnsigned(parity),
        rlp::encodeUnsigned(scalars.first<32>()),
        rlp::encodeUnsigned(scalars.last<32>())};
    items->reserve(12);
    for (auto& item : suffix) {
        if (!item) {
            return std::unexpected{EnvelopeFailure{EnvelopeError::EncodingFailure}};
        }
        items->push_back(std::move(*item));
    }
    const auto list = rlp::encodeList(*items);
    if (!list) {
        return std::unexpected{EnvelopeFailure{EnvelopeError::EncodingFailure}};
    }
    SignedWire wire;
    wire.reserve(list->size() + 1);
    wire.push_back(0x02);
    wire.insert(wire.end(), list->begin(), list->end());
    const auto hash = keccak.digest(std::as_bytes(std::span{wire}));
    if (!hash) {
        return std::unexpected{EnvelopeFailure{EnvelopeHashError{hash.error()}}};
    }
    return SignedTransaction{std::make_shared<const State>(State{
        .verified = verified,
        .nonce = nonce,
        .hash = TransactionHash{.value = *hash},
        .wire = std::move(wire)})};
}

auto SignedTransaction::verifiedSignature() const noexcept -> VerifiedSignature
{
    return m_state->verified;
}

auto SignedTransaction::nonce() const noexcept -> std::uint64_t
{
    return m_state->nonce;
}

auto SignedTransaction::hash() const noexcept -> TransactionHash
{
    return m_state->hash;
}

auto SignedTransaction::wire() const -> SignedWire
{
    return m_state->wire;
}

auto deriveSigningDigest(
    const core::UInt256& expectedChainId,
    const transaction::Fields& fields,
    const crypto::KeccakProvider& provider) -> std::expected<SigningDigest, DigestError>
{
    const auto preimage = transaction::prepare(expectedChainId, fields);
    if (!preimage) {
        return std::unexpected{DigestError{preimage.error()}};
    }
    const auto hash = provider.digest(std::as_bytes(std::span{*preimage}));
    if (!hash) {
        return std::unexpected{DigestError{hash.error()}};
    }
    return SigningDigest{.value = *hash};
}

}
