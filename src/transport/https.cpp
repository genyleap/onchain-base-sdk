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
#include <boost/asio/ip/address.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/ssl.hpp>
#include <boost/beast/core/flat_buffer.hpp>
#include <boost/beast/http.hpp>
#include <boost/beast/ssl.hpp>
#include <boost/system/error_code.hpp>
#include <openssl/ssl.h>
#include <openssl/x509v3.h>

module onchain.transport.https;

namespace onchain::transport {

namespace {

namespace net = boost::asio;

namespace ssl = net::ssl;

namespace beast = boost::beast;

namespace http = beast::http;

using net::ip::tcp;

using boost::system::error_code;

constexpr std::size_t headerLimit{16 * 1024};

constexpr std::size_t bufferLimit{64 * 1024};

enum class Stage {
    Connect,
    Handshake,
    Write,
    Header,
    Body,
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

struct Exchange final {
    Request request;
    Completion completion;
    ssl::stream<tcp::socket> stream;
    http::request<http::string_body> outgoing;
    http::response_parser<http::string_body> incoming;
    beast::flat_buffer buffer{bufferLimit};
    Stage stage{Stage::Connect};
    Delivery delivery{Delivery::NotSent};
    bool pending{};
    std::optional<Result> result{};

    Exchange(
        net::io_context& io,
        ssl::context& context,
        const HttpsEndpoint& endpoint,
        Request value,
        Completion callback)
        : request(std::move(value)), completion(std::move(callback)), stream(io, context)
    {
        incoming.header_limit(headerLimit);
        incoming.body_limit(request.options().replyLimit);
        outgoing.version(11);
        outgoing.method(http::verb::post);
        outgoing.target(endpoint.target);
        auto host = endpoint.hostname;
        if (endpoint.port != 443) {
            host += ":" + std::to_string(endpoint.port);
        }
        outgoing.set(http::field::host, host);
        outgoing.set(http::field::content_type, "application/json");
        outgoing.set(http::field::accept_encoding, "identity");
        outgoing.keep_alive(false);
        outgoing.body() = request.payload();
        outgoing.prepare_payload();
    }

    void closeSocket() noexcept
    {
        error_code ignored{};
        stream.next_layer().cancel(ignored);
        stream.next_layer().close(ignored);
    }

    void fail(Error code) noexcept
    {
        if (!result) {
            result.emplace(std::unexpected{Failure{code, delivery}});
            stage = Stage::Done;
            closeSocket();
        }
    }

    void received() noexcept
    {
        delivery = Delivery::ReplyReceived;
        try {
            const auto& message = incoming.get();
            const auto status = message.result_int();
            if (status == 429) {
                fail(Error::RateLimited);
            } else if (status < 200 || status >= 300) {
                fail(Error::RemoteRejected);
            } else if (const auto encoding = message[http::field::content_encoding];
                       !encoding.empty() && encoding != "identity") {
                fail(Error::InvalidReply);
            } else {
                result.emplace(acceptReply(request, message.body(), Clock::now()));
                stage = Stage::Done;
                closeSocket();
            }
        } catch (...) {
            fail(Error::IoFailure);
        }
    }

    void advance(const error_code& error, Stage next, Error code) noexcept
    {
        pending = false;
        if (result) {
            return;
        }
        if (error) {
            fail(
                error == http::error::body_limit || error == http::error::header_limit
                    ? Error::SizeLimit
                    : code);
            return;
        }
        if (const auto valid = request.check(Clock::now()); !valid) {
            if ((next == Stage::Body || next == Stage::Done) && incoming.is_done()) {
                delivery = Delivery::ReplyReceived;
            }
            fail(valid.error());
            return;
        }
        if (next == Stage::Body) {
            // Never accept an EOF-delimited response; require authenticated complete framing.
            if (incoming.need_eof()) {
                fail(Error::InvalidReply);
            } else if (incoming.is_done()) {
                received();
            } else {
                stage = next;
            }
        } else if (next == Stage::Done) {
            if (incoming.is_done()) {
                received();
            } else {
                fail(Error::InvalidReply);
            }
        } else {
            stage = next;
        }
    }

    void start(const tcp::endpoint& destination)
    {
        pending = true;
        switch (stage) {
        case Stage::Connect:
            stream.next_layer().async_connect(destination, [this](error_code error) noexcept {
                advance(error, Stage::Handshake, Error::IoFailure);
            });
            break;
        case Stage::Handshake:
            stream.async_handshake(ssl::stream_base::client, [this](error_code error) noexcept {
                advance(error, Stage::Write, Error::TlsFailure);
            });
            break;
        case Stage::Write:
            delivery = Delivery::Unknown;
            http::async_write(stream, outgoing, [this](error_code error, std::size_t) noexcept {
                advance(error, Stage::Header, Error::IoFailure);
            });
            break;
        case Stage::Header:
            http::async_read_header(
                stream, buffer, incoming, [this](error_code error, std::size_t) noexcept {
                    advance(error, Stage::Body, Error::InvalidReply);
                });
            break;
        case Stage::Body:
            http::async_read(
                stream, buffer, incoming, [this](error_code error, std::size_t) noexcept {
                    advance(error, Stage::Done, Error::InvalidReply);
                });
            break;
        case Stage::Done:
            pending = false;
            break;
        }
    }
};

}

struct HttpsTransport::Impl final {
    HttpsEndpoint endpoint;
    tcp::endpoint destination;
    net::io_context io{};
    ssl::context context{ssl::context::tls_client};
    std::unique_ptr<Exchange> exchange{};
    bool closing{};

    Impl(HttpsEndpoint value, tcp::endpoint route) : endpoint(std::move(value)), destination(route)
    {
    }
};

HttpsTransport::HttpsTransport(std::unique_ptr<Impl> impl) noexcept : m_impl(std::move(impl))
{
}

HttpsTransport::~HttpsTransport()
{
    // The contract requires the owner to drain accepted work before destruction.
    // Close and drain any outstanding native handler before releasing its buffers.
    m_impl->closing = true;
    if (m_impl->exchange) {
        cancel();
        while (m_impl->exchange) {
            poll();
        }
    }
}

auto HttpsTransport::create(HttpsEndpoint endpoint)
    -> std::expected<std::unique_ptr<HttpsTransport>, HttpsError>
{
    if (endpoint.address.empty() || endpoint.address.size() > 64 ||
        endpoint.address.find('\0') != std::string::npos || endpoint.port == 0 ||
        !validHostname(endpoint.hostname) || !validTarget(endpoint.target) ||
        endpoint.caFile.find('\0') != std::string::npos) {
        return std::unexpected{HttpsError::InvalidEndpoint};
    }
    error_code error{};
    const auto address = net::ip::make_address(endpoint.address, error);
    if (error) {
        return std::unexpected{HttpsError::InvalidEndpoint};
    }
    const auto port = endpoint.port;
    auto impl = std::make_unique<Impl>(std::move(endpoint), tcp::endpoint{address, port});
    if (SSL_CTX_set_min_proto_version(impl->context.native_handle(), TLS1_2_VERSION) != 1) {
        return std::unexpected{HttpsError::TrustConfiguration};
    }
    impl->context.set_verify_mode(ssl::verify_peer, error);
    if (error) {
        return std::unexpected{HttpsError::TrustConfiguration};
    }
    if (impl->endpoint.caFile.empty()) {
        impl->context.set_default_verify_paths(error);
    } else {
        impl->context.load_verify_file(impl->endpoint.caFile, error);
    }
    if (error) {
        return std::unexpected{HttpsError::TrustConfiguration};
    }
    return std::unique_ptr<HttpsTransport>(new HttpsTransport(std::move(impl)));
}

auto HttpsTransport::submit(Request request, Completion completion) -> std::expected<void, Error>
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
    auto exchange = std::make_unique<Exchange>(
        m_impl->io, m_impl->context, m_impl->endpoint, std::move(request), std::move(completion));
    auto* handle = exchange->stream.native_handle();
    const auto* host = m_impl->endpoint.hostname.c_str();
    SSL_set_hostflags(handle, X509_CHECK_FLAG_NO_PARTIAL_WILDCARDS);
    if (SSL_set_tlsext_host_name(handle, host) != 1 || SSL_set1_host(handle, host) != 1) {
        return std::unexpected{Error::TlsFailure};
    }
    m_impl->exchange = std::move(exchange);
    return {};
}

void HttpsTransport::poll() noexcept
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

void HttpsTransport::cancel() noexcept
{
    if (m_impl->exchange) {
        m_impl->exchange->fail(Error::Cancelled);
    }
}

bool HttpsTransport::idle() const noexcept
{
    return !m_impl->exchange;
}

}
