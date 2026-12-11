module;

#include <cstddef>
#include <cstdint>
#include <expected>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

export module onchain.evm.transaction.rpc;

import onchain.core;
import onchain.evm.transaction.signing;
import onchain.rpc.client;
import onchain.rpc.codec;
import onchain.transport;

export namespace onchain::evm::transaction::rpc {

/** @brief Upper bound on decoded eth_call return data. */
inline constexpr std::size_t maximumReturnDataSize{64 * 1024};

/** @brief Local simulation contract failures. */
enum class Error {
    ChainMismatch,
    InvalidPreimage,
    InvalidChainReply,
    InvalidCallReply,
    InvalidState
};

/** @brief Preserve transport/protocol, remote, and evidence-recording failures. */
using Failure = std::variant<
    Error,
    onchain::rpc::client::Failure,
    onchain::rpc::codec::RemoteError,
    signing::ApprovalError>;

/** @brief Successful read-only call and its owning return data, not transaction validity. */
struct SimulationResult final {
    signing::SimulationEvidence evidence;
    std::vector<std::uint8_t> output;
};

/** @brief Caller-driven simulation session phase. */
enum class State {
    Ready,
    ChainPending,
    CallPending,
    Complete,
    Failed
};

/**
 * @brief Read-only eth_chainId then block-hash-pinned eth_call for one immutable capture.
 * @note Caller keeps Client/transport alive through completion and drives transport progress.
 * Use only a serialized single-thread execution context, including completion callbacks;
 * no internal synchronization or background worker. A callback owns its pending state,
 * not the session or Client. Destruction abandons local observation, not transport I/O.
 * No retries, fallback to latest, signer invocation or submission. Provider must honor
 * EIP-1898 requireCanonical; block height is caller-attested, not independently checked.
 * Success means a non-reverted call, not nonce, affordability, semantic or finality proof.
 * Caller must inspect output and explicitly approve separately.
 */
class SimulationSession final {
public:
    [[nodiscard]] static auto create(
        onchain::rpc::client::Client& client,
        const signing::PreparedTransaction& prepared,
        const signing::BlockObservation& block,
        transport::Options options) -> std::expected<std::unique_ptr<SimulationSession>, Error>;

    SimulationSession(const SimulationSession&) = delete;
    auto operator=(const SimulationSession&) -> SimulationSession& = delete;

    /**
     * @brief Dispatch the next request or consume a completed result.
     * @return Empty optional while pending, one owning result at completion, or terminal failure.
     * @note Call again only after the previous transport operation is drained. Same absolute
     * deadline/cancellation controls apply to both requests; allocation may throw.
     */
    [[nodiscard]] auto advance() -> std::expected<std::optional<SimulationResult>, Failure>;

    [[nodiscard]] auto state() const noexcept -> State;

private:
    struct Pending final {
        std::optional<onchain::rpc::client::Result> result;
    };

    SimulationSession(
        onchain::rpc::client::Client& client,
        const signing::PreparedTransaction& prepared,
        const signing::BlockObservation& block,
        transport::Options options,
        std::string params) noexcept;

    [[nodiscard]] auto dispatch(std::string_view method, std::string_view params, State next)
        -> std::expected<void, Failure>;

    onchain::rpc::client::Client& m_client;
    signing::PreparedTransaction m_prepared;
    signing::BlockObservation m_block;
    transport::Options m_options;
    std::string m_params;
    State m_state{State::Ready};
    std::shared_ptr<Pending> m_pending{};
};

/** @brief Local RPC submission contract failure, distinct from remote delivery evidence. */
enum class SubmissionRpcError {
    InvalidState,
    InvalidChainReply,
    ChainMismatch,
    InvalidAcknowledgement
};

using SubmissionRpcFailure = std::variant<
    SubmissionRpcError,
    onchain::rpc::client::Failure,
    onchain::rpc::codec::RemoteError,
    signing::SubmissionError,
    signing::ApprovalError>;

enum class SubmissionPhase {
    Ready,
    ChainPending,
    SubmissionPending,
    Complete,
    Failed
};

/**
 * @brief Explicit caller-driven, single-attempt RPC dispatch for a signed transaction.
 * @note Exclusively borrow Client and tracker for the session; both must outlive it.
 * Serialize session, tracker and transport access on one thread, including callbacks.
 * The caller must persist the exact signed identity before calling advance, supply
 * fresh authenticated block observations and explicitly authorize both dispatch steps.
 * The chain query is read-only; only its matching result permits one send attempt.
 * No retry, nonce changes, signing or durable journal. Remote errors, invalid replies
 * and uncertain delivery do not prove the transaction was not sent.
 * Destruction abandons I/O and conservatively records NotSent before the write or
 * Unknown after dispatch if its outcome was not consumed. Pending callbacks own
 * only their result storage. The transport still needs to be drained.
 */
class SubmissionSession final {
public:
    SubmissionSession(
        onchain::rpc::client::Client& client,
        signing::SubmissionTracker& tracker,
        transport::Options options) noexcept;

    ~SubmissionSession() noexcept;

    SubmissionSession(const SubmissionSession&) = delete;
    auto operator=(const SubmissionSession&) -> SubmissionSession& = delete;

    /**
     * @brief Reserve/check chain, dispatch once, or consume the correlated outcome.
     * @note current and decision are checked before both dispatches; ignored when
     * consuming the already attempted write. Advance after the transport is drained.
     * A matching acknowledgement is returned once, not evidence of inclusion.
     * Local allocation exceptions may propagate; no accepted operation is retried.
     */
    [[nodiscard]] auto advance(
        const signing::BlockObservation& current,
        signing::SubmissionDecision decision)
        -> std::expected<std::optional<signing::TransactionHash>, SubmissionRpcFailure>;

    [[nodiscard]] auto phase() const noexcept -> SubmissionPhase;

private:
    struct Pending final {
        std::optional<onchain::rpc::client::Result> result;
    };

    using Result = std::expected<std::optional<signing::TransactionHash>, SubmissionRpcFailure>;

    [[nodiscard]] auto dispatch(std::string_view method, std::string_view params)
        -> std::expected<void, onchain::rpc::client::Failure>;

    [[nodiscard]] auto settle(const signing::SubmissionEvidence& evidence) noexcept
        -> std::expected<void, signing::SubmissionError>;

    [[nodiscard]] auto fail(
        SubmissionRpcFailure failure,
        const signing::SubmissionEvidence& evidence) -> Result;

    onchain::rpc::client::Client& m_client;
    signing::SubmissionTracker& m_tracker;
    transport::Options m_options;
    SubmissionPhase m_phase{SubmissionPhase::Ready};
    std::shared_ptr<Pending> m_pending{};
};

/** @brief Preserve journal failure separately from existing RPC submission failures. */
using JournaledSubmissionFailure = std::variant<SubmissionRpcFailure, signing::JournalError>;

/**
 * @brief Opt-in journal-gated submission; no request before durable reservation succeeds.
 * @note Exclusively borrow journal, Client and tracker, which must outlive this session.
 * Serialize access; journal must not reenter the session or mutate the borrowed owners.
 * One synchronous reservation before the first RPC. Journal failure or exception
 * is terminal locally, including unknown commit. Never release a reservation
 * automatically, even when the subsequent write is definitely not sent.
 * No default persistence, credentials, retry or storage durability proof.
 */
class JournaledSubmissionSession final {
public:
    JournaledSubmissionSession(
        onchain::rpc::client::Client& client,
        signing::SubmissionTracker& tracker,
        signing::AttemptJournal& journal,
        transport::Options options) noexcept;

    JournaledSubmissionSession(const JournaledSubmissionSession&) = delete;
    auto operator=(const JournaledSubmissionSession&) -> JournaledSubmissionSession& = delete;

    /** @brief Require explicit authorization and reserve before delegating to SubmissionSession. */
    [[nodiscard]] auto advance(
        signing::BlockObservation current,
        signing::SubmissionDecision decision)
        -> std::expected<std::optional<signing::TransactionHash>, JournaledSubmissionFailure>;

    [[nodiscard]] auto phase() const noexcept -> SubmissionPhase;

private:
    using Result =
        std::expected<std::optional<signing::TransactionHash>, JournaledSubmissionFailure>;

    signing::SubmissionTracker& m_tracker;
    signing::AttemptJournal& m_journal;
    transport::Options m_options;
    SubmissionSession m_session;
    bool m_reserved{};
    bool m_failed{};
};

/** @brief Read-only reconciliation failures. */
enum class ObservationError {
    InvalidState,
    ChainMismatch,
    InvalidChainReply,
    InvalidReceipt,
    HashMismatch,
    SenderMismatch,
    NoncanonicalReceipt,
    InvalidBlockReply,
    InvalidNonce,
    NonceMismatch
};

using ObservationFailure = std::variant<
    ObservationError,
    onchain::rpc::client::Failure,
    onchain::rpc::codec::RemoteError,
    onchain::rpc::codec::Error>;

/**
 * @brief Provider-attested observations, not proof of absence, finality or retry safety.
 * @note A missing receipt does not imply non-delivery. Nonce is the account transaction
 * count at nonceBlock; it does not identify the transaction that consumed a nonce.
 */
struct ReconciliationObservation final {
    signing::TransactionHash hash;
    core::Address sender;
    std::uint64_t transactionNonce;
    std::optional<signing::ReceiptObservation> receipt;
    signing::BlockObservation nonceBlock;
    std::uint64_t accountNonce;
};

/** @brief Numerical relationship only; never permission to retry or proof of inclusion. */
enum class NonceRelation {
    BelowTransaction,
    EqualToTransaction,
    AboveTransaction
};

/** @brief Local state after applying evidence and account nonce comparison at nonceBlock. */
struct ReconciliationAssessment final {
    signing::SubmissionState state;
    NonceRelation nonceRelation;
};

using ReconciliationFailure = std::variant<ObservationError, signing::SubmissionError>;

/**
 * @brief Validate observation identity and atomically apply it to the original tracker.
 * @note The caller authenticates observations and an optional explicit replacement
 * block. A missing receipt never clears inclusion. Nonce comparison does not change
 * the tracker state. No network, retry, allocation or retained borrowed values.
 * Serialize with the tracker; do not call while a submission session owns it.
 */
[[nodiscard]] auto applyReconciliation(
    signing::SubmissionTracker& tracker,
    const ReconciliationObservation& observation,
    const std::optional<signing::BlockObservation>& replacement = std::nullopt) noexcept
    -> std::expected<ReconciliationAssessment, ReconciliationFailure>;

enum class ObservationPhase {
    Ready,
    ChainPending,
    ReceiptPending,
    ReceiptBlockPending,
    NonceBlockPending,
    NoncePending,
    Complete,
    Failed
};

/**
 * @brief Read-only receipt and block-pinned nonce observations for one signed identity.
 * @note Same-thread caller-driven progress; Client/transport outlive the session.
 * Checks chain, receipt hash/sender, receipt block and caller-selected nonce block
 * against provider responses, then reads the nonce using requireCanonical.
 * No tracker mutation, retry, write or independent canonicality proof. Observations
 * span separate requests and may become stale or inconsistent during a reorg.
 */
class ReconciliationSession final {
public:
    ReconciliationSession(
        onchain::rpc::client::Client& client,
        const signing::SignedTransaction& transaction,
        const signing::BlockObservation& nonceBlock,
        transport::Options options) noexcept;

    ReconciliationSession(const ReconciliationSession&) = delete;
    auto operator=(const ReconciliationSession&) -> ReconciliationSession& = delete;

    /** @brief Advance after transport drain; return the owning observation once. */
    [[nodiscard]] auto advance()
        -> std::expected<std::optional<ReconciliationObservation>, ObservationFailure>;

    [[nodiscard]] auto phase() const noexcept -> ObservationPhase;

private:
    struct Pending final {
        std::optional<onchain::rpc::client::Result> result;
    };

    [[nodiscard]] auto dispatch(
        std::string_view method,
        std::string_view params,
        ObservationPhase phase) -> std::expected<void, ObservationFailure>;

    onchain::rpc::client::Client& m_client;
    signing::SignedTransaction m_transaction;
    signing::BlockObservation m_nonceBlock;
    transport::Options m_options;
    std::optional<signing::ReceiptObservation> m_receipt{};
    ObservationPhase m_phase{ObservationPhase::Ready};
    std::shared_ptr<Pending> m_pending{};
};

/**
 * @brief Read-only restart observation from an authenticated recovery record.
 * @note Owns only passive identity, not signed wire or approval. Same serialized
 * progress and transport lifetime contract as ReconciliationSession. The caller
 * authenticates the persisted record; its checksum alone does not prove provenance.
 * No dispatch authority, retry decision, or tracker reconstruction is returned.
 */
class RecoveryObservationSession final {
public:
    RecoveryObservationSession(
        onchain::rpc::client::Client& client,
        const signing::RecoveryRecord& record,
        const signing::BlockObservation& nonceBlock,
        transport::Options options) noexcept;

    RecoveryObservationSession(const RecoveryObservationSession&) = delete;
    auto operator=(const RecoveryObservationSession&) -> RecoveryObservationSession& = delete;

    [[nodiscard]] auto advance()
        -> std::expected<std::optional<ReconciliationObservation>, ObservationFailure>;

    [[nodiscard]] auto phase() const noexcept -> ObservationPhase;

private:
    struct Pending final {
        std::optional<onchain::rpc::client::Result> result;
    };

    [[nodiscard]] auto dispatch(
        std::string_view method,
        std::string_view params,
        ObservationPhase phase) -> std::expected<void, ObservationFailure>;

    onchain::rpc::client::Client& m_client;
    signing::RecoveryIdentity m_identity;
    signing::BlockObservation m_nonceBlock;
    transport::Options m_options;
    std::optional<signing::ReceiptObservation> m_receipt{};
    ObservationPhase m_phase{ObservationPhase::Ready};
    std::shared_ptr<Pending> m_pending{};
};

}
