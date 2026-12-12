module;

#include <QByteArray>
#include <QUuid>

#include <cstdint>
#include <expected>
#include <functional>
#include <variant>

export module onchain.adapters.qt.signer;

import onchain.crypto;
import onchain.evm.transaction.signing;

export namespace onchain::adapters::qt::signer {

namespace signing = onchain::evm::transaction::signing;

/**
 * @brief Owning binary view of the exact approved capture for an external Qt integration.
 * @note All arrays contain raw bytes, not hex or text. Chain and digest are 32 bytes;
 * sender is 20 bytes, blockHash is 32 bytes. Block evidence is caller-attested.
 */
struct Request final {
    QByteArray preimage;
    QByteArray digest;
    QByteArray chain;
    QByteArray sender;
    std::uint64_t blockNumber{};
    QByteArray blockHash;
};

/** @brief External compact r || s (64 bytes) and recovery parity (0 or 1). */
struct Reply final {
    QByteArray compact;
    int parity{};
};

using Callback = std::move_only_function<
    std::expected<Reply, signing::SignerError>(Request)>;

/**
 * @brief Optional synchronous Qt boundary for a caller-owned signing implementation.
 * @note No key storage, signing algorithm, network, retries or event-loop scheduling.
 * Serialize calls on the callback's required thread; no recursive calls. The callback
 * receives owned values and must independently enforce custody and authorization.
 * Return owning compact data, not QByteArray::fromRawData over expired storage.
 * Exceptions from the callback propagate; an ambiguous outcome must be reconciled.
 * Use VerifiedSignature::request for current-block and recovered-address verification.
 */
class ExternalSigner final : public signing::Signer {
public:
    explicit ExternalSigner(Callback callback);

    [[nodiscard]] auto sign(const signing::ApprovedTransaction& approved)
        -> std::expected<crypto::Signature, signing::SignerError> override;

private:
    Callback m_callback;
};

/** @brief Caller-correlated request; the identifier is not an authorization token. */
struct AsyncRequest final {
    QUuid id;
    Request request;
};

/** @brief Owning response correlated by the external integration. */
struct AsyncReply final {
    QUuid id;
    std::expected<Reply, signing::SignerError> result;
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

using AsyncFailure = std::variant<AsyncError, signing::SigningError>;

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
    explicit AsyncSession(signing::ApprovedTransaction approved, QUuid id) noexcept;
    AsyncSession(const AsyncSession&) = delete;
    auto operator=(const AsyncSession&) -> AsyncSession& = delete;

    /** @brief Validate the current block and digest before releasing one owning request. */
    [[nodiscard]] auto begin(
        signing::BlockObservation current, const crypto::KeccakProvider& keccak)
        -> std::expected<AsyncRequest, AsyncFailure>;

    /**
     * @brief Consume one correlated response, recheck the block/digest and recover the address.
     * @note No external signer invocation. Exceptions after handoff leave reconciliation required.
     * A trusted explicit rejection is terminal; every other failure after handoff is ambiguous.
     */
    [[nodiscard]] auto complete(
        const AsyncReply& reply, signing::BlockObservation current,
        const crypto::KeccakProvider& keccak, const crypto::RecoveryProvider& recovery)
        -> std::expected<signing::VerifiedSignature, AsyncFailure>;

    /** @brief Abandon locally; no remote cancellation or proof of non-signing. */
    void cancel() noexcept;

    /** @brief Current phase; RequiresReconciliation must not trigger an automatic retry. */
    [[nodiscard]] auto phase() const noexcept -> AsyncPhase;

private:
    signing::ApprovedTransaction m_approved;
    QUuid m_id;
    AsyncPhase m_phase{AsyncPhase::Ready};
};

}
