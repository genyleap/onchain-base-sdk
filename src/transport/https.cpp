module;

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <memory>
#include <optional>
#include <span>
#include <variant>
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
#include <openssl/crypto.h>
#include <openssl/ssl.h>
#include <openssl/x509v3.h>

module onchain.transport.https;

import onchain.transport.http;

namespace onchain::transport {

namespace {

namespace net = boost::asio;

namespace ssl = net::ssl;

namespace beast = boost::beast;

namespace wire = beast::http;

using net::ip::tcp;

using boost::system::error_code;

static_assert(OPENSSL_VERSION_NUMBER >= 0x30500000L, "OpenSSL 3.5 or newer is required");

constexpr std::uint32_t headerLimit{16 * 1024};

constexpr std::uint32_t httpHeaderLimit{32 * 1024};

constexpr std::size_t bufferLimit{64 * 1024};

constexpr std::size_t maximumRoutes{16};

enum class Stage {
    Resolve,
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

auto sameOrigin(const HttpsEndpoint& endpoint, std::string_view hostname,
    std::uint16_t port) noexcept -> bool
{
    const auto lower = [](char c) {
        return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c;
    };
    return port == endpoint.port &&
           std::ranges::equal(hostname, endpoint.hostname, [&](char a, char b) {
               return lower(a) == lower(b);
           });
}

bool validTarget(std::string_view target)
{
    return !target.empty() && target.size() <= 2048 && target.front() == '/' &&
           !target.starts_with("//") && std::ranges::all_of(target, [](char c) {
               return c >= 0x21 && c <= 0x7e && c != '#' && c != '\\';
           });
}

struct MessageOperation final {
    Request request;
    Completion completion;
    std::optional<Result> result{};
};

struct HttpOperation final {
    http::Request request;
    http::Completion completion;
    std::optional<http::Result> result{};
};

using Operation = std::variant<MessageOperation, HttpOperation>;

struct Exchange final {
    Operation operation;
    ssl::stream<tcp::socket> stream;
    wire::request<wire::string_body> outgoing;
    wire::response_parser<wire::string_body> incoming;
    beast::flat_buffer buffer{bufferLimit};
    Stage stage{Stage::Connect};
    std::array<tcp::endpoint, maximumRoutes> routes{};
    std::size_t routeCount{};
    std::size_t routeIndex{};
    Delivery delivery{Delivery::NotSent};
    bool pending{};
    std::size_t initialFieldCount{};

    Exchange(
        net::io_context& io,
        ssl::context& context,
        const HttpsEndpoint& endpoint,
        Operation value)
        : operation(std::move(value)), stream(io, context)
    {
        incoming.header_limit(
            std::holds_alternative<HttpOperation>(operation) ? httpHeaderLimit : headerLimit);
        incoming.body_limit(options().replyLimit);
        outgoing.version(11);
        if (const auto* message = std::get_if<MessageOperation>(&operation)) {
            outgoing.method(wire::verb::post);
            outgoing.target(endpoint.target);
            outgoing.body() = message->request.payload();
        } else {
            const auto& request = std::get<HttpOperation>(operation).request;
            outgoing.method(
                request.method() == http::Method::Get ? wire::verb::get : wire::verb::post);
            outgoing.target(request.target());
            for (const auto& field : request.fields()) {
                outgoing.insert(field.name, field.value);
            }
            outgoing.body() = request.body();
        }
        auto host = endpoint.hostname;
        if (endpoint.port != 443) {
            host += ":" + std::to_string(endpoint.port);
        }
        outgoing.set(wire::field::host, host);
        if (std::holds_alternative<MessageOperation>(operation)) {
            outgoing.set(wire::field::content_type, "application/json");
        }
        outgoing.set(wire::field::accept_encoding, "identity");
        outgoing.keep_alive(false);
        outgoing.prepare_payload();
    }

    auto options() const noexcept -> Options
    {
        return std::visit(
            [](const auto& value) {
                return value.request.options();
            },
            operation);
    }

    auto check() const noexcept -> std::expected<void, Error>
    {
        return std::visit(
            [](const auto& value) {
                return value.request.check(Clock::now());
            },
            operation);
    }

    bool done() const noexcept
    {
        return std::visit(
            [](const auto& value) {
                return value.result.has_value();
            },
            operation);
    }

    void closeSocket() noexcept
    {
        error_code ignored{};
        stream.next_layer().cancel(ignored);
        stream.next_layer().close(ignored);
    }

    void fail(Error code) noexcept
    {
        if (!done()) {
            std::visit(
                [&](auto& value) {
                    value.result.emplace(std::unexpected{Failure{code, delivery}});
                },
                operation);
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
            if (auto* value = std::get_if<HttpOperation>(&operation)) {
                // The provider may group repeated names; never collapse occurrences.
                std::array<http::FieldView, http::maximumHeaderCount> fields{};
                std::size_t count{};
                for (const auto& field : message.base()) {
                    if (count == fields.size()) {
                        fail(Error::SizeLimit);
                        return;
                    }
                    const auto name = field.name_string();
                    const auto text = field.value();
                    fields[count++] = {
                        .name = {name.data(), name.size()}, .value = {text.data(), text.size()}};
                }
                if (count != initialFieldCount) {
                    fail(Error::InvalidReply);
                    return;
                }
                value->result.emplace(http::acceptReply(
                    value->request,
                    static_cast<std::uint16_t>(status),
                    std::span<const http::FieldView>{fields}.first(count),
                    message.body(),
                    Clock::now()));
                stage = Stage::Done;
                closeSocket();
            } else if (status == 429) {
                fail(Error::RateLimited);
            } else if (status < 200 || status >= 300) {
                fail(Error::RemoteRejected);
            } else if (const auto encoding = message[wire::field::content_encoding];
                       !encoding.empty() && encoding != "identity") {
                fail(Error::InvalidReply);
            } else {
                auto& value = std::get<MessageOperation>(operation);
                value.result.emplace(acceptReply(value.request, message.body(), Clock::now()));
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
        if (done()) {
            return;
        }
        if (error) {
            fail(
                error == wire::error::body_limit || error == wire::error::header_limit
                    ? Error::SizeLimit
                    : code);
            return;
        }
        if (const auto valid = check(); !valid) {
            if ((next == Stage::Body || next == Stage::Done) && incoming.is_done()) {
                delivery = Delivery::ReplyReceived;
            }
            fail(valid.error());
            return;
        }
        if (next == Stage::Body) {
            if (std::holds_alternative<HttpOperation>(operation)) {
                const auto& message = incoming.get();
                const auto status = message.result_int();
                // A single standard chunked coding is supported by the bounded parser.
                // Keep initial header occurrences distinct from trailers, and reject
                // ambiguous or unsupported framing before projecting the response.
                const auto codings = message.base().count(wire::field::transfer_encoding);
                const bool validChunked =
                    codings == 1 && message.version() == 11 && message.chunked() &&
                    beast::iequals(message[wire::field::transfer_encoding], "chunked") &&
                    message.base().count(wire::field::content_length) == 0 && status != 204 &&
                    status != 205 && status != 304;
                if (status < 200 || status > 599 || (codings != 0 && !validChunked) ||
                    message.base().count(wire::field::trailer) != 0 ||
                    message.base().count(wire::field::upgrade) != 0 ||
                    message.base().count(wire::field::content_encoding) > 1 ||
                    (message.base().count(wire::field::content_encoding) == 1 &&
                     message[wire::field::content_encoding] != "identity")) {
                    if (incoming.is_done()) {
                        delivery = Delivery::ReplyReceived;
                    }
                    fail(Error::InvalidReply);
                    return;
                }
                for (const auto& field : message.base()) {
                    (void)field;
                    if (++initialFieldCount > http::maximumHeaderCount) {
                        fail(Error::SizeLimit);
                        return;
                    }
                }
            }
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

    void start()
    {
        pending = true;
        switch (stage) {
        case Stage::Resolve:
            pending = false;
            break;
        case Stage::Connect:
            stream.next_layer().async_connect(
                routes[routeIndex], [this](error_code error) noexcept {
                    if (error && !done() && check() && routeIndex + 1 < routeCount) {
                        closeSocket();
                        ++routeIndex;
                        pending = false;
                        return;
                    }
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
            wire::async_write(stream, outgoing, [this](error_code error, std::size_t) noexcept {
                advance(error, Stage::Header, Error::IoFailure);
            });
            break;
        case Stage::Header:
            wire::async_read_header(
                stream, buffer, incoming, [this](error_code error, std::size_t) noexcept {
                    advance(error, Stage::Body, Error::InvalidReply);
                });
            break;
        case Stage::Body:
            wire::async_read(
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

namespace {

struct Engine {
    HttpsEndpoint endpoint;
    std::optional<tcp::endpoint> destination;
    net::io_context io{};
    ssl::context context{ssl::context::tls_client};
    std::optional<tcp::resolver> resolver{};
    std::unique_ptr<Exchange> exchange{};
    bool resolving{};
    bool closing{};

    Engine(HttpsEndpoint value, std::optional<tcp::endpoint> route)
        : endpoint(std::move(value)), destination(route)
    {
        if (!destination) {
            resolver.emplace(io);
        }
    }

    void startResolve()
    {
        if (!resolver) {
            resolver.emplace(io);
        }
        resolving = true;
        resolver->async_resolve(
            endpoint.hostname,
            std::to_string(endpoint.port),
            tcp::resolver::numeric_service,
            [this](error_code error, tcp::resolver::results_type results) noexcept {
                resolving = false;
                if (!exchange || exchange->done()) {
                    return;
                }
                if (const auto valid = exchange->check(); !valid) {
                    exchange->fail(valid.error());
                    return;
                }
                if (error || results.empty()) {
                    exchange->fail(Error::IoFailure);
                    return;
                }
                if (results.size() > maximumRoutes) {
                    exchange->fail(Error::SizeLimit);
                    return;
                }
                for (const auto& entry : results) {
                    const auto route = entry.endpoint();
                    const auto end = exchange->routes.begin() +
                                     static_cast<std::ptrdiff_t>(exchange->routeCount);
                    if (std::find(exchange->routes.begin(), end, route) == end) {
                        exchange->routes[exchange->routeCount++] = route;
                    }
                }
                exchange->stage = Stage::Connect;
            });
    }

    void cancelResolve() noexcept
    {
        if (resolving) {
            // Destruction cancels outstanding resolver operations without creating
            // a new cancellation token in this noexcept path. The handler owns no
            // Exchange reference; the provider may still finish the system lookup.
            resolver.reset();
        }
    }

    auto submit(Operation value) -> std::expected<void, Error>;

    void poll() noexcept;
    void cancel() noexcept;
    bool idle() const noexcept;

    void close() noexcept
    {
        closing = true;
        if (exchange) {
            cancel();
            while (exchange) {
                poll();
            }
        }
    }
};

template <typename Impl>
auto makeEngine(HttpsEndpoint endpoint, bool resolve)
    -> std::expected<std::unique_ptr<Impl>, HttpsError>
{
    if (endpoint.address.empty() != resolve || endpoint.address.size() > 64 ||
        endpoint.address.find('\0') != std::string::npos || endpoint.port == 0 ||
        !validHostname(endpoint.hostname) || !validTarget(endpoint.target) ||
        endpoint.caFile.find('\0') != std::string::npos) {
        return std::unexpected{HttpsError::InvalidEndpoint};
    }
    error_code error{};
    std::optional<tcp::endpoint> route{};
    if (!resolve) {
        const auto address = net::ip::make_address(endpoint.address, error);
        if (error) {
            return std::unexpected{HttpsError::InvalidEndpoint};
        }
        route.emplace(address, endpoint.port);
    }
    if (OpenSSL_version_num() < 0x30500000L) {
        return std::unexpected{HttpsError::TrustConfiguration};
    }
    auto impl = std::make_unique<Impl>(std::move(endpoint), route);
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
    return impl;
}

auto Engine::submit(Operation value) -> std::expected<void, Error>
{
    const auto valid = std::visit(
        [](const auto& pending) -> std::expected<void, Error> {
            if (!pending.completion) {
                return std::unexpected{Error::InvalidCompletion};
            }
            return pending.request.check(Clock::now());
        },
        value);
    if (!valid) {
        return std::unexpected{valid.error()};
    }
    if (closing || exchange || resolving) {
        return std::unexpected{Error::Unavailable};
    }
    auto next = std::make_unique<Exchange>(io, context, endpoint, std::move(value));
    auto* handle = next->stream.native_handle();
    const auto* host = endpoint.hostname.c_str();
    SSL_set_hostflags(handle, X509_CHECK_FLAG_NO_PARTIAL_WILDCARDS);
    if (SSL_set_tlsext_host_name(handle, host) != 1 || SSL_set1_host(handle, host) != 1) {
        return std::unexpected{Error::TlsFailure};
    }
    if (destination) {
        next->routes[0] = *destination;
        next->routeCount = 1;
    } else {
        next->stage = Stage::Resolve;
    }
    exchange = std::move(next);
    return {};
}

void Engine::poll() noexcept
{
    if (!exchange) {
        if (resolving) {
            io.restart();
            io.poll();
        }
        return;
    }
    auto& active = *exchange;
    if (const auto valid = active.check(); !valid) {
        active.fail(valid.error());
        cancelResolve();
    }
    if (!active.done() && !active.pending && !resolving) {
        try {
            if (active.stage == Stage::Resolve) {
                startResolve();
            } else {
                active.start();
            }
        } catch (...) {
            active.pending = false;
            resolving = false;
            active.fail(Error::IoFailure);
        }
    }
    io.restart();
    io.poll();
    if (active.done() && !active.pending) {
        auto completed = std::move(exchange);
        auto operation = std::move(completed->operation);
        completed.reset();
        std::visit(
            [](auto& value) {
                value.completion(std::move(*value.result));
            },
            operation);
    }
}

void Engine::cancel() noexcept
{
    if (exchange) {
        exchange->fail(Error::Cancelled);
        cancelResolve();
    }
}

bool Engine::idle() const noexcept
{
    return !exchange && !resolving;
}

}

struct HttpsTransport::Impl final : Engine {
    using Engine::Engine;
};

struct HttpsHttpTransport::Impl final : Engine {
    using Engine::Engine;
};

HttpsTransport::HttpsTransport(std::unique_ptr<Impl> impl) noexcept : m_impl(std::move(impl))
{
}

HttpsTransport::~HttpsTransport()
{
    m_impl->close();
}

auto HttpsTransport::create(HttpsEndpoint endpoint)
    -> std::expected<std::unique_ptr<HttpsTransport>, HttpsError>
{
    return createImpl(std::move(endpoint), false);
}

auto HttpsTransport::createResolved(HttpsEndpoint endpoint)
    -> std::expected<std::unique_ptr<HttpsTransport>, HttpsError>
{
    return createImpl(std::move(endpoint), true);
}

auto HttpsTransport::createImpl(HttpsEndpoint endpoint, bool resolve)
    -> std::expected<std::unique_ptr<HttpsTransport>, HttpsError>
{
    auto impl = makeEngine<Impl>(std::move(endpoint), resolve);
    if (!impl) {
        return std::unexpected{impl.error()};
    }
    return std::unique_ptr<HttpsTransport>(new HttpsTransport(std::move(*impl)));
}

auto HttpsTransport::matchesEndpoint(std::string_view hostname, std::uint16_t port,
    std::string_view target) const noexcept -> bool
{
    return sameOrigin(m_impl->endpoint, hostname, port) && target == m_impl->endpoint.target;
}

auto HttpsTransport::submit(Request request, Completion completion) -> std::expected<void, Error>
{
    return m_impl->submit(MessageOperation{std::move(request), std::move(completion)});
}

void HttpsTransport::poll() noexcept
{
    m_impl->poll();
}

void HttpsTransport::cancel() noexcept
{
    m_impl->cancel();
}

bool HttpsTransport::idle() const noexcept
{
    return m_impl->idle();
}

HttpsHttpTransport::HttpsHttpTransport(std::unique_ptr<Impl> impl) noexcept
    : m_impl(std::move(impl))
{
}

HttpsHttpTransport::~HttpsHttpTransport()
{
    m_impl->close();
}

auto HttpsHttpTransport::create(HttpsOrigin origin)
    -> std::expected<std::unique_ptr<HttpsHttpTransport>, HttpsError>
{
    return createImpl(std::move(origin), false);
}

auto HttpsHttpTransport::createResolved(HttpsOrigin origin)
    -> std::expected<std::unique_ptr<HttpsHttpTransport>, HttpsError>
{
    return createImpl(std::move(origin), true);
}

auto HttpsHttpTransport::createImpl(HttpsOrigin origin, bool resolve)
    -> std::expected<std::unique_ptr<HttpsHttpTransport>, HttpsError>
{
    auto impl = makeEngine<Impl>(
        {.address = std::move(origin.address),
         .hostname = std::move(origin.hostname),
         .target = "/",
         .port = origin.port,
         .caFile = std::move(origin.caFile)},
        resolve);
    if (!impl) {
        return std::unexpected{impl.error()};
    }
    return std::unique_ptr<HttpsHttpTransport>(new HttpsHttpTransport(std::move(*impl)));
}

auto HttpsHttpTransport::submit(http::Request request, http::Completion completion)
    -> std::expected<void, Error>
{
    return m_impl->submit(HttpOperation{std::move(request), std::move(completion)});
}

bool HttpsHttpTransport::matchesOrigin(std::string_view hostname, std::uint16_t port) const noexcept
{
    return sameOrigin(m_impl->endpoint, hostname, port);
}

void HttpsHttpTransport::poll() noexcept
{
    m_impl->poll();
}

void HttpsHttpTransport::cancel() noexcept
{
    m_impl->cancel();
}

bool HttpsHttpTransport::idle() const noexcept
{
    return m_impl->idle();
}

}
