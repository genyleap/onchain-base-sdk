module;

#include <expected>
#include <memory>
#include <span>
#include <utility>

module onchain.evm.transaction.signing;

import onchain.core;
import onchain.crypto;
import onchain.evm.transaction;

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
