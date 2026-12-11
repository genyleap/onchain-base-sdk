module;

#include <chrono>
#include <cstddef>
#include <expected>
#include <functional>
#include <stop_token>
#include <string>
#include <string_view>

export module onchain.transport;

export namespace onchain::transport {

/** @brief Monotonic clock for absolute operation deadlines. */
using Clock = std::chrono::steady_clock;

/** @brief Initial per-message upper resource bound, not a wire-protocol limit. */
inline constexpr std::size_t maximumPayloadSize{4 * 1024 * 1024};

/** @brief Default maximum reply size; callers may select a bounded alternative. */
inline constexpr std::size_t defaultReplyLimit{1024 * 1024};

/** @brief Recoverable transport or local validation failure. */
enum class Error {
    EmptyPayload,
    InvalidLimit,
    SizeLimit,
    Cancelled,
    DeadlineExceeded,
    InvalidCompletion,
    Unavailable,
    IoFailure,
    TlsFailure,
    RateLimited,
    InvalidReply,
    RemoteRejected,
    InvalidPayload,
    PeerClosed
};

/** @brief Evidence of delivery, not a statement of remote transaction success. */
enum class Delivery {
    Unknown,
    NotSent,
    ReplyReceived
};

/** @brief Transport failure, with conservative delivery classification by default. */
struct Failure final {
    Error code{Error::Unavailable};
    Delivery delivery{Delivery::Unknown};

    [[nodiscard]] bool operator==(const Failure&) const noexcept = default;
};

/**
 * @brief Per-exchange controls; deadline must be a future monotonic time.
 * @note The stop token shares cancellation state, not caller-owned memory.
 * Reply size must be positive and no greater than maximumPayloadSize.
 */
struct Options final {
    Clock::time_point deadline{};
    std::stop_token cancellation{};
    std::size_t replyLimit{defaultReplyLimit};
};

/** @brief Owning message and operation controls; not a JSON validator or endpoint. */
class Request final {
public:
    /**
     * @brief Validate controls and copy the payload before returning.
     * @note The borrowed payload is used only during this call. Allocation can throw.
     * Explicit now supports deterministic tests; use Clock::now() for real calls.
     */
    [[nodiscard]] static auto create(
        std::string_view payload,
        Options options,
        Clock::time_point now) -> std::expected<Request, Error>;

    /**
     * @brief Revalidate before enqueue/send, and during operation.
     * @note A stop request takes precedence over deadline expiry.
     * A moved-from Request is only for destruction or assignment.
     */
    [[nodiscard]] auto check(Clock::time_point now) const noexcept -> std::expected<void, Error>;

    /** @brief Borrow the payload until this request is moved, assigned or destroyed. */
    [[nodiscard]] std::string_view payload() const& noexcept;
    std::string_view payload() const&& = delete;

    /** @brief Copy the operation controls, including shared cancellation token. */
    [[nodiscard]] Options options() const noexcept;

private:
    Request(std::string payload, Options options) noexcept;

    std::string m_payload;
    Options m_options;
};

/** @brief Owning complete reply bytes, or a classified failure. */
using Result = std::expected<std::string, Failure>;

/**
 * @brief Validate a complete reply before copying it to owning storage.
 * @note A backend must additionally cap receive buffers during I/O. A late or
 * malformed complete reply has ReplyReceived evidence, not proof of execution.
 * Borrowed payload is used only within the call. Allocation can throw.
 */
[[nodiscard]] auto acceptReply(
    const Request& request,
    std::string_view payload,
    Clock::time_point now) -> Result;

/** @brief Owning, nonthrowing completion callback; invoked at most once per exchange. */
using Completion = std::move_only_function<void(Result) noexcept>;

/**
 * @brief Asynchronous message exchange on an explicitly configured endpoint.
 * @note Adapter implementations own accepted requests/callbacks through terminal
 * completion, bound queues and reads, and document scheduling/concurrency/shutdown.
 * No implicit retry, redirect, or endpoint selection is authorized by this contract.
 */
class Transport {
public:
    virtual ~Transport() = default;

    /**
     * @brief Transfer ownership of one request and callback to the adapter.
     * @return Success means accepted; exactly one terminal callback follows (possibly
     * inline). An error means definitely not sent and no callback. Check callback
     * presence and request controls before acceptance. Never block awaiting I/O.
     * Allocation may throw only before acceptance; no exception after acceptance.
     * Caller keeps adapter and callback-captured external state alive through
     * completion; use owning captures for deferred work. No automatic retries.
     */
    [[nodiscard]] virtual auto submit(Request request, Completion completion)
        -> std::expected<void, Error> = 0;
};

}
