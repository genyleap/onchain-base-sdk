module;

#include <expected>
#include <functional>
#include <string_view>
#include <variant>

export module onchain.rpc.client;

import onchain.rpc.codec;
import onchain.transport;

export namespace onchain::rpc::client {

/** @brief Local dispatch and completion-boundary failures. */
enum class LocalError {
    InvalidCompletion,
    IdExhausted,
    ResourceExhausted,
    UnexpectedFailure
};

/** @brief Structured failure with conservative delivery evidence. */
struct Failure final {
    std::variant<LocalError, codec::Error, transport::Error> cause{LocalError::UnexpectedFailure};
    transport::Delivery delivery{transport::Delivery::Unknown};
};

/** @brief A correlated remote outcome or a local/transport/protocol failure. */
using Result = std::expected<codec::Reply, Failure>;

/** @brief Owning nonthrowing callback, invoked exactly once after acceptance. */
using Completion = std::move_only_function<void(Result) noexcept>;

/**
 * @brief Compose the experimental codec with a caller-owned transport.
 * @note Each client owns its monotonic ID sequence for one logical session.
 * Serialize calls to submit and destruction. A completion may run inline or on
 * the transport's documented execution context. No callback retains this Client.
 * The caller keeps the transport alive through every accepted completion and
 * prevents ID collisions across clients sharing a multiplexed endpoint.
 */
class Client final {
public:
    /** @brief Start a sequence at firstId; zero denotes an exhausted sequence. */
    explicit Client(transport::Transport& transport, codec::RequestId firstId = {1}) noexcept;

    Client(const Client&) = delete;
    Client& operator=(const Client&) = delete;
    Client(Client&&) = delete;
    Client& operator=(Client&&) = delete;

    /**
     * @brief Encode, validate and submit one request; no implicit retry.
     * @return Assigned ID means accepted, with one terminal completion possibly
     * before return. A failure means not sent and no completion.
     * IDs consumed after preflight are never reused, including on rejection.
     * Allocation failure may throw only before transport acceptance.
     * Options' absolute deadline and cancellation are checked before dispatch
     * and around reply decoding, but cannot preempt bounded synchronous parsing.
     * Method/params are borrowed only during this call.
     */
    [[nodiscard]] auto submit(
        std::string_view method,
        std::string_view params,
        transport::Options options,
        Completion completion) -> std::expected<codec::RequestId, Failure>;

private:
    transport::Transport& m_transport;
    codec::RequestId m_nextId;
};

}
