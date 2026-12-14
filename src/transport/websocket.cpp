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
#include <variant>

#include <boost/asio/io_context.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/ssl.hpp>
#include <boost/beast/core/flat_buffer.hpp>
#include <boost/beast/core/buffers_to_string.hpp>
#include <boost/beast/websocket.hpp>
#include <boost/beast/websocket/ssl.hpp>
#include <boost/system/error_code.hpp>
#include <openssl/crypto.h>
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

static_assert(OPENSSL_VERSION_NUMBER >= 0x30500000L, "OpenSSL 3.5 or newer is required");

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
    if (OpenSSL_version_num() < 0x30500000L) {
        return std::unexpected{WssError::TrustConfiguration};
    }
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

namespace {

enum class SessionOperation {
    Connect,
    Send,
    Receive,
    Close
};

struct Operation final {
    SessionOperation kind;
    Options options;
    std::string payload;
    std::variant<SessionCompletion, Completion> completion;
    std::optional<Result> result{};
    Delivery delivery{Delivery::Unknown};
};

auto checkOptions(const Options& options) noexcept -> std::expected<void, Error>
{
    if (options.cancellation.stop_requested()) {
        return std::unexpected{Error::Cancelled};
    }
    if (Clock::now() >= options.deadline) {
        return std::unexpected{Error::DeadlineExceeded};
    }
    if (options.replyLimit == 0 || options.replyLimit > maximumPayloadSize) {
        return std::unexpected{Error::InvalidLimit};
    }
    return {};
}

}

struct WssSession::Impl final {
    WssEndpoint endpoint;
    tcp::endpoint destination;
    net::io_context io{};
    ssl::context context{ssl::context::tls_client};
    // Construct the stream only after configuring the SSL context.
    std::optional<ws::stream<ssl::stream<tcp::socket>, false>> stream{};
    beast::flat_buffer buffer{maximumPayloadSize + 1};
    std::string host;
    std::optional<Operation> operation{};
    SessionState state{SessionState::Idle};
    Stage connectStage{Stage::Connect};
    bool pending{};
    bool destroying{};

    Impl(WssEndpoint value, tcp::endpoint route)
        : endpoint(std::move(value)), destination(route), host(endpoint.hostname)
    {
        if (endpoint.port != 443) {
            host += ":" + std::to_string(endpoint.port);
        }
    }

    void closeSocket() noexcept
    {
        if (stream) {
            error_code ignored{};
            stream->next_layer().next_layer().cancel(ignored);
            stream->next_layer().next_layer().close(ignored);
        }
    }

    void fail(Error error, SessionState terminal = SessionState::Failed) noexcept
    {
        if (operation && !operation->result) {
            operation->result.emplace(std::unexpected{Failure{error, operation->delivery}});
        }
        state = terminal;
        closeSocket();
    }

    bool validateProgress(error_code error, Error fallback) noexcept
    {
        pending = false;
        if (!operation || operation->result) {
            return false;
        }
        if (error == ws::error::closed) {
            fail(Error::PeerClosed, SessionState::Closed);
            return false;
        }
        if (error) {
            fail(
                error == ws::error::message_too_big || error == ws::error::buffer_overflow
                    ? Error::SizeLimit
                    : fallback);
            return false;
        }
        if (const auto checked = checkOptions(operation->options); !checked) {
            fail(checked.error());
            return false;
        }
        return true;
    }

    void succeed(std::string payload = {}) noexcept
    {
        operation->result.emplace(std::move(payload));
    }

    void startConnect()
    {
        switch (connectStage) {
        case Stage::Connect:
            stream->next_layer().next_layer().async_connect(
                destination, [this](error_code error) noexcept {
                    if (validateProgress(error, Error::IoFailure)) {
                        connectStage = Stage::Tls;
                    }
                });
            break;
        case Stage::Tls:
            stream->next_layer().async_handshake(
                ssl::stream_base::client, [this](error_code error) noexcept {
                    if (validateProgress(error, Error::TlsFailure)) {
                        connectStage = Stage::Upgrade;
                    }
                });
            break;
        case Stage::Upgrade:
            stream->async_handshake(host, endpoint.target, [this](error_code error) noexcept {
                if (validateProgress(error, Error::InvalidReply)) {
                    state = SessionState::Open;
                    succeed();
                }
            });
            break;
        default:
            pending = false;
            fail(Error::IoFailure);
            break;
        }
    }

    void start()
    {
        pending = true;
        switch (operation->kind) {
        case SessionOperation::Connect:
            startConnect();
            break;
        case SessionOperation::Send:
            operation->delivery = Delivery::Unknown;
            stream->async_write(
                net::buffer(operation->payload), [this](error_code error, std::size_t) noexcept {
                    if (validateProgress(error, Error::IoFailure)) {
                        succeed();
                    }
                });
            break;
        case SessionOperation::Receive:
            stream->async_read_some(
                buffer,
                operation->options.replyLimit + 1 - buffer.size(),
                [this](error_code error, std::size_t) noexcept {
                    if (!error && !operation->result && stream->is_message_done()) {
                        operation->delivery = Delivery::ReplyReceived;
                    }
                    if (!validateProgress(error, Error::InvalidReply)) {
                        return;
                    }
                    if (buffer.size() > operation->options.replyLimit) {
                        fail(Error::SizeLimit);
                        return;
                    }
                    if (stream->is_message_done()) {
                        if (!stream->got_text()) {
                            fail(Error::InvalidReply);
                            return;
                        }
                        try {
                            succeed(beast::buffers_to_string(buffer.data()));
                        } catch (...) {
                            fail(Error::IoFailure);
                        }
                    }
                });
            break;
        case SessionOperation::Close:
            stream->async_close(ws::close_code::normal, [this](error_code error) noexcept {
                if (validateProgress(error, Error::IoFailure)) {
                    state = SessionState::Closed;
                    closeSocket();
                    succeed();
                }
            });
            break;
        }
    }

    auto accept(
        SessionOperation kind,
        Options options,
        std::string payload,
        std::variant<SessionCompletion, Completion> callback) -> std::expected<void, Error>
    {
        if (destroying || operation ||
            state !=
                (kind == SessionOperation::Connect ? SessionState::Idle : SessionState::Open)) {
            return std::unexpected{Error::Unavailable};
        }
        if (!std::visit(
                [](const auto& completion) {
                    return static_cast<bool>(completion);
                },
                callback)) {
            return std::unexpected{Error::InvalidCompletion};
        }
        if (const auto checked = checkOptions(options); !checked) {
            return std::unexpected{checked.error()};
        }
        operation.emplace(Operation{kind, options, std::move(payload), std::move(callback)});
        if (kind == SessionOperation::Connect || kind == SessionOperation::Send) {
            operation->delivery = Delivery::NotSent;
        }
        if (kind == SessionOperation::Connect) {
            state = SessionState::Connecting;
        } else if (kind == SessionOperation::Close) {
            state = SessionState::Closing;
        }
        return {};
    }

    void deliver() noexcept
    {
        if (!operation || !operation->result || pending) {
            return;
        }
        auto completed = std::move(*operation);
        operation.reset();
        buffer.consume(buffer.size());
        auto result = std::move(*completed.result);
        if (auto* status = std::get_if<SessionCompletion>(&completed.completion)) {
            if (result) {
                (*status)({});
            } else {
                (*status)(std::unexpected{result.error()});
            }
        } else {
            std::get<Completion>(completed.completion)(std::move(result));
        }
    }
};

WssSession::WssSession(std::unique_ptr<Impl> impl) noexcept : m_impl(std::move(impl))
{
}

WssSession::~WssSession()
{
    m_impl->destroying = true;
    abort();
    while (m_impl->operation) {
        poll();
    }
}

auto WssSession::create(WssEndpoint endpoint)
    -> std::expected<std::unique_ptr<WssSession>, WssError>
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
    if (OpenSSL_version_num() < 0x30500000L) {
        return std::unexpected{WssError::TrustConfiguration};
    }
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
    impl->stream.emplace(impl->io, impl->context);
    impl->stream->text(true);
    impl->stream->read_message_max(maximumPayloadSize + 1);
    auto* handle = impl->stream->next_layer().native_handle();
    const auto* host = impl->endpoint.hostname.c_str();
    SSL_set_hostflags(handle, X509_CHECK_FLAG_NO_PARTIAL_WILDCARDS);
    if (SSL_set_tlsext_host_name(handle, host) != 1 || SSL_set1_host(handle, host) != 1) {
        return std::unexpected{WssError::TrustConfiguration};
    }
    return std::unique_ptr<WssSession>(new WssSession(std::move(impl)));
}

auto WssSession::connect(Options options, SessionCompletion completion)
    -> std::expected<void, Error>
{
    return m_impl->accept(SessionOperation::Connect, options, {}, std::move(completion));
}

auto WssSession::send(std::string_view payload, Options options, SessionCompletion completion)
    -> std::expected<void, Error>
{
    if (payload.empty()) {
        return std::unexpected{Error::EmptyPayload};
    }
    if (payload.size() > maximumPayloadSize) {
        return std::unexpected{Error::SizeLimit};
    }
    if (!validUtf8(payload)) {
        return std::unexpected{Error::InvalidPayload};
    }
    return m_impl->accept(
        SessionOperation::Send, options, std::string{payload}, std::move(completion));
}

auto WssSession::receive(Options options, Completion completion) -> std::expected<void, Error>
{
    return m_impl->accept(SessionOperation::Receive, options, {}, std::move(completion));
}

auto WssSession::close(Options options, SessionCompletion completion) -> std::expected<void, Error>
{
    return m_impl->accept(SessionOperation::Close, options, {}, std::move(completion));
}

void WssSession::poll() noexcept
{
    if (!m_impl->operation) {
        return;
    }
    if (!m_impl->operation->result) {
        if (const auto checked = checkOptions(m_impl->operation->options); !checked) {
            m_impl->fail(checked.error());
        }
    }
    if (!m_impl->operation->result && !m_impl->pending) {
        try {
            m_impl->start();
        } catch (...) {
            m_impl->pending = false;
            m_impl->fail(Error::IoFailure);
        }
    }
    m_impl->io.restart();
    m_impl->io.poll_one();
    m_impl->deliver();
}

void WssSession::abort() noexcept
{
    if (m_impl->state != SessionState::Closed && m_impl->state != SessionState::Failed) {
        m_impl->fail(Error::Cancelled);
    }
}

SessionState WssSession::state() const noexcept
{
    return m_impl->state;
}

bool WssSession::busy() const noexcept
{
    return m_impl->operation.has_value();
}

}
