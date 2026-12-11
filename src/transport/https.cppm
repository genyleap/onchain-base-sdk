module;

#include <cstdint>
#include <expected>
#include <memory>
#include <string>

export module onchain.transport.https;

import onchain.transport;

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

}
