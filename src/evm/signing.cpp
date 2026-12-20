module;

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <memory>
#include <ranges>
#include <span>
#include <utility>
#include <variant>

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

std::expected<PreparedTransaction, DigestError> PreparedTransaction::capture(
    const core::UInt256& expectedChainId, const transaction::Fields& fields,
    const core::Address& expectedSigner, const crypto::KeccakProvider& provider)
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
    return PreparedTransaction{std::make_shared<const State>(State{.chainId = chainId,
        .expectedSigner = signer,
        .signingDigest = SigningDigest{.value = *hash},
        .preimage = std::move(*bytes)})};
}

core::UInt256 PreparedTransaction::chainId() const noexcept
{
    return m_state->chainId;
}

core::Address PreparedTransaction::expectedSigner() const noexcept
{
    return m_state->expectedSigner;
}

SigningDigest PreparedTransaction::signingDigest() const noexcept
{
    return m_state->signingDigest;
}

transaction::Preimage PreparedTransaction::preimage() const
{
    return m_state->preimage;
}

bool PreparedTransaction::sameCapture(const PreparedTransaction& other) const noexcept
{
    return m_state == other.m_state;
}

SimulationEvidence::SimulationEvidence(
    const PreparedTransaction& prepared, const BlockObservation& block) noexcept
    : m_prepared{prepared}, m_block{block}
{
}

std::expected<SimulationEvidence, ApprovalError> SimulationEvidence::record(
    const PreparedTransaction& prepared, const BlockObservation& block, SimulationOutcome outcome) noexcept
{
    if (prepared.chainId() != block.chainId) {
        return std::unexpected{ApprovalError::ChainMismatch};
    }
    if (outcome != SimulationOutcome::Succeeded) {
        return std::unexpected{ApprovalError::SimulationUnsuccessful};
    }
    return SimulationEvidence{prepared, block};
}

PreparedTransaction SimulationEvidence::prepared() const noexcept
{
    return m_prepared;
}

BlockObservation SimulationEvidence::block() const noexcept
{
    return m_block;
}

ApprovedTransaction::ApprovedTransaction(const SimulationEvidence& evidence) noexcept : m_evidence{evidence}
{
}

std::expected<ApprovedTransaction, ApprovalError> ApprovedTransaction::approve(
    const PreparedTransaction& prepared, const SimulationEvidence& evidence, const BlockObservation& current,
    ApprovalDecision decision) noexcept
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

PreparedTransaction ApprovedTransaction::prepared() const noexcept
{
    return m_evidence.prepared();
}

SimulationEvidence ApprovedTransaction::evidence() const noexcept
{
    return m_evidence;
}

std::expected<void, ApprovalError> ApprovedTransaction::checkCurrent(
    const BlockObservation& current) const noexcept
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
    const ApprovedTransaction& approved, const crypto::Signature& signature) noexcept
    : m_approved{approved}, m_signature{signature}
{
}

std::expected<VerifiedSignature, SigningError> VerifiedSignature::request(ApprovedTransaction approved,
    BlockObservation current, Signer& signer, const crypto::KeccakProvider& keccak,
    const crypto::RecoveryProvider& recovery)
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

ApprovedTransaction VerifiedSignature::approval() const noexcept
{
    return m_approved;
}

crypto::Signature VerifiedSignature::signature() const noexcept
{
    return m_signature;
}

namespace {

SignerRequest makeRequest(const ApprovedTransaction& approved)
{
    const auto prepared = approved.prepared();
    return {.preimage = prepared.preimage(),
        .digest = prepared.signingDigest(),
        .sender = prepared.expectedSigner(),
        .block = approved.evidence().block()};
}

std::expected<crypto::Signature, SignerError> decodeReply(const SignerReply& reply)
{
    if (reply.compact.size() != crypto::Signature::Bytes{}.size() ||
        (reply.parity != 0 && reply.parity != 1)) {
        return std::unexpected{SignerError::Failed};
    }
    const auto signature =
        crypto::Signature::fromCompact(reply.compact, static_cast<std::uint8_t>(reply.parity));
    if (!signature) {
        return std::unexpected{SignerError::Failed};
    }
    return *signature;
}

// This adapter only returns a previously received signature; no external action.
class ReceivedSigner final : public Signer {
public:
    explicit ReceivedSigner(crypto::Signature signature) noexcept : m_signature{signature}
    {
    }

    std::expected<crypto::Signature, SignerError> sign(const ApprovedTransaction&) override
    {
        return m_signature;
    }

private:
    crypto::Signature m_signature;
};

}

CallbackSigner::CallbackSigner(SignerCallback callback) : m_callback{std::move(callback)}
{
}

std::expected<crypto::Signature, SignerError> CallbackSigner::sign(const ApprovedTransaction& approved)
{
    if (!m_callback) {
        return std::unexpected{SignerError::Unavailable};
    }
    const auto response = m_callback(makeRequest(approved));
    if (!response) {
        return std::unexpected{response.error()};
    }
    return decodeReply(*response);
}

AsyncSession::AsyncSession(ApprovedTransaction approved, AttemptId id) noexcept
    : m_approved{approved}, m_id{id}
{
}

std::expected<AsyncRequest, AsyncFailure> AsyncSession::begin(
    BlockObservation current, const crypto::KeccakProvider& keccak)
{
    if (m_phase != AsyncPhase::Ready) {
        return std::unexpected{AsyncFailure{AsyncError::InvalidState}};
    }
    m_phase = AsyncPhase::NotDispatched;
    if (m_id == AttemptId{}) {
        return std::unexpected{AsyncFailure{AsyncError::InvalidRequestId}};
    }
    if (const auto checked = m_approved.checkCurrent(current); !checked) {
        return std::unexpected{AsyncFailure{SigningError{checked.error()}}};
    }
    const auto prepared = m_approved.prepared();
    const auto preimage = prepared.preimage();
    const auto digest = keccak.digest(std::as_bytes(std::span{preimage}));
    if (!digest) {
        return std::unexpected{AsyncFailure{SigningError{DigestProviderError{digest.error()}}}};
    }
    if (*digest != prepared.signingDigest().value) {
        return std::unexpected{AsyncFailure{SigningError{SignatureVerificationError::DigestMismatch}}};
    }
    AsyncRequest request{.id = m_id, .request = makeRequest(m_approved)};
    m_phase = AsyncPhase::AwaitingReply;
    return request;
}

std::expected<VerifiedSignature, AsyncFailure> AsyncSession::complete(const AsyncReply& reply,
    BlockObservation current, const crypto::KeccakProvider& keccak, const crypto::RecoveryProvider& recovery)
{
    if (m_phase != AsyncPhase::AwaitingReply) {
        return std::unexpected{AsyncFailure{AsyncError::InvalidState}};
    }
    // Commit the conservative state before any potentially throwing provider call.
    m_phase = AsyncPhase::RequiresReconciliation;
    if (reply.id != m_id) {
        return std::unexpected{AsyncFailure{AsyncError::CorrelationMismatch}};
    }
    if (!reply.result) {
        if (reply.result.error() == SignerError::Rejected) {
            m_phase = AsyncPhase::Rejected;
        }
        return std::unexpected{AsyncFailure{SigningError{reply.result.error()}}};
    }
    const auto signature = decodeReply(*reply.result);
    if (!signature) {
        return std::unexpected{AsyncFailure{SigningError{signature.error()}}};
    }
    ReceivedSigner signer{*signature};
    const auto verified = VerifiedSignature::request(m_approved, current, signer, keccak, recovery);
    if (!verified) {
        return std::unexpected{AsyncFailure{verified.error()}};
    }
    m_phase = AsyncPhase::Verified;
    return *verified;
}

void AsyncSession::cancel() noexcept
{
    if (m_phase == AsyncPhase::Ready) {
        m_phase = AsyncPhase::CancelledBeforeDispatch;
    } else if (m_phase == AsyncPhase::AwaitingReply) {
        m_phase = AsyncPhase::RequiresReconciliation;
    }
}

AsyncPhase AsyncSession::phase() const noexcept
{
    return m_phase;
}

SignedTransaction::SignedTransaction(std::shared_ptr<const State> state) noexcept : m_state{std::move(state)}
{
}

std::expected<SignedTransaction, EnvelopeFailure> SignedTransaction::assemble(
    VerifiedSignature verified, const crypto::KeccakProvider& keccak)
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
    std::array suffix{rlp::encodeUnsigned(parity), rlp::encodeUnsigned(scalars.first<32>()),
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
    return SignedTransaction{std::make_shared<const State>(State{.verified = verified,
        .nonce = nonce,
        .hash = TransactionHash{.value = *hash},
        .wire = std::move(wire)})};
}

VerifiedSignature SignedTransaction::verifiedSignature() const noexcept
{
    return m_state->verified;
}

std::uint64_t SignedTransaction::nonce() const noexcept
{
    return m_state->nonce;
}

TransactionHash SignedTransaction::hash() const noexcept
{
    return m_state->hash;
}

SignedWire SignedTransaction::wire() const
{
    return m_state->wire;
}

namespace {

// v1: magic (4), version (1), chain (32), sender (20), nonce (8),
// transaction hash (32), Keccak-256 of all preceding bytes (32).
constexpr std::array<std::uint8_t, 4> recoveryMagic{0x4f, 0x42, 0x54, 0x58};
constexpr std::uint8_t recoveryVersion{1};
constexpr std::size_t chainOffset{5};
constexpr std::size_t senderOffset{chainOffset + core::UInt256::Bytes{}.size()};
constexpr std::size_t nonceOffset{senderOffset + core::Address::Bytes{}.size()};
constexpr std::size_t hashOffset{nonceOffset + 8};
constexpr std::size_t checksumOffset{hashOffset + core::Hash256::Bytes{}.size()};
static_assert(checksumOffset + core::Hash256::Bytes{}.size() == RecoveryRecord::encodedSize);

}

RecoveryRecord::RecoveryRecord(const RecoveryIdentity& identity) noexcept : m_identity{identity}
{
}

RecoveryRecord RecoveryRecord::capture(const SignedTransaction& transaction) noexcept
{
    const auto prepared = transaction.verifiedSignature().approval().prepared();
    return RecoveryRecord{RecoveryIdentity{.chainId = prepared.chainId(),
        .sender = prepared.expectedSigner(),
        .nonce = transaction.nonce(),
        .hash = transaction.hash()}};
}

std::expected<RecoveryRecord::Bytes, RecoveryFailure> RecoveryRecord::encode(
    const crypto::KeccakProvider& provider) const
{
    Bytes encoded{};
    auto bytes = std::span{encoded};
    std::ranges::copy(recoveryMagic, bytes.begin());
    bytes[recoveryMagic.size()] = recoveryVersion;
    std::ranges::copy(m_identity.chainId.bytes(), bytes.subspan(chainOffset).begin());
    std::ranges::copy(m_identity.sender.bytes(), bytes.subspan(senderOffset).begin());
    auto nonce = m_identity.nonce;
    for (auto& byte : bytes.subspan<nonceOffset, 8>() | std::views::reverse) {
        byte = static_cast<std::uint8_t>(nonce & 0xffU);
        nonce >>= 8U;
    }
    std::ranges::copy(m_identity.hash.value.bytes(), bytes.subspan(hashOffset).begin());
    const auto checksum = provider.digest(std::as_bytes(bytes.first<checksumOffset>()));
    if (!checksum) {
        return std::unexpected{RecoveryFailure{checksum.error()}};
    }
    std::ranges::copy(checksum->bytes(), bytes.subspan(checksumOffset).begin());
    return encoded;
}

std::expected<RecoveryRecord, RecoveryFailure> RecoveryRecord::decode(
    std::span<const std::uint8_t> bytes, const crypto::KeccakProvider& provider)
{
    if (bytes.size() != encodedSize) {
        return std::unexpected{RecoveryFailure{RecoveryError::InvalidSize}};
    }
    if (!std::ranges::equal(bytes.first<recoveryMagic.size()>(), recoveryMagic)) {
        return std::unexpected{RecoveryFailure{RecoveryError::InvalidHeader}};
    }
    if (bytes[recoveryMagic.size()] != recoveryVersion) {
        return std::unexpected{RecoveryFailure{RecoveryError::UnsupportedVersion}};
    }
    core::UInt256::Bytes chain{};
    core::Address::Bytes sender{};
    core::Hash256::Bytes hash{};
    std::ranges::copy(bytes.subspan<chainOffset, chain.size()>(), chain.begin());
    if (core::UInt256{chain} == core::UInt256{}) {
        return std::unexpected{RecoveryFailure{RecoveryError::InvalidChain}};
    }
    const auto checksum = provider.digest(std::as_bytes(bytes.first<checksumOffset>()));
    if (!checksum) {
        return std::unexpected{RecoveryFailure{checksum.error()}};
    }
    if (!std::ranges::equal(bytes.subspan(checksumOffset), checksum->bytes())) {
        return std::unexpected{RecoveryFailure{RecoveryError::ChecksumMismatch}};
    }
    std::ranges::copy(bytes.subspan<senderOffset, sender.size()>(), sender.begin());
    std::ranges::copy(bytes.subspan<hashOffset, hash.size()>(), hash.begin());
    std::uint64_t nonce{};
    for (const auto byte : bytes.subspan<nonceOffset, 8>()) {
        nonce = (nonce << 8U) | byte;
    }
    return RecoveryRecord{RecoveryIdentity{.chainId = core::UInt256{chain},
        .sender = core::Address{sender},
        .nonce = nonce,
        .hash = TransactionHash{.value = core::Hash256{hash}}}};
}

RecoveryIdentity RecoveryRecord::identity() const noexcept
{
    return m_identity;
}

SubmissionTracker::SubmissionTracker(const SignedTransaction& transaction) noexcept
    : m_transaction{transaction}
{
}

std::expected<void, SubmissionFailure> SubmissionTracker::begin(
    const BlockObservation& current, SubmissionDecision decision) noexcept
{
    if (m_state != SubmissionState::Ready) {
        return std::unexpected{SubmissionFailure{SubmissionError::InvalidState}};
    }
    if (decision != SubmissionDecision::Authorize) {
        return std::unexpected{SubmissionFailure{SubmissionError::NotAuthorized}};
    }
    const auto approval = m_transaction.verifiedSignature().approval();
    if (const auto checked = approval.checkCurrent(current); !checked) {
        return std::unexpected{SubmissionFailure{checked.error()}};
    }
    m_state = SubmissionState::AwaitingOutcome;
    return {};
}

std::expected<void, SubmissionError> SubmissionTracker::recordDelivery(
    const SubmissionEvidence& evidence) noexcept
{
    if (m_state != SubmissionState::AwaitingOutcome) {
        return std::unexpected{SubmissionError::InvalidState};
    }
    if (std::holds_alternative<NotSent>(evidence)) {
        m_state = SubmissionState::NotSent;
        return {};
    }
    m_state = SubmissionState::Unknown;
    if (const auto* acknowledgement = std::get_if<Acknowledged>(&evidence)) {
        if (acknowledgement->hash.value != m_transaction.hash().value) {
            return std::unexpected{SubmissionError::HashMismatch};
        }
        m_state = SubmissionState::Acknowledged;
    }
    return {};
}

std::expected<void, SubmissionError> SubmissionTracker::observeReceipt(
    const ReceiptObservation& receipt) noexcept
{
    if (m_state == SubmissionState::Ready || m_state == SubmissionState::NotSent ||
        m_state == SubmissionState::AwaitingOutcome) {
        return std::unexpected{SubmissionError::InvalidState};
    }
    if (receipt.hash.value != m_transaction.hash().value) {
        return std::unexpected{SubmissionError::HashMismatch};
    }
    const auto prepared = m_transaction.verifiedSignature().approval().prepared();
    if (receipt.block.chainId != prepared.chainId()) {
        return std::unexpected{SubmissionError::ChainMismatch};
    }
    if (receipt.outcome != ReceiptOutcome::Succeeded && receipt.outcome != ReceiptOutcome::Reverted) {
        return std::unexpected{SubmissionError::InvalidReceipt};
    }
    if (m_replacement && receipt.block.number == m_replacement->number && receipt.block != *m_replacement) {
        return std::unexpected{SubmissionError::ConflictingReceipt};
    }
    if (m_receipt) {
        if (m_receipt->block != receipt.block || m_receipt->outcome != receipt.outcome) {
            return std::unexpected{SubmissionError::ConflictingReceipt};
        }
        return {};
    }
    m_receipt = receipt;
    m_state = receipt.outcome == ReceiptOutcome::Succeeded ? SubmissionState::IncludedSuccess
                                                           : SubmissionState::IncludedRevert;
    return {};
}

std::expected<void, SubmissionError> SubmissionTracker::observeReorg(
    const BlockObservation& replacement) noexcept
{
    const auto previous = m_receipt ? std::optional{m_receipt->block} : m_replacement;
    if (!previous) {
        return std::unexpected{SubmissionError::InvalidState};
    }
    if (replacement.chainId != previous->chainId) {
        return std::unexpected{SubmissionError::ChainMismatch};
    }
    if (replacement.number != previous->number || replacement.hash == previous->hash) {
        return std::unexpected{SubmissionError::InvalidReorg};
    }
    m_replacement = replacement;
    m_receipt.reset();
    m_state = SubmissionState::Reorged;
    return {};
}

std::expected<void, SubmissionError> SubmissionTracker::reconcile(
    const std::optional<ReceiptObservation>& receipt,
    const std::optional<BlockObservation>& replacement) noexcept
{
    if (m_state == SubmissionState::Ready || m_state == SubmissionState::NotSent ||
        m_state == SubmissionState::AwaitingOutcome) {
        return std::unexpected{SubmissionError::InvalidState};
    }
    // Stage changes in a private candidate using the existing transition rules.
    // The signed transaction handle shares immutable storage; no wire copy.
    SubmissionTracker candidate{m_transaction};
    candidate.m_state = m_state;
    candidate.m_receipt = m_receipt;
    candidate.m_replacement = m_replacement;
    if (replacement) {
        if (const auto changed = candidate.observeReorg(*replacement); !changed) {
            return std::unexpected{changed.error()};
        }
    }
    if (receipt) {
        if (const auto observed = candidate.observeReceipt(*receipt); !observed) {
            return std::unexpected{observed.error()};
        }
    }
    m_state = candidate.m_state;
    m_receipt = candidate.m_receipt;
    m_replacement = candidate.m_replacement;
    return {};
}

SignedTransaction SubmissionTracker::transaction() const noexcept
{
    return m_transaction;
}

SubmissionState SubmissionTracker::state() const noexcept
{
    return m_state;
}

std::optional<ReceiptObservation> SubmissionTracker::receipt() const noexcept
{
    return m_receipt;
}

std::expected<SigningDigest, DigestError> deriveSigningDigest(const core::UInt256& expectedChainId,
    const transaction::Fields& fields, const crypto::KeccakProvider& provider)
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
