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

}
