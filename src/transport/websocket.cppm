module;

#include <cstdint>
#include <expected>
#include <functional>
#include <string_view>
#include <memory>
#include <string>

export module onchain.transport.websocket;

import onchain.transport;

export namespace onchain::transport {

/** @brief Explicit numeric route and authenticated WSS hostname. */
struct WssEndpoint final {
    std::string address{};
    std::string hostname{};
    std::string target{"/"};
    std::uint16_t port{443};
    std::string caFile{};
};

/** @brief Endpoint or trust configuration failure. */
enum class WssError {
    InvalidEndpoint,
    TrustConfiguration
};

/**
 * @brief Experimental caller-polled, one-shot WSS text exchange.
 * @note One connection per request; first complete text message is the reply.
 * Not a persistent session, subscription or notification dispatcher.
 * No DNS lookup, proxy, redirect, retry, compression or connection reuse.
 * Serialize calls on one thread; regularly poll for progress and cancellation.
 * Keep callback captures valid; do not destroy or recursively poll from callbacks.
 * Drain before destruction. Defensive destruction cancels and may invoke completion.
 */
class WssTransport final : public Transport {
public:
    /** @brief Configure mandatory TLS trust and an explicit numeric route. */
    [[nodiscard]] static auto create(WssEndpoint endpoint)
        -> std::expected<std::unique_ptr<WssTransport>, WssError>;

    ~WssTransport() override;
    WssTransport(const WssTransport&) = delete;
    WssTransport& operator=(const WssTransport&) = delete;

    /** @brief Accept a single owned exchange without starting network I/O. */
    [[nodiscard]] auto submit(Request request, Completion completion)
        -> std::expected<void, Error> override;

    /** @brief Progress native I/O and terminal callback. */
    void poll() noexcept;

    /** @brief Cancel the accepted exchange. */
    void cancel() noexcept;

    /** @brief True when no accepted exchange remains. */
    [[nodiscard]] bool idle() const noexcept;

private:
    struct Impl;

    explicit WssTransport(std::unique_ptr<Impl> impl) noexcept;

    std::unique_ptr<Impl> m_impl;
};

/** @brief State of a single logical connection; terminal states cannot reopen. */
enum class SessionState {
    Idle,
    Connecting,
    Open,
    Closing,
    Closed,
    Failed
};

/** @brief Completion of connect, send or close; send success is local write evidence. */
using SessionStatus = std::expected<void, Failure>;

/** @brief Owning nonthrowing status completion. */
using SessionCompletion = std::move_only_function<void(SessionStatus) noexcept>;

/**
 * @brief Experimental persistent, caller-polled WSS text session.
 * @note Numeric route, verified TLS, no compression, DNS, reconnect or replay.
 * Serialize access on one thread; at most one accepted operation total.
 * Send and receive are independent sequential operations; no RPC correlation.
 * Options replyLimit is validated for every operation and applies only to receive.
 * All I/O and callbacks progress through poll; no recursive poll or destruction
 * from callbacks. Callback may start a subsequent operation if state permits.
 * Cancellation, expiry and failed I/O terminate the connection, not just the
 * operation. Drain before destruction; destructor may invoke completion.
 */
class WssSession final {
public:
    /** @brief Configure endpoint and mandatory TLS verification; no network I/O. */
    [[nodiscard]] static auto create(WssEndpoint endpoint)
        -> std::expected<std::unique_ptr<WssSession>, WssError>;

    ~WssSession();
    WssSession(const WssSession&) = delete;
    WssSession& operator=(const WssSession&) = delete;

    /** @brief Accept a connection operation from Idle only. */
    [[nodiscard]] auto connect(Options options, SessionCompletion completion)
        -> std::expected<void, Error>;

    /** @brief Copy and accept one nonempty UTF-8 message on an open session. */
    [[nodiscard]] auto send(std::string_view payload, Options options, SessionCompletion completion)
        -> std::expected<void, Error>;

    /** @brief Accept one bounded text receive on an open session; empty text is valid. */
    [[nodiscard]] auto receive(Options options, Completion completion)
        -> std::expected<void, Error>;

    /** @brief Accept normal protocol close from Open; no other pending operation. */
    [[nodiscard]] auto close(Options options, SessionCompletion completion)
        -> std::expected<void, Error>;

    /** @brief Progress I/O and deliver terminal operation callbacks. */
    void poll() noexcept;

    /** @brief Abort connection and any accepted operation; never reconnect. */
    void abort() noexcept;

    /** @brief Current logical connection state. */
    [[nodiscard]] SessionState state() const noexcept;

    /** @brief Whether an accepted operation has not yet completed. */
    [[nodiscard]] bool busy() const noexcept;

private:
    struct Impl;

    explicit WssSession(std::unique_ptr<Impl> impl) noexcept;

    std::unique_ptr<Impl> m_impl;
};

}
