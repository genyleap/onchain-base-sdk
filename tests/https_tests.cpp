#include <chrono>
#include <cstdint>
#include <cstdio>
#include <expected>
#include <filesystem>
#include <memory>
#include <optional>
#include <stop_token>
#include <string>
#include <string_view>
#include <thread>
#include <utility>

#include <boost/asio.hpp>
#include <boost/asio/ssl.hpp>
#include <boost/beast/core/flat_buffer.hpp>
#include <boost/beast/http.hpp>
#include <openssl/evp.h>
#include <openssl/pem.h>
#include <openssl/x509v3.h>

import onchain.transport;
import onchain.transport.https;

namespace {

namespace net = boost::asio;

namespace ssl = net::ssl;

namespace http = boost::beast::http;

namespace transport = onchain::transport;

using net::ip::tcp;

using boost::system::error_code;

using transport::Delivery;

using transport::Error;

using transport::HttpsEndpoint;

using transport::HttpsTransport;

using transport::Clock;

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
    bool good{};

    Fixture(std::string wire, std::filesystem::path path)
        : reply(std::move(wire)), publicCertificate(std::move(path))
    {
        // Ephemeral, public-test-only identity. The private key never leaves memory.
        std::unique_ptr<EVP_PKEY, decltype(&EVP_PKEY_free)> key(
            EVP_PKEY_Q_keygen(nullptr, nullptr, "RSA", 2048), EVP_PKEY_free);
        std::unique_ptr<X509, decltype(&X509_free)> certificate(X509_new(), X509_free);
        if (!key || !certificate) {
            return;
        }
        auto* cert = certificate.get();
        auto* name = X509_get_subject_name(cert);
        const unsigned char commonName[] = "localhost";
        if (X509_set_version(cert, 2) != 1 ||
            ASN1_INTEGER_set(X509_get_serialNumber(cert), 1) != 1 ||
            !X509_gmtime_adj(X509_getm_notBefore(cert), -60) ||
            !X509_gmtime_adj(X509_getm_notAfter(cert), 3600) ||
            X509_NAME_add_entry_by_txt(name, "CN", MBSTRING_ASC, commonName, -1, -1, 0) != 1 ||
            X509_set_issuer_name(cert, name) != 1 || X509_set_pubkey(cert, key.get()) != 1) {
            return;
        }
        char san[] = "DNS:localhost";
        char constraints[] = "critical,CA:TRUE";
        for (const auto& extension :
             {std::pair{NID_subject_alt_name, san},
              std::pair{NID_basic_constraints, constraints}}) {
            std::unique_ptr<X509_EXTENSION, decltype(&X509_EXTENSION_free)> ext(
                X509V3_EXT_conf_nid(nullptr, nullptr, extension.first, extension.second),
                X509_EXTENSION_free);
            if (!ext || X509_add_ext(cert, ext.get(), -1) != 1) {
                return;
            }
        }
        if (X509_sign(cert, key.get(), EVP_sha256()) <= 0 ||
            SSL_use_certificate(stream.native_handle(), cert) != 1 ||
            SSL_use_PrivateKey(stream.native_handle(), key.get()) != 1) {
            return;
        }
        std::unique_ptr<BIO, decltype(&BIO_free)> file(
            BIO_new_file(publicCertificate.string().c_str(), "w"), BIO_free);
        if (!file || PEM_write_bio_X509(file.get(), cert) != 1) {
            return;
        }
        file.reset();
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
                        net::async_write(stream, net::buffer(reply), [](error_code, std::size_t) {
                        });
                    }
                });
            });
        });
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

    [[nodiscard]] HttpsEndpoint endpoint() const
    {
        return {
            .address = "127.0.0.1",
            .hostname = "localhost",
            .target = "/rpc",
            .port = acceptor.local_endpoint().port(),
            .caFile = publicCertificate.string()};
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
    HttpsTransport& client,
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

auto request(std::size_t limit = 1024, std::stop_token cancellation = {})
{
    return transport::Request::create(
        R"({"jsonrpc":"2.0","id":"1","method":"eth_chainId","params":[]})",
        {.deadline = Clock::now() + std::chrono::seconds{5},
         .cancellation = cancellation,
         .replyLimit = limit},
        Clock::now());
}

int successTest(const std::filesystem::path& certificate)
{
    Observation observation{};
    Fixture server{"HTTP/1.1 200 OK\r\nContent-Length: 4\r\n\r\nnull", certificate};
    if (!server.good) {
        return 1;
    }
    auto client = HttpsTransport::create(server.endpoint());
    auto value = request();
    if (!client || !value || !(*client)->submit(*value, observation.callback()) ||
        (*client)->submit(*value, observation.callback()) || observation.calls != 0 ||
        !pump(server, **client, observation)) {
        return 2;
    }
    (*client)->poll();
    const auto& incoming = server.request.get();
    return observation.calls == 1 && observation.result && *observation.result &&
                   **observation.result == "null" && (*client)->idle() && server.read &&
                   incoming.method() == http::verb::post && incoming.target() == "/rpc" &&
                   incoming.body() == value->payload() &&
                   incoming[http::field::host] ==
                       "localhost:" + std::to_string(server.endpoint().port)
               ? 0
               : 3;
}

int limitsTest(const std::filesystem::path& certificate)
{
    struct Case final {
        std::string reply;
        std::size_t limit;
        Error error;
        Delivery delivery;
    };

    const Case cases[]{
        {"HTTP/1.1 200 OK\r\nContent-Length: 5\r\n\r\nabcde",
         4,
         Error::SizeLimit,
         Delivery::Unknown},
        {"HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n5\r\nabcde\r\n0\r\n\r\n",
         4,
         Error::SizeLimit,
         Delivery::Unknown},
        {"HTTP/1.1 429 Too Many Requests\r\nContent-Length: 4\r\n\r\nnull",
         4,
         Error::RateLimited,
         Delivery::ReplyReceived},
        {"HTTP/1.1 302 Found\r\nLocation: https://example.invalid/\r\nContent-Length: 4\r\n\r\nnull",
         4,
         Error::RemoteRejected,
         Delivery::ReplyReceived},
        {"HTTP/1.1 200 OK\r\nContent-Encoding: gzip\r\nContent-Length: 4\r\n\r\nnull",
         4,
         Error::InvalidReply,
         Delivery::ReplyReceived},
        {"HTTP/1.1 200 OK\r\nConnection: close\r\n\r\nnull",
         4,
         Error::InvalidReply,
         Delivery::Unknown},
    };
    for (const auto& item : cases) {
        Observation observation{};
        Fixture server{item.reply, certificate};
        if (!server.good) {
            return 10;
        }
        auto client = HttpsTransport::create(server.endpoint());
        auto value = request(item.limit);
        if (!client || !value || !(*client)->submit(*value, observation.callback()) ||
            !pump(server, **client, observation) ||
            !failed(observation, item.error, item.delivery) || !(*client)->idle()) {
            std::fprintf(
                stderr, "Limit fixture failed (expected error %d)\n", static_cast<int>(item.error));
            return 11;
        }
    }
    return 0;
}

int trustTest(const std::filesystem::path& certificate)
{
    for (const bool wrongHostname : {false, true}) {
        Observation observation{};
        Fixture server{"", certificate};
        if (!server.good) {
            return 20;
        }
        auto endpoint = server.endpoint();
        if (wrongHostname) {
            endpoint.hostname = "wrong.invalid";
        } else {
            endpoint.caFile.clear();
        }
        auto client = HttpsTransport::create(endpoint);
        auto value = request();
        if (!client || !value || !(*client)->submit(*value, observation.callback()) ||
            !pump(server, **client, observation) ||
            !failed(observation, Error::TlsFailure, Delivery::NotSent) || server.read) {
            return 21;
        }
    }

    HttpsEndpoint invalid{.address = "127.0.0.1", .hostname = "localhost\r\nX-Test: bad"};
    if (HttpsTransport::create(invalid)) {
        return 22;
    }
    invalid.hostname = "localhost";
    invalid.target = "https://example.invalid/";
    return HttpsTransport::create(invalid) ? 23 : 0;
}

int controlsTest(const std::filesystem::path& certificate)
{
    Observation observation{};
    Fixture server{"", certificate};
    if (!server.good) {
        return 30;
    }
    auto client = HttpsTransport::create(server.endpoint());
    std::stop_source stop{};
    auto value = request(1024, stop.get_token());
    if (!client || !value || !(*client)->submit(*value, observation.callback()) ||
        !pump(server, **client, observation, true) || !stop.request_stop() ||
        !pump(server, **client, observation) ||
        !failed(observation, Error::Cancelled, Delivery::Unknown) || !(*client)->idle()) {
        return 31;
    }

    Observation late{};
    const auto now = Clock::now();
    auto expired = transport::Request::create(
        "request", {.deadline = now + std::chrono::milliseconds{20}}, now);
    if (!expired || !(*client)->submit(std::move(*expired), late.callback())) {
        return 32;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds{30});
    (*client)->poll();
    return failed(late, Error::DeadlineExceeded, Delivery::NotSent) && (*client)->idle() ? 0 : 33;
}

}

int main(int argc, char** argv)
{
    if (argc != 3) {
        return 1;
    }
    const std::string_view test{argv[1]};
    const std::filesystem::path certificate{argv[2]};
    if (test == "success") {
        return successTest(certificate);
    }
    if (test == "limits") {
        return limitsTest(certificate);
    }
    if (test == "trust") {
        return trustTest(certificate);
    }
    if (test == "controls") {
        return controlsTest(certificate);
    }
    return 1;
}
