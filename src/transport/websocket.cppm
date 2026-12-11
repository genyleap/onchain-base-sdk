module;

#include <cstdint>
#include <expected>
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

}
