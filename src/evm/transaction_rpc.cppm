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

}
