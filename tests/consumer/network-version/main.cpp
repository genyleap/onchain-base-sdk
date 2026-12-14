#include <expected>
#include <memory>
#include <print>
#include <string>

#include <openssl/crypto.h>

import onchain.transport.https;
import onchain.transport.websocket;

int main(int argc, char** argv)
{
    static_assert(OPENSSL_VERSION_NUMBER >= 0x30500000L);
    if (argc != 2 || OpenSSL_version_num() < 0x30500000L) {
        return 1;
    }

    namespace transport = onchain::transport;
    const auto https = transport::HttpsTransport::create(
        {.address = "127.0.0.1", .hostname = "example.invalid", .caFile = argv[1]});
    const auto http = transport::HttpsHttpTransport::create(
        {.address = "127.0.0.1", .hostname = "example.invalid", .caFile = argv[1]});
    const auto wss = transport::WssTransport::create(
        {.address = "127.0.0.1", .hostname = "example.invalid", .caFile = argv[1]});
    const auto session = transport::WssSession::create(
        {.address = "127.0.0.1", .hostname = "example.invalid", .caFile = argv[1]});
    if (!https || !http || !wss || !session) {
        return 2;
    }
    std::println(
        "Headers: {}; loaded crypto runtime: {}",
        OPENSSL_VERSION_TEXT,
        OpenSSL_version(OPENSSL_VERSION));
    return 0;
}
