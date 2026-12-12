#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <limits>
#include <span>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

import onchain.core;
import onchain.crypto;
import onchain.evm.transaction;
import onchain.evm.transaction.signing;

namespace {

namespace tx = onchain::evm::transaction;

namespace signing = tx::signing;

namespace crypto = onchain::crypto;

using onchain::core::Address;

using onchain::core::Hash256;

using onchain::core::UInt256;

class RecordingProvider final : public crypto::KeccakProvider {
public:
    explicit RecordingProvider(bool shouldFail) : m_shouldFail{shouldFail}
    {
    }

    [[nodiscard]] auto digest(std::span<const std::byte> bytes) const
        -> std::expected<Hash256, crypto::Error> override
    {
        ++m_calls;
        constexpr std::array<unsigned char, 11> expected{
            0x02, 0xc9, 0x01, 0x80, 0x80, 0x80, 0x01, 0x80, 0x80, 0x80, 0xc0};
        constexpr std::array<unsigned char, 13> withData{
            0x02, 0xcb, 0x01, 0x80, 0x80, 0x80, 0x01, 0x80, 0x80, 0x82, 0xab, 0xcd, 0xc0};
        m_matches = m_calls == 2 && !m_shouldFail
                        ? std::ranges::equal(bytes, std::as_bytes(std::span{withData}))
                        : std::ranges::equal(bytes, std::as_bytes(std::span{expected}));
        if (m_shouldFail) {
            return std::unexpected{crypto::Error::ProviderFailure};
        }
        Hash256::Bytes result{};
        result.back() = 0x42;
        return Hash256{result};
    }

    [[nodiscard]] int calls() const noexcept
    {
        return m_calls;
    }

    [[nodiscard]] bool matches() const noexcept
    {
        return m_matches;
    }

private:
    bool m_shouldFail;
    mutable int m_calls{};
    mutable bool m_matches{};
};

class TestSigner final : public signing::Signer {
public:
    explicit TestSigner(const signing::PreparedTransaction& prepared) : m_prepared{prepared}
    {
    }

    [[nodiscard]] auto sign(const signing::ApprovedTransaction& approved)
        -> std::expected<crypto::Signature, signing::SignerError> override
    {
        ++calls;
        if (!approved.prepared().sameCapture(m_prepared)) {
            return std::unexpected{signing::SignerError::Rejected};
        }
        if (fail) {
            return std::unexpected{signing::SignerError::UnknownOutcome};
        }
        crypto::Signature::Bytes bytes{};
        bytes[31] = 1;
        bytes[63] = 1;
        const auto signature = crypto::Signature::fromCompact(bytes, parity);
        if (!signature) {
            return std::unexpected{signing::SignerError::Failed};
        }
        return *signature;
    }

    int calls{};
    bool fail{};
    std::uint8_t parity{};

private:
    signing::PreparedTransaction m_prepared;
};

class TestRecovery final : public crypto::RecoveryProvider {
public:
    [[nodiscard]] auto recover(const Hash256& digest, const crypto::Signature& signature) const
        -> std::expected<crypto::PublicKey, crypto::Error> override
    {
        ++calls;
        Hash256::Bytes expected{};
        expected.back() = 0x42;
        if (fail || digest != Hash256{expected} || signature.parity() != parity) {
            return std::unexpected{crypto::Error::InvalidSignature};
        }
        crypto::PublicKey::Bytes bytes{};
        bytes.front() = 0x04;
        return crypto::PublicKey::fromUncompressed(bytes);
    }

    mutable int calls{};
    bool fail{};
    std::uint8_t parity{};
};

class TestVerificationHash final : public crypto::KeccakProvider {
public:
    [[nodiscard]] auto digest(std::span<const std::byte> bytes) const
        -> std::expected<Hash256, crypto::Error> override
    {
        ++calls;
        if (fail) {
            return std::unexpected{crypto::Error::ProviderFailure};
        }
        Hash256::Bytes result{};
        result.back() = bytes.size() == 64 ? addressByte : digestByte;
        return Hash256{result};
    }

    mutable int calls{};
    bool fail{};
    unsigned char digestByte{0x42};
    unsigned char addressByte{0x42};
};

}

int main()
{
    const auto chain = UInt256::fromQuantity("0x1");
    const auto wrongChain = UInt256::fromQuantity("0x2");
    if (!chain || !wrongChain) {
        return 1;
    }

    const tx::Fields fields{.chainId = *chain, .gasLimit = 1};
    const RecordingProvider provider{false};
    const auto result = signing::deriveSigningDigest(*chain, fields, provider);
    Hash256::Bytes expected{};
    expected.back() = 0x42;
    if (!result || result->value != Hash256{expected} || provider.calls() != 1 ||
        !provider.matches()) {
        return 2;
    }

    const auto invalid = signing::deriveSigningDigest(*wrongChain, fields, provider);
    if (invalid || invalid.error() != signing::DigestError{tx::Error::ChainMismatch} ||
        provider.calls() != 1) {
        return 3;
    }

    const RecordingProvider unavailable{true};
    const auto failed = signing::deriveSigningDigest(*chain, fields, unavailable);
    if (failed || failed.error() != signing::DigestError{crypto::Error::ProviderFailure} ||
        unavailable.calls() != 1 || !unavailable.matches()) {
        return 4;
    }
    static_assert(!std::is_default_constructible_v<signing::PreparedTransaction>);
    static_assert(!std::is_copy_assignable_v<signing::PreparedTransaction>);
    static_assert(std::is_nothrow_copy_constructible_v<signing::PreparedTransaction>);

    Address::Bytes signerBytes{};
    signerBytes.back() = 0x42;
    const Address signer{signerBytes};
    std::array<unsigned char, 2> data{0xab, 0xcd};
    auto snapshotFields = fields;
    snapshotFields.calldata = data;
    const auto wire = tx::prepare(*chain, snapshotFields);
    const auto captured =
        signing::PreparedTransaction::capture(*chain, snapshotFields, signer, provider);
    if (!wire || !captured || captured->preimage() != *wire || captured->chainId() != *chain ||
        captured->expectedSigner() != signer ||
        captured->signingDigest().value != Hash256{expected} || provider.calls() != 2 ||
        !provider.matches()) {
        return 5;
    }
    data[0] = 0;
    snapshotFields.chainId = *wrongChain;
    snapshotFields.gasLimit = 0;
    auto exported = captured->preimage();
    exported[0] = 0;
    auto copied = *captured;
    const auto moved = std::move(copied);
    if (captured->preimage() != *wire || copied.preimage() != *wire || moved.preimage() != *wire ||
        copied.signingDigest().value != Hash256{expected}) {
        return 6;
    }
    const auto rejected =
        signing::PreparedTransaction::capture(*wrongChain, fields, signer, provider);
    if (rejected || rejected.error() != signing::DigestError{tx::Error::ChainMismatch} ||
        provider.calls() != 2) {
        return 7;
    }
    const auto providerFailed =
        signing::PreparedTransaction::capture(*chain, fields, signer, unavailable);
    if (providerFailed ||
        providerFailed.error() != signing::DigestError{crypto::Error::ProviderFailure} ||
        unavailable.calls() != 2) {
        return 8;
    }
    using signing::ApprovalDecision;
    using signing::ApprovalError;
    using signing::ApprovedTransaction;
    using signing::SimulationEvidence;
    using signing::SimulationOutcome;

    static_assert(!std::is_default_constructible_v<SimulationEvidence>);
    static_assert(!std::is_default_constructible_v<ApprovedTransaction>);
    static_assert(!std::is_copy_assignable_v<ApprovedTransaction>);
    const signing::BlockObservation block{
        .chainId = *chain, .number = 42, .hash = Hash256{expected}};
    auto wrongBlock = block;
    wrongBlock.chainId = *wrongChain;
    const auto wrongSimulation =
        SimulationEvidence::record(*captured, wrongBlock, SimulationOutcome::Succeeded);
    const auto reverted = SimulationEvidence::record(*captured, block, SimulationOutcome::Reverted);
    const auto unknown = SimulationEvidence::record(*captured, block, SimulationOutcome::Unknown);
    if (wrongSimulation || wrongSimulation.error() != ApprovalError::ChainMismatch || reverted ||
        reverted.error() != ApprovalError::SimulationUnsuccessful || unknown ||
        unknown.error() != ApprovalError::SimulationUnsuccessful) {
        return 9;
    }
    const auto evidence =
        SimulationEvidence::record(*captured, block, SimulationOutcome::Succeeded);
    if (!evidence || !evidence->prepared().sameCapture(copied) || evidence->block() != block) {
        return 10;
    }
    const auto approved =
        ApprovedTransaction::approve(copied, *evidence, block, ApprovalDecision::Approve);
    if (!approved || !approved->prepared().sameCapture(*captured) ||
        !approved->checkCurrent(block)) {
        return 11;
    }
    for (const auto decision : {ApprovalDecision::Reject, ApprovalDecision::Undecided}) {
        const auto denied = ApprovedTransaction::approve(copied, *evidence, block, decision);
        if (denied || denied.error() != ApprovalError::NotApproved) {
            return 12;
        }
    }
    const auto different = signing::PreparedTransaction::capture(*chain, fields, signer, provider);
    if (!different || different->signingDigest().value != captured->signingDigest().value ||
        different->sameCapture(*captured)) {
        return 13;
    }
    const auto substituted =
        ApprovedTransaction::approve(*different, *evidence, block, ApprovalDecision::Approve);
    if (substituted || substituted.error() != ApprovalError::SnapshotMismatch) {
        return 14;
    }
    const auto wrongChainApproval =
        ApprovedTransaction::approve(copied, *evidence, wrongBlock, ApprovalDecision::Approve);
    if (wrongChainApproval || wrongChainApproval.error() != ApprovalError::ChainMismatch) {
        return 15;
    }
    auto nextBlock = block;
    ++nextBlock.number;
    auto reorg = block;
    reorg.hash = Hash256{Hash256::Bytes{}};
    for (const auto& changed : {nextBlock, reorg}) {
        const auto stale =
            ApprovedTransaction::approve(copied, *evidence, changed, ApprovalDecision::Approve);
        const auto current = approved->checkCurrent(changed);
        if (stale || stale.error() != ApprovalError::BlockChanged || current ||
            current.error() != ApprovalError::BlockChanged) {
            return 16;
        }
    }
    const auto recaptured = signing::PreparedTransaction::capture(*chain, fields, signer, provider);
    const auto otherEvidence =
        SimulationEvidence::record(*different, block, SimulationOutcome::Succeeded);
    if (!recaptured || !otherEvidence || recaptured->preimage() != different->preimage() ||
        recaptured->sameCapture(*different)) {
        return 17;
    }
    const auto repeated =
        ApprovedTransaction::approve(*recaptured, *otherEvidence, block, ApprovalDecision::Approve);
    const auto wrongCurrent = approved->checkCurrent(wrongBlock);
    if (repeated || repeated.error() != ApprovalError::SnapshotMismatch || wrongCurrent ||
        wrongCurrent.error() != ApprovalError::ChainMismatch) {
        return 18;
    }
    using signing::DigestProviderError;
    using signing::RecoveryProviderError;
    using signing::SignatureVerificationError;
    using signing::SignerError;
    using signing::VerifiedSignature;

    static_assert(!std::is_default_constructible_v<VerifiedSignature>);
    static_assert(!std::is_copy_assignable_v<VerifiedSignature>);
    // Provider-independent lifecycle smoke; real cryptographic vectors are also
    // exercised by the installed optional crypto consumer.
    {
        TestVerificationHash hash;
        TestRecovery recover;
        signing::AsyncSession session{*approved, signing::AttemptId{{1}}};
        auto request = session.begin(block, hash);
        if (!request || request->request.preimage != captured->preimage() ||
            request->request.sender != signer || request->request.block != block) {
            return 56;
        }
        request->request.preimage.clear();
        std::vector<std::uint8_t> compact(64);
        compact[31] = 1;
        compact[63] = 1;
        const signing::AsyncReply reply{
            .id = request->id, .result = signing::SignerReply{.compact = compact, .parity = 0}};
        const auto verified = session.complete(reply, block, hash, recover);
        if (!verified || !verified->approval().prepared().sameCapture(*captured) ||
            session.phase() != signing::AsyncPhase::Verified ||
            session.complete(reply, block, hash, recover) || session.begin(block, hash)) {
            return 57;
        }
        signing::AsyncSession cancelled{*approved, signing::AttemptId{{2}}};
        if (!cancelled.begin(block, hash)) {
            return 58;
        }
        cancelled.cancel();
        if (cancelled.phase() != signing::AsyncPhase::RequiresReconciliation ||
            cancelled.begin(block, hash)) {
            return 59;
        }
        signing::CallbackSigner callback{[&](signing::SignerRequest input)
            -> std::expected<signing::SignerReply, SignerError> {
            if (input.preimage != captured->preimage() || input.sender != signer) {
                return std::unexpected{SignerError::Rejected};
            }
            return signing::SignerReply{.compact = compact, .parity = 0};
        }};
        if (!VerifiedSignature::request(*approved, block, callback, hash, recover)) {
            return 60;
        }
    }
    TestSigner testSigner{*captured};
    TestVerificationHash verificationHash;
    TestRecovery recovery;
    const auto staleSigning =
        VerifiedSignature::request(*approved, nextBlock, testSigner, verificationHash, recovery);
    if (staleSigning || std::get_if<ApprovalError>(&staleSigning.error()) == nullptr ||
        std::get<ApprovalError>(staleSigning.error()) != ApprovalError::BlockChanged ||
        testSigner.calls != 0 || verificationHash.calls != 0 || recovery.calls != 0) {
        return 19;
    }

    verificationHash.digestByte = 0x43;
    const auto changedDigest =
        VerifiedSignature::request(*approved, block, testSigner, verificationHash, recovery);
    if (changedDigest ||
        std::get_if<SignatureVerificationError>(&changedDigest.error()) == nullptr ||
        std::get<SignatureVerificationError>(changedDigest.error()) !=
            SignatureVerificationError::DigestMismatch ||
        testSigner.calls != 0 || recovery.calls != 0) {
        return 20;
    }
    verificationHash.digestByte = 0x42;
    verificationHash.fail = true;
    const auto failedDigest =
        VerifiedSignature::request(*approved, block, testSigner, verificationHash, recovery);
    if (failedDigest || std::get_if<DigestProviderError>(&failedDigest.error()) == nullptr ||
        std::get<DigestProviderError>(failedDigest.error()).cause !=
            crypto::Error::ProviderFailure ||
        testSigner.calls != 0 || recovery.calls != 0) {
        return 21;
    }
    verificationHash.fail = false;
    testSigner.fail = true;
    const auto unknownSignature =
        VerifiedSignature::request(*approved, block, testSigner, verificationHash, recovery);
    if (unknownSignature || std::get_if<SignerError>(&unknownSignature.error()) == nullptr ||
        std::get<SignerError>(unknownSignature.error()) != SignerError::UnknownOutcome ||
        testSigner.calls != 1 || recovery.calls != 0) {
        return 22;
    }
    testSigner.fail = false;
    recovery.fail = true;
    const auto invalidRecovery =
        VerifiedSignature::request(*approved, block, testSigner, verificationHash, recovery);
    if (invalidRecovery ||
        std::get_if<RecoveryProviderError>(&invalidRecovery.error()) == nullptr ||
        std::get<RecoveryProviderError>(invalidRecovery.error()).cause !=
            crypto::Error::InvalidSignature ||
        testSigner.calls != 2 || recovery.calls != 1) {
        return 23;
    }
    recovery.fail = false;
    verificationHash.addressByte = 0x43;
    const auto wrongSigner =
        VerifiedSignature::request(*approved, block, testSigner, verificationHash, recovery);
    if (wrongSigner || std::get_if<SignatureVerificationError>(&wrongSigner.error()) == nullptr ||
        std::get<SignatureVerificationError>(wrongSigner.error()) !=
            SignatureVerificationError::SignerMismatch ||
        testSigner.calls != 3 || recovery.calls != 2) {
        return 24;
    }
    verificationHash.addressByte = 0x42;
    const auto verified =
        VerifiedSignature::request(*approved, block, testSigner, verificationHash, recovery);
    if (!verified || !verified->approval().prepared().sameCapture(*captured) ||
        verified->signature().parity() != 0 || testSigner.calls != 4 || recovery.calls != 3) {
        return 25;
    }
    using signing::EnvelopeError;
    using signing::EnvelopeHashError;
    using signing::SignedTransaction;
    static_assert(!std::is_default_constructible_v<SignedTransaction>);
    static_assert(!std::is_copy_assignable_v<SignedTransaction>);
    static_assert(!std::is_same_v<signing::TransactionHash, signing::SigningDigest>);

    const signing::SignedWire expectedWire{
        0x02,
        0xce,
        0x01,
        0x80,
        0x80,
        0x80,
        0x01,
        0x80,
        0x80,
        0x82,
        0xab,
        0xcd,
        0xc0,
        0x80,
        0x01,
        0x01};

    class EnvelopeHash final : public crypto::KeccakProvider {
    public:
        [[nodiscard]] auto digest(std::span<const std::byte> bytes) const
            -> std::expected<Hash256, crypto::Error> override
        {
            ++calls;
            if (calls == failAt) {
                return std::unexpected{crypto::Error::ProviderFailure};
            }
            constexpr std::array<unsigned char, 13> unsignedBytes{
                0x02, 0xcb, 0x01, 0x80, 0x80, 0x80, 0x01, 0x80, 0x80, 0x82, 0xab, 0xcd, 0xc0};
            constexpr std::array<unsigned char, 16> signedBytes{
                0x02,
                0xce,
                0x01,
                0x80,
                0x80,
                0x80,
                0x01,
                0x80,
                0x80,
                0x82,
                0xab,
                0xcd,
                0xc0,
                0x80,
                0x01,
                0x01};
            Hash256::Bytes hash{};
            if (std::ranges::equal(bytes, std::as_bytes(std::span{unsignedBytes}))) {
                hash.back() = wrongDigest ? 0x44 : 0x42;
            } else if (std::ranges::equal(bytes, std::as_bytes(std::span{signedBytes}))) {
                hash.back() = 0x55;
            } else {
                return std::unexpected{crypto::Error::InvalidInput};
            }
            return Hash256{hash};
        }

        mutable int calls{};
        int failAt{};
        bool wrongDigest{};
    };

    EnvelopeHash envelopeHash;
    const auto envelope = SignedTransaction::assemble(*verified, envelopeHash);
    Hash256::Bytes expectedHash{};
    expectedHash.back() = 0x55;
    if (!envelope || envelope->wire() != expectedWire || envelope->nonce() != 0 ||
        envelope->hash().value != Hash256{expectedHash} ||
        !envelope->verifiedSignature().approval().prepared().sameCapture(*captured) ||
        envelopeHash.calls != 2 || testSigner.calls != 4) {
        return 26;
    }
    auto exportedWire = envelope->wire();
    exportedWire[0] = 0;
    auto copiedEnvelope = *envelope;
    const auto movedEnvelope = std::move(copiedEnvelope);
    if (envelope->wire() != expectedWire || copiedEnvelope.wire() != expectedWire ||
        movedEnvelope.wire() != expectedWire) {
        return 27;
    }
    EnvelopeHash changedHash;
    changedHash.wrongDigest = true;
    const auto digestMismatch = SignedTransaction::assemble(*verified, changedHash);
    if (digestMismatch || std::get_if<EnvelopeError>(&digestMismatch.error()) == nullptr ||
        std::get<EnvelopeError>(digestMismatch.error()) != EnvelopeError::DigestMismatch ||
        changedHash.calls != 1) {
        return 28;
    }
    EnvelopeHash firstFailure;
    firstFailure.failAt = 1;
    const auto invalidDigest = SignedTransaction::assemble(*verified, firstFailure);
    EnvelopeHash secondFailure;
    secondFailure.failAt = 2;
    const auto invalidHash = SignedTransaction::assemble(*verified, secondFailure);
    if (invalidDigest || std::get_if<DigestProviderError>(&invalidDigest.error()) == nullptr ||
        std::get<DigestProviderError>(invalidDigest.error()).cause !=
            crypto::Error::ProviderFailure ||
        invalidHash || std::get_if<EnvelopeHashError>(&invalidHash.error()) == nullptr ||
        std::get<EnvelopeHashError>(invalidHash.error()).cause != crypto::Error::ProviderFailure ||
        firstFailure.calls != 1 || secondFailure.calls != 2 || testSigner.calls != 4) {
        return 29;
    }
    const tx::Fields maximumNonceFields{
        .chainId = *chain, .nonce = std::numeric_limits<std::uint64_t>::max(), .gasLimit = 1};
    const auto maximumNonce =
        signing::PreparedTransaction::capture(*chain, maximumNonceFields, signer, verificationHash);
    if (!maximumNonce) {
        return 30;
    }
    const auto maximumEvidence =
        SimulationEvidence::record(*maximumNonce, block, SimulationOutcome::Succeeded);
    if (!maximumEvidence) {
        return 31;
    }
    const auto maximumApproval = ApprovedTransaction::approve(
        *maximumNonce, *maximumEvidence, block, ApprovalDecision::Approve);
    if (!maximumApproval) {
        return 32;
    }
    TestSigner oddSigner{*maximumNonce};
    oddSigner.parity = 1;
    recovery.parity = 1;
    const auto odd =
        VerifiedSignature::request(*maximumApproval, block, oddSigner, verificationHash, recovery);
    if (!odd) {
        return 33;
    }
    const auto oddEnvelope = SignedTransaction::assemble(*odd, verificationHash);
    const signing::SignedWire oddWire{0x02, 0xd4, 0x01, 0x88, 0xff, 0xff, 0xff, 0xff,
                                      0xff, 0xff, 0xff, 0xff, 0x80, 0x80, 0x01, 0x80,
                                      0x80, 0x80, 0xc0, 0x01, 0x01, 0x01};
    if (!oddEnvelope || oddEnvelope->nonce() != std::numeric_limits<std::uint64_t>::max() ||
        oddEnvelope->wire() != oddWire || oddSigner.calls != 1) {
        return 34;
    }
    using signing::ReceiptObservation;
    using signing::ReceiptOutcome;
    using signing::SubmissionDecision;
    using signing::SubmissionError;
    using signing::SubmissionState;
    using signing::SubmissionTracker;
    static_assert(!std::is_copy_constructible_v<SubmissionTracker>);
    static_assert(!std::is_move_constructible_v<SubmissionTracker>);

    SubmissionTracker tracker{*envelope};
    const auto deniedSubmission = tracker.begin(block, SubmissionDecision::Reject);
    const auto staleSubmission = tracker.begin(nextBlock, SubmissionDecision::Authorize);
    if (deniedSubmission ||
        std::get<SubmissionError>(deniedSubmission.error()) != SubmissionError::NotAuthorized ||
        staleSubmission ||
        std::get<ApprovalError>(staleSubmission.error()) != ApprovalError::BlockChanged ||
        tracker.state() != SubmissionState::Ready) {
        return 35;
    }
    const ReceiptObservation receipt{
        .hash = envelope->hash(), .block = nextBlock, .outcome = ReceiptOutcome::Succeeded};
    if (tracker.observeReceipt(receipt) || tracker.recordDelivery(signing::UnknownDelivery{}) ||
        !tracker.begin(block, SubmissionDecision::Authorize) ||
        tracker.state() != SubmissionState::AwaitingOutcome ||
        tracker.begin(block, SubmissionDecision::Authorize)) {
        return 36;
    }
    const signing::Acknowledged mismatched{signing::TransactionHash{Hash256{expected}}};
    const auto mismatch = tracker.recordDelivery(mismatched);
    if (mismatch || mismatch.error() != SubmissionError::HashMismatch ||
        tracker.state() != SubmissionState::Unknown || tracker.recordDelivery(signing::NotSent{}) ||
        tracker.begin(block, SubmissionDecision::Authorize)) {
        return 37;
    }
    auto otherReceipt = receipt;
    otherReceipt.hash = mismatched.hash;
    const auto wrongReceiptHash = tracker.observeReceipt(otherReceipt);
    otherReceipt = receipt;
    otherReceipt.block.chainId = *wrongChain;
    const auto wrongReceiptChain = tracker.observeReceipt(otherReceipt);
    if (wrongReceiptHash || wrongReceiptHash.error() != SubmissionError::HashMismatch ||
        wrongReceiptChain || wrongReceiptChain.error() != SubmissionError::ChainMismatch ||
        tracker.receipt() || tracker.state() != SubmissionState::Unknown ||
        !tracker.observeReceipt(receipt) || !tracker.observeReceipt(receipt) ||
        tracker.state() != SubmissionState::IncludedSuccess || !tracker.receipt()) {
        return 38;
    }
    auto replacement = nextBlock;
    replacement.hash = Hash256{Hash256::Bytes{}};
    auto competing = receipt;
    competing.block = replacement;
    const auto conflict = tracker.observeReceipt(competing);
    const auto unchangedBlock = tracker.observeReorg(nextBlock);
    const auto wrongHeight = tracker.observeReorg(block);
    if (conflict || conflict.error() != SubmissionError::ConflictingReceipt || unchangedBlock ||
        unchangedBlock.error() != SubmissionError::InvalidReorg || wrongHeight ||
        wrongHeight.error() != SubmissionError::InvalidReorg ||
        !tracker.observeReorg(replacement) || tracker.state() != SubmissionState::Reorged ||
        tracker.receipt() || tracker.observeReceipt(receipt)) {
        return 39;
    }
    competing.outcome = ReceiptOutcome::Reverted;
    if (!tracker.observeReceipt(competing) || tracker.state() != SubmissionState::IncludedRevert ||
        tracker.begin(block, SubmissionDecision::Authorize) ||
        tracker.transaction().hash().value != envelope->hash().value ||
        tracker.transaction().nonce() != envelope->nonce() ||
        tracker.transaction().wire() != expectedWire) {
        return 40;
    }
    SubmissionTracker acknowledged{*envelope};
    if (!acknowledged.begin(block, SubmissionDecision::Authorize) ||
        !acknowledged.recordDelivery(signing::Acknowledged{envelope->hash()}) ||
        acknowledged.state() != SubmissionState::Acknowledged || acknowledged.receipt()) {
        return 41;
    }
    SubmissionTracker notSent{*envelope};
    if (!notSent.begin(block, SubmissionDecision::Authorize) ||
        !notSent.recordDelivery(signing::NotSent{}) ||
        notSent.state() != SubmissionState::NotSent ||
        notSent.begin(block, SubmissionDecision::Authorize) || notSent.observeReceipt(receipt)) {
        return 42;
    }
    SubmissionTracker unknownDelivery{*envelope};
    if (!unknownDelivery.begin(block, SubmissionDecision::Authorize) ||
        !unknownDelivery.recordDelivery(signing::UnknownDelivery{}) ||
        unknownDelivery.state() != SubmissionState::Unknown ||
        unknownDelivery.begin(block, SubmissionDecision::Authorize) ||
        !unknownDelivery.observeReceipt(receipt)) {
        return 43;
    }
    SubmissionTracker chainGate{*envelope};
    const auto wrongChainAttempt = chainGate.begin(wrongBlock, SubmissionDecision::Authorize);
    const auto undecidedAttempt = chainGate.begin(block, SubmissionDecision::Undecided);
    if (wrongChainAttempt ||
        std::get<ApprovalError>(wrongChainAttempt.error()) != ApprovalError::ChainMismatch ||
        undecidedAttempt ||
        std::get<SubmissionError>(undecidedAttempt.error()) != SubmissionError::NotAuthorized ||
        chainGate.state() != SubmissionState::Ready) {
        return 44;
    }
    auto invalidReceipt = receipt;
    invalidReceipt.outcome = static_cast<ReceiptOutcome>(255);
    const auto invalidOutcome = acknowledged.observeReceipt(invalidReceipt);
    if (invalidOutcome || invalidOutcome.error() != SubmissionError::InvalidReceipt ||
        acknowledged.state() != SubmissionState::Acknowledged ||
        !acknowledged.observeReceipt(receipt)) {
        return 45;
    }
    auto wrongReorgChain = replacement;
    wrongReorgChain.chainId = *wrongChain;
    const auto invalidReorgChain = acknowledged.observeReorg(wrongReorgChain);
    if (invalidReorgChain || invalidReorgChain.error() != SubmissionError::ChainMismatch ||
        acknowledged.state() != SubmissionState::IncludedSuccess ||
        !acknowledged.observeReorg(replacement) || !acknowledged.observeReorg(nextBlock) ||
        acknowledged.observeReceipt(competing) || !acknowledged.observeReceipt(receipt)) {
        return 46;
    }
    using signing::RecoveryError;
    using signing::RecoveryRecord;
    static_assert(!std::is_default_constructible_v<RecoveryRecord>);
    static_assert(!std::is_convertible_v<RecoveryRecord, SignedTransaction>);

    // Deliberately synthetic checksum for deterministic failure-injection tests.
    // The installed real-provider consumer separately checks a Keccak vector.
    class RecordChecksum final : public crypto::KeccakProvider {
    public:
        [[nodiscard]] auto digest(std::span<const std::byte> bytes) const
            -> std::expected<Hash256, crypto::Error> override
        {
            ++calls;
            if (fail || bytes.size() != 97) {
                return std::unexpected{crypto::Error::ProviderFailure};
            }
            Hash256::Bytes digest{};
            for (std::size_t i{}; i < bytes.size(); ++i) {
                digest[i % digest.size()] ^= std::to_integer<std::uint8_t>(bytes[i]);
            }
            return Hash256{digest};
        }

        mutable int calls{};
        bool fail{};
    };

    RecordChecksum checksum;
    const auto record = RecoveryRecord::capture(*oddEnvelope);
    const auto identity = record.identity();
    const auto encoded = record.encode(checksum);
    if (!encoded || identity.chainId != *chain || identity.sender != signer ||
        identity.nonce != std::numeric_limits<std::uint64_t>::max() ||
        identity.hash.value != oddEnvelope->hash().value ||
        !std::ranges::equal(
            std::span{*encoded}.first<5>(), std::array{0x4f, 0x42, 0x54, 0x58, 1}) ||
        !std::ranges::equal(std::span{*encoded}.subspan<5, 32>(), chain->bytes()) ||
        !std::ranges::equal(std::span{*encoded}.subspan<37, 20>(), signer.bytes()) ||
        !std::ranges::all_of(
            std::span{*encoded}.subspan<57, 8>(),
            [](auto byte) {
                return byte == 0xff;
            }) ||
        !std::ranges::equal(std::span{*encoded}.subspan<65, 32>(), identity.hash.value.bytes())) {
        return 47;
    }
    auto decoded = RecoveryRecord::decode(*encoded, checksum);
    if (!decoded || decoded->identity() != identity || decoded->encode(checksum) != encoded) {
        return 48;
    }
    const auto rejectedRecord = [&](std::span<const std::uint8_t> bytes,
                                    RecoveryError expectedError) {
        const auto result = RecoveryRecord::decode(bytes, checksum);
        return !result && std::holds_alternative<RecoveryError>(result.error()) &&
               std::get<RecoveryError>(result.error()) == expectedError;
    };
    if (!rejectedRecord({}, RecoveryError::InvalidSize) ||
        !rejectedRecord(std::span{*encoded}.first<128>(), RecoveryError::InvalidSize)) {
        return 49;
    }
    std::array<std::uint8_t, RecoveryRecord::encodedSize + 1> oversized{};
    std::ranges::copy(*encoded, oversized.begin());
    if (!rejectedRecord(oversized, RecoveryError::InvalidSize)) {
        return 50;
    }
    auto corrupt = *encoded;
    corrupt[0] ^= 1;
    if (!rejectedRecord(corrupt, RecoveryError::InvalidHeader)) {
        return 51;
    }
    corrupt = *encoded;
    corrupt[4] = 2;
    if (!rejectedRecord(corrupt, RecoveryError::UnsupportedVersion)) {
        return 52;
    }
    corrupt = *encoded;
    std::ranges::fill(std::span{corrupt}.subspan<5, 32>(), 0);
    if (!rejectedRecord(corrupt, RecoveryError::InvalidChain)) {
        return 53;
    }
    for (const auto index : {37U, 57U, 65U, 97U, 128U}) {
        corrupt = *encoded;
        corrupt[index] ^= 1;
        if (!rejectedRecord(corrupt, RecoveryError::ChecksumMismatch)) {
            return 54;
        }
    }
    checksum.fail = true;
    const auto encodeFailure = record.encode(checksum);
    const auto decodeFailure = RecoveryRecord::decode(*encoded, checksum);
    if (encodeFailure || decodeFailure ||
        std::get<crypto::Error>(encodeFailure.error()) != crypto::Error::ProviderFailure ||
        std::get<crypto::Error>(decodeFailure.error()) != crypto::Error::ProviderFailure ||
        decoded->identity() != identity || oddSigner.calls != 1) {
        return 55;
    }
    return 0;
}
