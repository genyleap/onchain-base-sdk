module;

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <variant>
#include <vector>

export module onchain.evm.transaction.signing;

import onchain.core;
import onchain.crypto;
import onchain.evm.transaction;

export namespace onchain::evm::transaction::signing {

/**
 * @brief Distinct value representing an unsigned transaction signing digest.
 * @note This is a passive value, not evidence of approval or a signed transaction hash.
 */
struct SigningDigest final {
    core::Hash256 value;
};

/** @brief Preserve the originating preparation or cryptographic provider error. */
using DigestError = std::variant<transaction::Error, crypto::Error>;

/**
 * @brief Immutable owning snapshot of a validated unsigned transaction and intended signer.
 * @note Copies share immutable storage; no default construction, assignment, or mutable views.
 * This is not simulation evidence, approval, proof of signer ownership, or authorization.
 */
class PreparedTransaction final {
public:
    /** @brief Capture canonical preimage and digest using the explicitly selected provider. */
    [[nodiscard]] static auto capture(
        const core::UInt256& expectedChainId,
        const transaction::Fields& fields,
        const core::Address& expectedSigner,
        const crypto::KeccakProvider& provider) -> std::expected<PreparedTransaction, DigestError>;

    PreparedTransaction(const PreparedTransaction&) noexcept = default;
    auto operator=(const PreparedTransaction&) -> PreparedTransaction& = delete;

    /** @brief Return the validated chain ID. */
    [[nodiscard]] auto chainId() const noexcept -> core::UInt256;

    /** @brief Return the caller-selected expected signer, not a verified identity. */
    [[nodiscard]] auto expectedSigner() const noexcept -> core::Address;

    /** @brief Return the signing digest by value. */
    [[nodiscard]] auto signingDigest() const noexcept -> SigningDigest;

    /** @brief Return an independent owning copy of the canonical unsigned bytes. */
    [[nodiscard]] auto preimage() const -> transaction::Preimage;

    /** @brief True only for handles to the same immutable capture, including copies. */
    [[nodiscard]] auto sameCapture(const PreparedTransaction& other) const noexcept -> bool;

private:
    struct State final {
        core::UInt256 chainId;
        core::Address expectedSigner;
        SigningDigest signingDigest;
        transaction::Preimage preimage;
    };

    explicit PreparedTransaction(std::shared_ptr<const State> state) noexcept;

    std::shared_ptr<const State> m_state;
};

/** @brief Caller-observed block identity; not independent proof of canonicality. */
struct BlockObservation final {
    core::UInt256 chainId;
    std::uint64_t number{};
    core::Hash256 hash;

    [[nodiscard]] auto operator==(const BlockObservation&) const noexcept -> bool = default;
};

enum class SimulationOutcome {
    Unknown,
    Succeeded,
    Reverted
};

enum class ApprovalDecision {
    Undecided,
    Approve,
    Reject
};

/** @brief Rejected evidence, approval, or subsequent block observation. */
enum class ApprovalError {
    ChainMismatch,
    SimulationUnsuccessful,
    SnapshotMismatch,
    NotApproved,
    BlockChanged
};

/**
 * @brief Caller-attested successful simulation bound to one exact immutable capture and block.
 * @note Recording does not run a simulation or independently verify provider evidence.
 */
class SimulationEvidence final {
public:
    [[nodiscard]] static auto record(
        const PreparedTransaction& prepared,
        const BlockObservation& block,
        SimulationOutcome outcome) noexcept -> std::expected<SimulationEvidence, ApprovalError>;

    [[nodiscard]] auto prepared() const noexcept -> PreparedTransaction;
    [[nodiscard]] auto block() const noexcept -> BlockObservation;

private:
    SimulationEvidence(const PreparedTransaction& prepared, const BlockObservation& block) noexcept;

    PreparedTransaction m_prepared;
    BlockObservation m_block;
};

/**
 * @brief Explicit caller approval of the same successful simulation capture at the same block.
 * @note No signing or submission. Caller must authenticate observations and approval input.
 * A changed block requires fresh simulation and approval, even if only its height changed.
 */
class ApprovedTransaction final {
public:
    [[nodiscard]] static auto approve(
        const PreparedTransaction& prepared,
        const SimulationEvidence& evidence,
        const BlockObservation& current,
        ApprovalDecision decision) noexcept -> std::expected<ApprovedTransaction, ApprovalError>;

    [[nodiscard]] auto prepared() const noexcept -> PreparedTransaction;
    [[nodiscard]] auto evidence() const noexcept -> SimulationEvidence;

    /** @brief Compare a newly supplied observation with the approved block, fail closed. */
    [[nodiscard]] auto checkCurrent(const BlockObservation& current) const noexcept
        -> std::expected<void, ApprovalError>;

private:
    explicit ApprovedTransaction(const SimulationEvidence& evidence) noexcept;

    SimulationEvidence m_evidence;
};

/** @brief Recoverable failure reported by a caller-selected signer. */
enum class SignerError {
    Unavailable,
    Rejected,
    Failed,
    UnknownOutcome
};

/**
 * @brief External signer boundary. SDK never owns key material or selects a default signer.
 * @note Synchronous; the implementation must document blocking and concurrency behavior.
 * No retained references, automatic retry, or submission. The provider must independently
 * enforce its authorization and custody policies.
 */
class Signer {
public:
    virtual ~Signer() = default;

    /** @brief Request a canonical signature for the exact approved transaction. */
    [[nodiscard]] virtual auto sign(const ApprovedTransaction& approved)
        -> std::expected<crypto::Signature, SignerError> = 0;
};

/** @brief Local binding or expected signer verification failure. */
enum class SignatureVerificationError {
    DigestMismatch,
    SignerMismatch
};

/** @brief Failure while recomputing the approved preimage digest. */
struct DigestProviderError final {
    crypto::Error cause;
};

/** @brief Failure during recovered-address verification. */
struct RecoveryProviderError final {
    crypto::Error cause;
};

using SigningError = std::variant<
    ApprovalError,
    SignerError,
    SignatureVerificationError,
    DigestProviderError,
    RecoveryProviderError>;

/**
 * @brief Signature checked against the exact approved capture and intended address.
 * @note Not a signed wire envelope, transaction hash, or submission authorization.
 */
class VerifiedSignature final {
public:
    /**
     * @brief Recheck block and digest, invoke the signer once, and verify recovered address.
     * @note Current is caller-attested. All providers are explicitly trusted. No retry or
     * replay prevention; caller must reconcile unknown outcomes. Exceptions may propagate.
     */
    [[nodiscard]] static auto request(
        ApprovedTransaction approved,
        BlockObservation current,
        Signer& signer,
        const crypto::KeccakProvider& keccak,
        const crypto::RecoveryProvider& recovery) -> std::expected<VerifiedSignature, SigningError>;

    /** @brief Return the exact approval bound to the verified signature. */
    [[nodiscard]] auto approval() const noexcept -> ApprovedTransaction;

    /** @brief Return the canonical signature by value. */
    [[nodiscard]] auto signature() const noexcept -> crypto::Signature;

private:
    VerifiedSignature(
        const ApprovedTransaction& approved,
        const crypto::Signature& signature) noexcept;

    ApprovedTransaction m_approved;
    crypto::Signature m_signature;
};

/**
 * @brief Owning canonical request for a caller-selected external signer.
 * @note Block evidence is caller-attested. All values are independent of the approval.
 */
struct SignerRequest final {
    transaction::Preimage preimage;
    SigningDigest digest;
    core::Address sender;
    BlockObservation block;
};

/** @brief External compact r || s (64 bytes) and recovery parity (0 or 1). */
struct SignerReply final {
    std::vector<std::uint8_t> compact;
    int parity{};
};

using SignerCallback = std::move_only_function<std::expected<SignerReply, SignerError>(SignerRequest)>;

/**
 * @brief Optional synchronous callback boundary for a caller-owned signing implementation.
 * @note No key storage, signing algorithm, network, retries or event-loop scheduling.
 * Serialize calls on the callback's required thread; no recursive calls. The callback
 * receives owned values and must independently enforce custody and authorization.
 * Exceptions from the callback propagate; an ambiguous outcome must be reconciled.
 * Use VerifiedSignature::request for current-block and recovered-address verification.
 */
class CallbackSigner final : public Signer {
public:
    explicit CallbackSigner(SignerCallback callback);

    [[nodiscard]] auto sign(const ApprovedTransaction& approved)
        -> std::expected<crypto::Signature, SignerError> override;

private:
    SignerCallback m_callback;
};

/** @brief Caller-correlated request; the identifier is not an authorization token. */
struct AttemptId final {
    std::array<std::uint8_t, 16> bytes{};
    [[nodiscard]] auto operator==(const AttemptId&) const noexcept -> bool = default;
};

/** @brief Owning request for exactly one external signing attempt. */
struct AsyncRequest final {
    AttemptId id;
    SignerRequest request;
};

/** @brief Owning response correlated by the external integration. */
struct AsyncReply final {
    AttemptId id;
    std::expected<SignerReply, SignerError> result;
};

/** @brief One attempt's lifecycle; terminal states cannot be restarted. */
enum class AsyncPhase {
    Ready,
    AwaitingReply,
    NotDispatched,
    CancelledBeforeDispatch,
    Verified,
    Rejected,
    RequiresReconciliation
};

/** @brief Local lifecycle and correlation failures. */
enum class AsyncError {
    InvalidState,
    InvalidRequestId,
    CorrelationMismatch
};

using AsyncFailure = std::variant<AsyncError, SigningError>;

/**
 * @brief Single-use, caller-driven asynchronous external signer boundary.
 * @note Owns the immutable approval; no retained provider references, callbacks or worker.
 * The caller serializes operations on one thread, ensures a unique non-null identifier
 * per attempt, authenticates the external channel and delivers replies on that thread.
 * No reentry. Keep the session and reconciliation evidence alive until resolved.
 * Returning a request marks a potentially dispatched attempt, even if the caller has not
 * sent it yet. Cancellation after handoff cannot establish that signing did not occur.
 */
class AsyncSession final {
public:
    explicit AsyncSession(ApprovedTransaction approved, AttemptId id) noexcept;
    AsyncSession(const AsyncSession&) = delete;
    auto operator=(const AsyncSession&) -> AsyncSession& = delete;

    /** @brief Validate the current block and digest before releasing one owning request. */
    [[nodiscard]] auto begin(
        BlockObservation current, const crypto::KeccakProvider& keccak)
        -> std::expected<AsyncRequest, AsyncFailure>;

    /**
     * @brief Consume one correlated response, recheck the block/digest and recover the address.
     * @note No external signer invocation. Exceptions after handoff leave reconciliation required.
     * A trusted explicit rejection is terminal; every other failure after handoff is ambiguous.
     */
    [[nodiscard]] auto complete(
        const AsyncReply& reply, BlockObservation current,
        const crypto::KeccakProvider& keccak, const crypto::RecoveryProvider& recovery)
        -> std::expected<VerifiedSignature, AsyncFailure>;

    /** @brief Abandon locally; no remote cancellation or proof of non-signing. */
    void cancel() noexcept;

    /** @brief Current phase; RequiresReconciliation must not trigger an automatic retry. */
    [[nodiscard]] auto phase() const noexcept -> AsyncPhase;

private:
    ApprovedTransaction m_approved;
    AttemptId m_id;
    AsyncPhase m_phase{AsyncPhase::Ready};
};


/** @brief Owning signed type-2 wire bytes. */
using SignedWire = std::vector<std::uint8_t>;

/** @brief Distinct identifier derived from the signed wire bytes, not the signing digest. */
struct TransactionHash final {
    core::Hash256 value;
};

/** @brief Failure to assemble a verified type-2 signature into its canonical envelope. */
enum class EnvelopeError {
    InvalidPreimage,
    EncodingFailure,
    DigestMismatch
};

/** @brief Failure while hashing the signed wire envelope. */
struct EnvelopeHashError final {
    crypto::Error cause;
};

using EnvelopeFailure = std::variant<EnvelopeError, DigestProviderError, EnvelopeHashError>;

/**
 * @brief Immutable signed type-2 wire envelope and reconciliation identity.
 * @note No broadcast, proof of inclusion, or permission to submit. Copies share
 * immutable storage; accessors return owning values. No default construction or assignment.
 */
class SignedTransaction final {
public:
    /**
     * @brief Assemble the previously verified signature without invoking the signer again.
     * @note Rechecks the original preimage digest; computes the distinct signed transaction
     * hash using the explicitly trusted provider. Allocation/provider exceptions may propagate.
     */
    [[nodiscard]] static auto assemble(
        VerifiedSignature verified,
        const crypto::KeccakProvider& keccak) -> std::expected<SignedTransaction, EnvelopeFailure>;

    SignedTransaction(const SignedTransaction&) noexcept = default;
    auto operator=(const SignedTransaction&) -> SignedTransaction& = delete;

    /** @brief Return the original approval and signature. */
    [[nodiscard]] auto verifiedSignature() const noexcept -> VerifiedSignature;

    /** @brief Return the exact transaction nonce for reconciliation. */
    [[nodiscard]] auto nonce() const noexcept -> std::uint64_t;

    /** @brief Return the signed transaction hash. */
    [[nodiscard]] auto hash() const noexcept -> TransactionHash;

    /** @brief Return a separate owning copy of the signed bytes. */
    [[nodiscard]] auto wire() const -> SignedWire;

private:
    struct State final {
        VerifiedSignature verified;
        std::uint64_t nonce;
        TransactionHash hash;
        SignedWire wire;
    };

    explicit SignedTransaction(std::shared_ptr<const State> state) noexcept;

    std::shared_ptr<const State> m_state;
};

/** @brief Passive identity of a signed attempt; never sufficient to sign or submit. */
struct RecoveryIdentity final {
    core::UInt256 chainId;
    core::Address sender;
    std::uint64_t nonce;
    TransactionHash hash;

    [[nodiscard]] auto operator==(const RecoveryIdentity& other) const noexcept -> bool
    {
        return chainId == other.chainId && sender == other.sender && nonce == other.nonce &&
               hash.value == other.hash.value;
    }
};

/** @brief Invalid persisted attempt record; provider errors remain separate. */
enum class RecoveryError {
    InvalidSize,
    InvalidHeader,
    UnsupportedVersion,
    InvalidChain,
    ChecksumMismatch
};

using RecoveryFailure = std::variant<RecoveryError, crypto::Error>;

/**
 * @brief Versioned reconciliation-only attempt identity for durable journal storage.
 * @note The record contains no approval, signature, private key or signed wire.
 * Decoding never creates authority to sign or dispatch. A checksum detects
 * accidental corruption with a correct provider, not malicious modification.
 * The caller must authenticate storage, ensure durability and serialize journal access.
 */
class RecoveryRecord final {
public:
    static constexpr std::size_t encodedSize{129};
    using Bytes = std::array<std::uint8_t, encodedSize>;

    /** @brief Capture the exact identity from an immutable signed transaction. */
    [[nodiscard]] static auto capture(const SignedTransaction& transaction) noexcept
        -> RecoveryRecord;

    /**
     * @brief Decode the exact v1 record and check the checksum using the supplied provider.
     * @param bytes Borrowed during the call only; no view retained.
     * @note Provider exceptions may propagate. No network or storage mutation.
     */
    [[nodiscard]] static auto decode(
        std::span<const std::uint8_t> bytes,
        const crypto::KeccakProvider& provider) -> std::expected<RecoveryRecord, RecoveryFailure>;

    /** @brief Encode a fixed-width v1 record; provider errors/exception contract as above. */
    [[nodiscard]] auto encode(const crypto::KeccakProvider& provider) const
        -> std::expected<Bytes, RecoveryFailure>;

    /** @brief Return a separate owning identity value. */
    [[nodiscard]] auto identity() const noexcept -> RecoveryIdentity;

private:
    explicit RecoveryRecord(const RecoveryIdentity& identity) noexcept;

    RecoveryIdentity m_identity;
};

/** @brief Durable reservation failures; unknown commit must never be retried automatically. */
enum class JournalError {
    AlreadyReserved,
    Unavailable,
    UnknownCommit,
    InvalidRecord
};

/**
 * @brief Explicit caller-selected persistent attempt journal.
 * @note Implementations must atomically reserve chain/sender/nonce (not just hash)
 * across processes, durably commit the exact record before reporting success,
 * and reject duplicates even for the same hash. No automatic release or retry.
 * Unknown commit requires read-only reconciliation. Implementations may block or
 * throw; document storage durability, authentication and concurrency contracts.
 */
class AttemptJournal {
public:
    virtual ~AttemptJournal() = default;

    /** @brief Reserve one durable attempt; the borrowed record is valid only for this call. */
    [[nodiscard]] virtual auto reserve(const RecoveryRecord& record)
        -> std::expected<void, JournalError> = 0;
};

/** @brief Explicit caller decision for a single submission attempt, distinct from signing. */
enum class SubmissionDecision {
    Undecided,
    Authorize,
    Reject
};

/** @brief Caller-attested evidence of the attempt's delivery outcome. */
struct NotSent final {};

struct UnknownDelivery final {};

struct Acknowledged final {
    TransactionHash hash;
};

using SubmissionEvidence = std::variant<NotSent, UnknownDelivery, Acknowledged>;

/** @brief Observed execution status from a receipt, not finality. */
enum class ReceiptOutcome {
    Succeeded,
    Reverted
};

/** @brief Caller-validated receipt identity and inclusion observation. */
struct ReceiptObservation final {
    TransactionHash hash;
    BlockObservation block;
    ReceiptOutcome outcome;
};

/** @brief Local attempt/inclusion state, not a proof of canonicality. */
enum class SubmissionState {
    Ready,
    AwaitingOutcome,
    NotSent,
    Unknown,
    Acknowledged,
    IncludedSuccess,
    IncludedRevert,
    Reorged
};

/** @brief Rejected state transition or mismatched observation. */
enum class SubmissionError {
    NotAuthorized,
    InvalidState,
    HashMismatch,
    ChainMismatch,
    ConflictingReceipt,
    InvalidReceipt,
    InvalidReorg
};

using SubmissionFailure = std::variant<SubmissionError, ApprovalError>;

/**
 * @brief Caller-driven, single-attempt reconciliation tracker for a signed transaction.
 * @note No network calls, automatic retry, durable journal, or independent canonicality
 * proof. Serialize all access externally. The caller must persist identity before dispatch
 * and reconcile unknown delivery by the original hash and sender/nonce, not a new nonce.
 * A new instance does not prove that a previous attempt never happened.
 */
class SubmissionTracker final {
public:
    /** @brief Start an undispatched local tracker bound to immutable signed bytes. */
    explicit SubmissionTracker(const SignedTransaction& transaction) noexcept;

    SubmissionTracker(const SubmissionTracker&) = delete;
    auto operator=(const SubmissionTracker&) -> SubmissionTracker& = delete;

    /** @brief Reserve one attempt after explicit authorization and fresh approval check. */
    [[nodiscard]] auto begin(const BlockObservation& current, SubmissionDecision decision) noexcept
        -> std::expected<void, SubmissionFailure>;

    /** @brief Record one terminal attempt outcome; wrong acknowledged hash becomes Unknown. */
    [[nodiscard]] auto recordDelivery(const SubmissionEvidence& evidence) noexcept
        -> std::expected<void, SubmissionError>;

    /** @brief Record matching inclusion; conflicting receipts require explicit reorg evidence. */
    [[nodiscard]] auto observeReceipt(const ReceiptObservation& receipt) noexcept
        -> std::expected<void, SubmissionError>;

    /** @brief Invalidate inclusion or update its replacement with a new hash at the same height. */
    [[nodiscard]] auto observeReorg(const BlockObservation& replacement) noexcept
        -> std::expected<void, SubmissionError>;

    /**
     * @brief Atomically apply caller-attested replacement block and receipt observations.
     * @note An absent receipt is not evidence of non-delivery or reorg. Replacement
     * must be at the recorded inclusion/replacement height. No observation is retained
     * on failure. No network, allocation, retry, or independent canonicality proof.
     * Call on the same serialized execution context as other tracker operations.
     */
    [[nodiscard]] auto reconcile(
        const std::optional<ReceiptObservation>& receipt,
        const std::optional<BlockObservation>& replacement = std::nullopt) noexcept
        -> std::expected<void, SubmissionError>;

    /** @brief Return the original immutable signed identity and wire. */
    [[nodiscard]] auto transaction() const noexcept -> SignedTransaction;

    /** @brief Return local state without implying finality or permission to resend. */
    [[nodiscard]] auto state() const noexcept -> SubmissionState;

    /** @brief Return the currently recorded inclusion, if any. */
    [[nodiscard]] auto receipt() const noexcept -> std::optional<ReceiptObservation>;

private:
    SignedTransaction m_transaction;
    SubmissionState m_state{SubmissionState::Ready};
    std::optional<ReceiptObservation> m_receipt{};
    std::optional<BlockObservation> m_replacement{};
};

/**
 * @brief Prepare and hash the exact unsigned type-2 preimage with a caller-selected provider.
 * @param expectedChainId Explicit expected chain, not independent network evidence.
 * @param fields Borrowed unsigned fields; calldata is not retained.
 * @param provider Explicitly trusted Ethereum Keccak-256 implementation.
 * @return The owning digest, or the original preparation/provider error.
 * @note Invalid fields never reach the provider. No signer, approval, network or submission
 * is involved. Allocation and exceptional provider failures may throw.
 */
[[nodiscard]] auto deriveSigningDigest(
    const core::UInt256& expectedChainId,
    const transaction::Fields& fields,
    const crypto::KeccakProvider& provider) -> std::expected<SigningDigest, DigestError>;

}
