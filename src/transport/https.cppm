module;

#include <cstdint>
#include <expected>
#include <memory>
#include <string>
#include <string_view>

export module onchain.transport.https;

import onchain.transport;
import onchain.transport.http;

export namespace onchain::transport {

/** @brief Routing address (empty only for createResolved) and authenticated DNS identity. */
struct HttpsEndpoint final {
    std::string address{};
    std::string hostname{};
    std::string target{"/"};
    std::uint16_t port{443};
    std::string caFile{};
};

/** @brief Factory validation or TLS setup error. */
enum class HttpsError {
    InvalidEndpoint,
    TrustConfiguration
};

/**
 * @brief Experimental one-exchange HTTPS transport driven by the caller.
 * @note Explicit numeric routing or opt-in system name resolution. No redirect,
 * proxy, application retry or connection reuse. DNS mode may use an internal
 * provider resolver worker; the system lookup itself is not hard-deadline bounded.
 * Serialize all calls on one thread. Regularly call poll() to progress I/O,
 * cancellation and deadlines. Keep the adapter alive until completion; do not
 * destroy it or call poll() recursively from a callback. No SDK-owned I/O worker.
 * Drain before destruction; destruction defensively cancels and drains outstanding
 * socket operations, and may invoke their terminal callback. A cancelled DNS
 * lookup can outlive its completion; destruction may wait for the native resolver.
 */
class HttpsTransport final : public Transport {
public:
    /** @brief Validate endpoint, establish trust configuration; may allocate. */
    [[nodiscard]] static auto create(HttpsEndpoint endpoint)
        -> std::expected<std::unique_ptr<HttpsTransport>, HttpsError>;

    /**
     * @brief Explicitly enable asynchronous system resolution of hostname.
     * @note Address must be empty. Retain at most 16 resolved endpoints, try
     * TCP candidates before any TLS/application write, never retry a POST.
     * Cancellation completes on poll; another submission is refused until
     * an outstanding cancelled native lookup has drained.
     */
    [[nodiscard]] static auto createResolved(HttpsEndpoint endpoint)
        -> std::expected<std::unique_ptr<HttpsTransport>, HttpsError>;

    ~HttpsTransport() override;
    HttpsTransport(const HttpsTransport&) = delete;
    HttpsTransport& operator=(const HttpsTransport&) = delete;

    /**
     * @brief Compare the immutable configured RPC destination against caller policy.
     * @param hostname Independently selected TLS DNS identity (ASCII case-insensitive).
     * @param port Exact approved destination port.
     * @param target Exact approved origin-form target, including any query bytes.
     * @return True only when all three configured values match.
     * @note No I/O, URL normalization, credential disclosure or completed-handshake
     * evidence. The caller selects the trust roots and must reject a mismatch
     * before dispatch. A match does not authenticate a service or grant approval.
     */
    [[nodiscard]] auto matchesEndpoint(std::string_view hostname, std::uint16_t port,
        std::string_view target) const noexcept -> bool;

    /** @brief Accept at most one operation, with no blocking network I/O. */
    [[nodiscard]] auto submit(Request request, Completion completion)
        -> std::expected<void, Error> override;

    /** @brief Progress pending I/O and invoke a terminal callback when ready. */
    void poll() noexcept;

    /** @brief Request cancellation of the accepted exchange, if any. */
    void cancel() noexcept;

    /** @brief True when no accepted exchange or draining native lookup remains. */
    [[nodiscard]] bool idle() const noexcept;

private:
    struct Impl;
    [[nodiscard]] static auto createImpl(HttpsEndpoint endpoint, bool resolve)
        -> std::expected<std::unique_ptr<HttpsTransport>, HttpsError>;
    explicit HttpsTransport(std::unique_ptr<Impl> impl) noexcept;

    std::unique_ptr<Impl> m_impl;
};

/** @brief Explicit routing and TLS identity; request owns its origin-form target. */
struct HttpsOrigin final {
    std::string address{};
    std::string hostname{};
    std::uint16_t port{443};
    std::string caFile{};
};

/** @brief Experimental HTTP exchange adapter using the existing HTTPS engine.
 * @note Same serialization, polling, lifetime, DNS and shutdown contract as
 * HttpsTransport. Final status and parsed initial header occurrences are
 * returned, including non-2xx. Provider may group repeated names; no loss of
 * occurrences or same-name order. Identity content encoding only; explicit length,
 * bodyless or single HTTP/1.1 chunked framing. Returned body is dechunked;
 * fields are observations of initial headers, not a reserializable wire message.
 * No other transfer codings, trailers, upgrade or interim responses.
 * No redirect, retry, proxy, connection reuse or automatic payment.
 */
class HttpsHttpTransport final : public http::Transport {
public:
    /** @brief Numeric routing address required; validate TLS identity. */
    [[nodiscard]] static auto create(HttpsOrigin origin)
        -> std::expected<std::unique_ptr<HttpsHttpTransport>, HttpsError>;

    /** @brief Explicitly opt into asynchronous system DNS; address must be empty. */
    [[nodiscard]] static auto createResolved(HttpsOrigin origin)
        -> std::expected<std::unique_ptr<HttpsHttpTransport>, HttpsError>;

    ~HttpsHttpTransport() override;
    HttpsHttpTransport(const HttpsHttpTransport&) = delete;
    HttpsHttpTransport& operator=(const HttpsHttpTransport&) = delete;

    /** @brief Accept at most one operation, with no blocking network I/O. */
    [[nodiscard]] auto submit(http::Request request, http::Completion completion)
        -> std::expected<void, Error> override;

    /** @brief Match the immutable configured TLS DNS identity and destination port.
     * @note ASCII case-insensitive DNS comparison; not evidence of a completed handshake.
     * The caller still selects the trust configuration.
     */
    [[nodiscard]] bool matchesOrigin(std::string_view hostname, std::uint16_t port) const noexcept;

    /** @brief Progress I/O and deliver a terminal callback. */
    void poll() noexcept;

    /** @brief Cancel the accepted exchange, if any. */
    void cancel() noexcept;

    /** @brief No accepted exchange or draining native lookup remains. */
    [[nodiscard]] bool idle() const noexcept;

private:
    struct Impl;
    [[nodiscard]] static auto createImpl(HttpsOrigin origin, bool resolve)
        -> std::expected<std::unique_ptr<HttpsHttpTransport>, HttpsError>;
    explicit HttpsHttpTransport(std::unique_ptr<Impl> impl) noexcept;

    std::unique_ptr<Impl> m_impl;
};

}
