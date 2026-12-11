#pragma once

// Private test-only TLS fixture, not installed or part of the SDK API.
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <utility>

#include <boost/asio.hpp>
#include <boost/asio/ssl.hpp>
#include <boost/beast/core/flat_buffer.hpp>
#include <boost/beast/http.hpp>
#include "tls_identity.hpp"

namespace onchain::test::https {

namespace net = boost::asio;

namespace ssl = net::ssl;

namespace http = boost::beast::http;

using net::ip::tcp;

using boost::system::error_code;

struct Fixture final {
    net::io_context io{};
    ssl::context context{ssl::context::tls_server};
    tcp::acceptor acceptor{io, tcp::endpoint{net::ip::address_v4::loopback(), 0}};
    ssl::stream<tcp::socket> stream{io, context};
    boost::beast::flat_buffer buffer{65536};
    http::request_parser<http::string_body> request{};
    std::string reply;
    std::filesystem::path publicCertificate;
    bool read{};
    bool closeAfterReply{};
    bool good{};

    Fixture(std::string wire, std::filesystem::path path, bool close = false)
        : reply(std::move(wire)), publicCertificate(std::move(path)), closeAfterReply(close)
    {
        if (!configureTlsIdentity(stream.native_handle(), publicCertificate)) {
            return;
        }
        request.header_limit(16384);
        request.body_limit(1024);
        good = true;
        acceptor.async_accept(stream.next_layer(), [this](error_code ec) {
            if (ec) {
                return;
            }
            stream.async_handshake(ssl::stream_base::server, [this](error_code handshake) {
                if (handshake) {
                    return;
                }
                http::async_read(stream, buffer, request, [this](error_code error, std::size_t) {
                    if (error) {
                        return;
                    }
                    read = true;
                    if (!reply.empty()) {
                        net::async_write(
                            stream, net::buffer(reply), [this](error_code, std::size_t) {
                                if (closeAfterReply) {
                                    closeSocket();
                                }
                            });
                    }
                });
            });
        });
    }

    void closeSocket() noexcept
    {
        error_code ignored{};
        stream.next_layer().close(ignored);
    }

    ~Fixture()
    {
        error_code ignored{};
        acceptor.close(ignored);
        stream.next_layer().close(ignored);
        io.restart();
        io.poll();
        std::error_code filesystemError{};
        std::filesystem::remove(publicCertificate, filesystemError);
    }

    [[nodiscard]] std::uint16_t port() const
    {
        return acceptor.local_endpoint().port();
    }

    void poll()
    {
        io.restart();
        io.poll();
    }
};

}
