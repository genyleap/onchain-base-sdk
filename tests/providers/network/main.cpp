#include <chrono>
#include <cstddef>
#include <string>
#include <string_view>

#include <boost/asio/buffer.hpp>
#include <boost/asio/io_context.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/ssl/context.hpp>
#include <boost/asio/ssl/stream.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/beast/http.hpp>
#include <boost/beast/websocket.hpp>
#include <boost/system/error_code.hpp>
#include <openssl/crypto.h>
#include <openssl/ssl.h>

namespace {

namespace net = boost::asio;

namespace http = boost::beast::http;

namespace ws = boost::beast::websocket;

namespace ssl = net::ssl;

boost::system::error_code parse(std::string_view wire, std::size_t bodyLimit)
{
    http::response_parser<http::string_body> parser{};
    parser.header_limit(128);
    parser.body_limit(bodyLimit);
    parser.eager(true);
    boost::system::error_code error{};
    const auto consumed = parser.put(net::buffer(wire.data(), wire.size()), error);
    if (!error && (!parser.is_done() || consumed != wire.size())) {
        return http::error::partial_message;
    }
    return error;
}

int httpTest()
{
    constexpr std::string_view valid{"HTTP/1.1 200 OK\r\nContent-Length: 4\r\n\r\nnull"};
    constexpr std::string_view chunked{
        "HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n2\r\nab\r\n3\r\ncde\r\n0\r\n\r\n"};
    const auto largeHeader = std::string{"HTTP/1.1 200 OK\r\nX-Probe: "} + std::string(256, 'a') +
                             "\r\nContent-Length: 0\r\n\r\n";
    if (parse(valid, 4) || parse(valid, 3) != http::error::body_limit || parse(chunked, 5) ||
        parse(chunked, 4) != http::error::body_limit ||
        parse(largeHeader, 4) != http::error::header_limit) {
        return 1;
    }
    return 0;
}

int tlsTest()
{
    static_assert(OPENSSL_VERSION_NUMBER >= 0x30500000L);
    if (OpenSSL_version_num() < 0x30500000L) {
        return 8;
    }
    net::io_context io{};
    ssl::context context{ssl::context::tls_client};
    if (SSL_CTX_set_min_proto_version(context.native_handle(), TLS1_2_VERSION) != 1) {
        return 2;
    }
    context.set_verify_mode(ssl::verify_peer);
    context.set_default_verify_paths();
    ssl::stream<net::ip::tcp::socket> stream{io, context};
    constexpr auto host = "example.invalid";
    if (SSL_set_tlsext_host_name(stream.native_handle(), host) != 1 ||
        SSL_set1_host(stream.native_handle(), host) != 1 ||
        SSL_get_min_proto_version(stream.native_handle()) != TLS1_2_VERSION ||
        (SSL_get_verify_mode(stream.native_handle()) & SSL_VERIFY_PEER) == 0) {
        return 3;
    }
    const auto* sni = SSL_get_servername(stream.native_handle(), TLSEXT_NAMETYPE_host_name);
    const auto* name = X509_VERIFY_PARAM_get0_host(SSL_get0_param(stream.native_handle()), 0);
    if (!sni || !name || std::string_view{sni} != host || std::string_view{name} != host) {
        return 4;
    }

    ws::stream<ssl::stream<net::ip::tcp::socket>> websocket{io, context};
    websocket.read_message_max(1024);
    return websocket.read_message_max() == 1024 ? 0 : 5;
}

int executorTest()
{
    net::io_context io{};
    net::steady_timer timer{io, std::chrono::hours{1}};
    std::size_t completions{};
    bool cancelled{};
    timer.async_wait([&](const boost::system::error_code& error) {
        ++completions;
        cancelled = error == net::error::operation_aborted;
    });
    if (timer.cancel() != 1) {
        return 6;
    }
    io.run();
    return cancelled && completions == 1 ? 0 : 7;
}

}

int main(int argc, char** argv)
{
    if (argc != 2) {
        return 1;
    }
    const std::string_view test{argv[1]};
    if (test == "http") {
        return httpTest();
    }
    if (test == "tls") {
        return tlsTest();
    }
    if (test == "executor") {
        return executorTest();
    }
    return 1;
}
