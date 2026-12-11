#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <utility>

#include <boost/asio.hpp>
#include <boost/asio/ssl.hpp>
#include <boost/beast/core/buffers_to_string.hpp>
#include <boost/beast/core/flat_buffer.hpp>
#include <boost/beast/websocket.hpp>
#include <boost/beast/websocket/ssl.hpp>

#include "tls_identity.hpp"

namespace onchain::test::wss {

namespace net = boost::asio;

namespace ssl = net::ssl;

namespace beast = boost::beast;

namespace ws = beast::websocket;

using net::ip::tcp;

using boost::system::error_code;

struct Fixture final {
    net::io_context io{};
    ssl::context context{ssl::context::tls_server};
    tcp::acceptor acceptor{io, tcp::endpoint{net::ip::address_v4::loopback(), 0}};
    ws::stream<ssl::stream<tcp::socket>, false> stream{io, context};
    beast::flat_buffer buffer{1024};
    std::string reply;
    std::string received{};
    bool receivedText{};
    std::filesystem::path certificate;
    bool read{};
    bool good{};
    bool binary{};

    Fixture(std::string response, std::filesystem::path path, bool sendBinary = false)
        : reply(std::move(response)), certificate(std::move(path)), binary(sendBinary)
    {
        if (!onchain::test::configureTlsIdentity(
                stream.next_layer().native_handle(), certificate)) {
            return;
        }
        good = true;
        stream.read_message_max(1024);
        acceptor.async_accept(stream.next_layer().next_layer(), [this](error_code error) {
            if (error) {
                return;
            }
            stream.next_layer().async_handshake(ssl::stream_base::server, [this](error_code tls) {
                if (tls) {
                    return;
                }
                stream.async_accept([this](error_code upgrade) {
                    if (upgrade) {
                        return;
                    }
                    stream.async_read(buffer, [this](error_code incoming, std::size_t) {
                        if (incoming) {
                            return;
                        }
                        received = beast::buffers_to_string(buffer.data());
                        receivedText = stream.got_text();
                        read = true;
                        if (!reply.empty()) {
                            stream.binary(binary);
                            stream.async_write(
                                net::buffer(reply), [this](error_code error, std::size_t) {
                                    if (!error) {
                                        buffer.consume(buffer.size());
                                        stream.async_read(buffer, [](error_code, std::size_t) {
                                        });
                                    }
                                });
                        }
                    });
                });
            });
        });
    }

    ~Fixture()
    {
        error_code ignored{};
        acceptor.close(ignored);
        stream.next_layer().next_layer().close(ignored);
        io.restart();
        io.poll();
        std::error_code fsError{};
        std::filesystem::remove(certificate, fsError);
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
