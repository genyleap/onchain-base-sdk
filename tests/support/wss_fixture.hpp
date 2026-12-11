#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <utility>
#include <vector>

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
    bool persistent{};
    bool closeOnRead{};
    std::size_t messages{};
    bool peerClosed{};
    std::vector<std::vector<std::string>> scriptedReplies{};

    void writeScripted(std::size_t index)
    {
        const auto& batch = scriptedReplies[messages - 1];
        if (index == batch.size()) {
            readNext();
            return;
        }
        stream.text(true);
        stream.async_write(net::buffer(batch[index]), [this, index](error_code error, std::size_t) {
            if (!error) {
                writeScripted(index + 1);
            }
        });
    }

    void readNext()
    {
        stream.async_read(buffer, [this](error_code incoming, std::size_t) {
            if (incoming) {
                peerClosed = incoming == ws::error::closed;
                return;
            }
            received = beast::buffers_to_string(buffer.data());
            receivedText = stream.got_text();
            read = true;
            ++messages;
            buffer.consume(buffer.size());
            if (closeOnRead) {
                stream.async_close(ws::close_code::normal, [this](error_code error) {
                    peerClosed = !error;
                });
                return;
            }
            if (!scriptedReplies.empty()) {
                if (messages <= scriptedReplies.size()) {
                    writeScripted(0);
                }
                return;
            }
            if (!reply.empty() || persistent) {
                stream.binary(binary);
                const auto& outgoing = persistent && reply.empty() ? received : reply;
                stream.async_write(net::buffer(outgoing), [this](error_code error, std::size_t) {
                    if (!error) {
                        if (persistent) {
                            readNext();
                        } else {
                            stream.async_read(buffer, [](error_code, std::size_t) {
                            });
                        }
                    }
                });
            }
        });
    }

    Fixture(
        std::string response,
        std::filesystem::path path,
        bool sendBinary = false,
        bool keepOpen = false,
        bool closeAfterRead = false,
        std::vector<std::vector<std::string>> script = {})
        : reply(std::move(response)), certificate(std::move(path)), binary(sendBinary),
          persistent(keepOpen), closeOnRead(closeAfterRead), scriptedReplies(std::move(script))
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
                    readNext();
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
