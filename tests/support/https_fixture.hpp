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
#include <openssl/evp.h>
#include <openssl/pem.h>
#include <openssl/x509v3.h>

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
