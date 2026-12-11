#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <thread>
#include <utility>

#include <boost/asio.hpp>
#include <boost/asio/ssl.hpp>
#include <boost/beast/core/buffers_to_string.hpp>
#include <boost/beast/core/flat_buffer.hpp>
#include <boost/beast/websocket.hpp>
#include <boost/beast/websocket/ssl.hpp>

#include "support/tls_identity.hpp"

import onchain.transport;
import onchain.transport.websocket;

namespace {

namespace net = boost::asio;

namespace ssl = net::ssl;

namespace beast = boost::beast;

namespace ws = beast::websocket;

namespace transport = onchain::transport;

using net::ip::tcp;

using boost::system::error_code;

using transport::Clock;

using transport::Delivery;

using transport::Error;

using transport::WssEndpoint;

using transport::WssTransport;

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

    [[nodiscard]] WssEndpoint endpoint() const
    {
        return {
            .address = "127.0.0.1",
            .hostname = "localhost",
            .target = "/rpc",
            .port = acceptor.local_endpoint().port(),
            .caFile = certificate.string()};
    }

    void poll()
    {
        io.restart();
        io.poll();
    }
};

struct Observation final {
    std::size_t calls{};
    std::optional<transport::Result> result{};

    [[nodiscard]] transport::Completion callback()
    {
        return [this](transport::Result value) noexcept {
            ++calls;
            result.emplace(std::move(value));
        };
    }
};

bool pump(
    Fixture& server,
    WssTransport& client,
    const Observation& observation,
    bool untilRead = false)
{
    const auto end = Clock::now() + std::chrono::seconds{3};
    while (Clock::now() < end) {
        client.poll();
        server.poll();
        if (untilRead ? server.read : observation.calls != 0) {
            return true;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds{1});
    }
    return false;
}

bool failed(const Observation& observation, Error error, Delivery delivery)
{
    return observation.calls == 1 && observation.result && !*observation.result &&
           observation.result->error() == transport::Failure{error, delivery};
}

auto request(std::size_t limit = 1024)
{
    return transport::Request::create(
        "request",
        {.deadline = Clock::now() + std::chrono::seconds{5}, .replyLimit = limit},
        Clock::now());
}

int success(const std::filesystem::path& path)
{
    Observation observed{};
    Fixture server{"reply", path};
    auto client = WssTransport::create(server.endpoint());
    auto value = request();
    const auto invalid = transport::Request::create(
        std::string(1, static_cast<char>(0xff)),
        {.deadline = Clock::now() + std::chrono::seconds{5}},
        Clock::now());
    if (!client || !invalid) {
        return 9;
    }
    const auto rejected = (*client)->submit(*invalid, observed.callback());
    if (rejected || rejected.error() != Error::InvalidPayload || observed.calls != 0) {
        return 9;
    }
    if (!server.good || !value || !(*client)->submit(*value, observed.callback()) ||
        (*client)->submit(*value, observed.callback()) || observed.calls != 0 ||
        !pump(server, **client, observed)) {
        return 10;
    }
    (*client)->poll();
    return observed.calls == 1 && observed.result && *observed.result &&
                   **observed.result == "reply" && (*client)->idle() && server.read &&
                   server.receivedText && server.received == "request"
               ? 0
               : 11;
}

int limits(const std::filesystem::path& path)
{
    for (const bool binary : {false, true}) {
        Observation observed{};
        Fixture server{binary ? "abcd" : std::string(128, 'x'), path, binary};
        auto client = WssTransport::create(server.endpoint());
        auto value = request(4);
        if (!server.good || !client || !value || !(*client)->submit(*value, observed.callback()) ||
            !pump(server, **client, observed) ||
            !failed(
                observed,
                binary ? Error::InvalidReply : Error::SizeLimit,
                binary ? Delivery::ReplyReceived : Delivery::Unknown)) {
            if (observed.result && !*observed.result) {
                const auto error = observed.result->error();
                std::fprintf(
                    stderr,
                    "binary=%d error=%d delivery=%d calls=%zu\\n",
                    static_cast<int>(binary),
                    static_cast<int>(error.code),
                    static_cast<int>(error.delivery),
                    observed.calls);
            } else {
                std::fprintf(
                    stderr,
                    "binary=%d missing failure calls=%zu\\n",
                    static_cast<int>(binary),
                    observed.calls);
            }
            return 20;
        }
    }
    return 0;
}

int trust(const std::filesystem::path& path)
{
    for (const bool wrongHostname : {false, true}) {
        Observation observed{};
        Fixture server{"reply", path};
        auto endpoint = server.endpoint();
        if (wrongHostname) {
            endpoint.hostname = "wrong.invalid";
        } else {
            endpoint.caFile.clear();
        }
        auto client = WssTransport::create(endpoint);
        auto value = request();
        if (!server.good || !client || !value || !(*client)->submit(*value, observed.callback()) ||
            !pump(server, **client, observed) ||
            !failed(observed, Error::TlsFailure, Delivery::NotSent) || server.read) {
            return 30;
        }
    }
    return WssTransport::create({.address = "127.0.0.1", .hostname = "bad\r\n"}) ? 31 : 0;
}

int controls(const std::filesystem::path& path)
{
    Observation cancelled{}, sent{};
    Fixture server{"", path};
    auto client = WssTransport::create(server.endpoint());
    auto value = request();
    if (!server.good || !client || !value || !(*client)->submit(*value, cancelled.callback())) {
        return 40;
    }
    (*client)->cancel();
    (*client)->poll();
    if (!failed(cancelled, Error::Cancelled, Delivery::NotSent) || !(*client)->idle() ||
        !(*client)->submit(*value, sent.callback()) || !pump(server, **client, sent, true)) {
        return 41;
    }
    client->reset();
    return failed(sent, Error::Cancelled, Delivery::Unknown) ? 0 : 42;
}

}

int main(int argc, char** argv)
{
    if (argc != 3) {
        return 1;
    }
    const std::string_view test{argv[1]};
    const std::filesystem::path path{argv[2]};
    if (test == "success") {
        return success(path);
    }
    if (test == "limits") {
        return limits(path);
    }
    if (test == "trust") {
        return trust(path);
    }
    if (test == "controls") {
        return controls(path);
    }
    return 1;
}
