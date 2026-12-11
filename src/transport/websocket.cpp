module;

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include <boost/asio/io_context.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/ssl.hpp>
#include <boost/beast/core/flat_buffer.hpp>
#include <boost/beast/core/buffers_to_string.hpp>
#include <boost/beast/websocket.hpp>
#include <boost/beast/websocket/ssl.hpp>
#include <boost/system/error_code.hpp>
#include <openssl/ssl.h>
#include <openssl/x509v3.h>

module onchain.transport.websocket;

namespace onchain::transport {

namespace {

namespace net = boost::asio;

namespace ssl = net::ssl;

namespace beast = boost::beast;

namespace ws = beast::websocket;

using net::ip::tcp;

using boost::system::error_code;

enum class Stage {
    Connect,
    Tls,
    Upgrade,
    Write,
    Read,
    Done
};

bool validHostname(std::string_view name)
{
    if (name.empty() || name.size() > 253 || name.front() == '.' || name.back() == '.') {
        return false;
    }
    while (!name.empty()) {
        const auto dot = name.find('.');
        const auto label = name.substr(0, dot);
        if (label.empty() || label.size() > 63 || label.front() == '-' || label.back() == '-' ||
            !std::ranges::all_of(label, [](char c) {
                return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
                       c == '-';
            })) {
            return false;
        }
        if (dot == std::string_view::npos) {
            break;
        }
        name.remove_prefix(dot + 1);
    }
    return true;
}

bool validTarget(std::string_view target)
{
    return !target.empty() && target.size() <= 2048 && target.front() == '/' &&
           !target.starts_with("//") && std::ranges::all_of(target, [](char c) {
               return c >= 0x21 && c <= 0x7e && c != '#' && c != '\\';
           });
}

[[nodiscard]] bool validUtf8(std::string_view bytes) noexcept
{
    std::size_t index{};
    while (index < bytes.size()) {
        const auto lead = static_cast<unsigned char>(bytes[index++]);
        if (lead <= 0x7fu) {
            continue;
        }

        std::size_t count{};
        std::uint32_t codePoint{};
        std::uint32_t minimum{};
        if (lead >= 0xc2u && lead <= 0xdfu) {
            count = 1;
            codePoint = lead & 0x1fu;
            minimum = 0x80u;
        } else if (lead >= 0xe0u && lead <= 0xefu) {
            count = 2;
            codePoint = lead & 0x0fu;
            minimum = 0x800u;
        } else if (lead >= 0xf0u && lead <= 0xf4u) {
            count = 3;
            codePoint = lead & 0x07u;
            minimum = 0x10000u;
        } else {
            return false;
        }

        if (count > bytes.size() - index) {
            return false;
        }
        for (std::size_t offset{}; offset < count; ++offset) {
            const auto continuation = static_cast<unsigned char>(bytes[index++]);
            if ((continuation & 0xc0u) != 0x80u) {
                return false;
            }
            codePoint = (codePoint << 6u) | (continuation & 0x3fu);
        }
        if (codePoint < minimum || codePoint > 0x10ffffu ||
            (codePoint >= 0xd800u && codePoint <= 0xdfffu)) {
            return false;
        }
    }
    return true;
}

struct Exchange final {
    Request request;
    Completion completion;
    ws::stream<ssl::stream<tcp::socket>, false> stream;
    beast::flat_buffer buffer;
    std::string host;
    std::string target;
    Stage stage{Stage::Connect};
    Delivery delivery{Delivery::NotSent};
    bool pending{};
    std::optional<Result> result{};

    Exchange(
        net::io_context& io,
        ssl::context& context,
        const WssEndpoint& endpoint,
        Request value,
        Completion callback)
        : request(std::move(value)), completion(std::move(callback)), stream(io, context),
          buffer(request.options().replyLimit + 1), host(endpoint.hostname), target(endpoint.target)
    {
        if (endpoint.port != 443) {
            host += ":" + std::to_string(endpoint.port);
        }
        stream.read_message_max(maximumPayloadSize + 1);
        stream.text(true);
    }

    void closeSocket() noexcept
    {
        error_code ignored{};
        stream.next_layer().next_layer().cancel(ignored);
        stream.next_layer().next_layer().close(ignored);
    }

    void fail(Error code) noexcept
    {
        if (!result) {
            result.emplace(std::unexpected{Failure{code, delivery}});
            stage = Stage::Done;
            closeSocket();
        }
    }

    void advance(error_code error, Stage next, Error code) noexcept
    {
        pending = false;
        if (result) {
            return;
        }
        if (error) {
            fail(
                error == ws::error::message_too_big || error == ws::error::buffer_overflow
                    ? Error::SizeLimit
                    : code);
            return;
        }
        if (next == Stage::Done) {
            delivery = Delivery::ReplyReceived;
        }
        if (const auto valid = request.check(Clock::now()); !valid) {
            fail(valid.error());
            return;
        }
        stage = next;
        if (next == Stage::Done) {
            if (!stream.got_text()) {
                fail(Error::InvalidReply);
                return;
            }
            try {
                result.emplace(
                    acceptReply(request, beast::buffers_to_string(buffer.data()), Clock::now()));
                closeSocket();
            } catch (...) {
                fail(Error::IoFailure);
            }
        }
    }

    void start(const tcp::endpoint& destination)
    {
        pending = true;
        switch (stage) {
        case Stage::Connect:
            stream.next_layer().next_layer().async_connect(
                destination, [this](error_code error) noexcept {
                    advance(error, Stage::Tls, Error::IoFailure);
                });
            break;
        case Stage::Tls:
            stream.next_layer().async_handshake(
                ssl::stream_base::client, [this](error_code error) noexcept {
                    advance(error, Stage::Upgrade, Error::TlsFailure);
                });
            break;
        case Stage::Upgrade:
            stream.async_handshake(host, target, [this](error_code error) noexcept {
                advance(error, Stage::Write, Error::InvalidReply);
            });
            break;
        case Stage::Write:
            delivery = Delivery::Unknown;
            stream.async_write(
                net::buffer(request.payload().data(), request.payload().size()),
                [this](error_code error, std::size_t) noexcept {
                    advance(error, Stage::Read, Error::IoFailure);
                });
            break;
        case Stage::Read:
            // One sentinel byte permits a bounded, explicit size rejection before
            // the provider's protocol-error teardown can mask the original cause.
            stream.async_read_some(
                buffer,
                request.options().replyLimit + 1 - buffer.size(),
                [this](error_code error, std::size_t) noexcept {
                    if (!error && !result && buffer.size() > request.options().replyLimit) {
                        pending = false;
                        if (stream.is_message_done()) {
                            delivery = Delivery::ReplyReceived;
                        }
                        fail(Error::SizeLimit);
                        return;
                    }
                    advance(
                        error,
                        stream.is_message_done() ? Stage::Done : Stage::Read,
                        Error::InvalidReply);
                });
            break;
        case Stage::Done:
            pending = false;
            break;
        }
    }
};

}

struct WssTransport::Impl final {
    WssEndpoint endpoint;
    tcp::endpoint destination;
    net::io_context io{};
    ssl::context context{ssl::context::tls_client};
    std::unique_ptr<Exchange> exchange{};
    bool closing{};

    Impl(WssEndpoint value, tcp::endpoint route) : endpoint(std::move(value)), destination(route)
    {
    }
};

WssTransport::WssTransport(std::unique_ptr<Impl> impl) noexcept : m_impl(std::move(impl))
{
}

WssTransport::~WssTransport()
{
    m_impl->closing = true;
    cancel();
    while (m_impl->exchange) {
        poll();
    }
}

auto WssTransport::create(WssEndpoint endpoint)
    -> std::expected<std::unique_ptr<WssTransport>, WssError>
{
    if (endpoint.address.empty() || endpoint.address.size() > 64 ||
        endpoint.address.find('\0') != std::string::npos || endpoint.port == 0 ||
        !validHostname(endpoint.hostname) || !validTarget(endpoint.target) ||
        endpoint.caFile.find('\0') != std::string::npos) {
        return std::unexpected{WssError::InvalidEndpoint};
    }
    error_code error{};
    const auto address = net::ip::make_address(endpoint.address, error);
    if (error) {
        return std::unexpected{WssError::InvalidEndpoint};
    }
    const auto port = endpoint.port;
    auto impl = std::make_unique<Impl>(std::move(endpoint), tcp::endpoint{address, port});
    if (SSL_CTX_set_min_proto_version(impl->context.native_handle(), TLS1_2_VERSION) != 1) {
        return std::unexpected{WssError::TrustConfiguration};
    }
    impl->context.set_verify_mode(ssl::verify_peer, error);
    if (error) {
        return std::unexpected{WssError::TrustConfiguration};
    }
    if (impl->endpoint.caFile.empty()) {
        impl->context.set_default_verify_paths(error);
    } else {
        impl->context.load_verify_file(impl->endpoint.caFile, error);
    }
    if (error) {
        return std::unexpected{WssError::TrustConfiguration};
    }
    return std::unique_ptr<WssTransport>(new WssTransport(std::move(impl)));
}

auto WssTransport::submit(Request request, Completion completion) -> std::expected<void, Error>
{
    if (!completion) {
        return std::unexpected{Error::InvalidCompletion};
    }
    if (const auto valid = request.check(Clock::now()); !valid) {
        return std::unexpected{valid.error()};
    }
    if (m_impl->closing || m_impl->exchange) {
        return std::unexpected{Error::Unavailable};
    }
    if (!validUtf8(request.payload())) {
        return std::unexpected{Error::InvalidPayload};
    }
    auto exchange = std::make_unique<Exchange>(
        m_impl->io, m_impl->context, m_impl->endpoint, std::move(request), std::move(completion));
    auto* handle = exchange->stream.next_layer().native_handle();
    const auto* host = m_impl->endpoint.hostname.c_str();
    SSL_set_hostflags(handle, X509_CHECK_FLAG_NO_PARTIAL_WILDCARDS);
    if (SSL_set_tlsext_host_name(handle, host) != 1 || SSL_set1_host(handle, host) != 1) {
        return std::unexpected{Error::TlsFailure};
    }
    m_impl->exchange = std::move(exchange);
    return {};
}

void WssTransport::poll() noexcept
{
    if (!m_impl->exchange) {
        return;
    }
    auto& exchange = *m_impl->exchange;
    if (const auto valid = exchange.request.check(Clock::now()); !valid) {
        exchange.fail(valid.error());
    }
    if (!exchange.result && !exchange.pending) {
        try {
            exchange.start(m_impl->destination);
        } catch (...) {
            exchange.pending = false;
            exchange.fail(Error::IoFailure);
        }
    }
    m_impl->io.restart();
    m_impl->io.poll();
    if (exchange.result && !exchange.pending) {
        auto completed = std::move(m_impl->exchange);
        auto callback = std::move(completed->completion);
        auto result = std::move(*completed->result);
        completed.reset();
        callback(std::move(result));
    }
}

void WssTransport::cancel() noexcept
{
    if (m_impl->exchange) {
        m_impl->exchange->fail(Error::Cancelled);
    }
}

bool WssTransport::idle() const noexcept
{
    return !m_impl->exchange;
}

}
