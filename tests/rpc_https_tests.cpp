#include <chrono>
#include <cstddef>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <variant>

#include "support/https_fixture.hpp"

import onchain.rpc.client;
import onchain.rpc.codec;
import onchain.transport;
import onchain.transport.https;

namespace {

namespace rpc = onchain::rpc::client;

namespace codec = onchain::rpc::codec;

namespace transport = onchain::transport;

using onchain::test::https::Fixture;

using transport::Clock;

using transport::Delivery;

using transport::HttpsTransport;

struct Observation final {
    std::size_t calls{};
    std::optional<rpc::Result> result{};

    [[nodiscard]] rpc::Completion callback()
    {
        return [this](rpc::Result reply) noexcept {
            ++calls;
            result.emplace(std::move(reply));
        };
    }
};

std::string wire(std::string_view body)
{
    return "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nContent-Length: " +
           std::to_string(body.size()) + "\r\n\r\n" + std::string{body};
}

template <typename E>
bool failed(const Observation& observation, E error, Delivery delivery)
{
    return observation.calls == 1 && observation.result && !*observation.result &&
           observation.result->error().delivery == delivery &&
           std::holds_alternative<E>(observation.result->error().cause) &&
           std::get<E>(observation.result->error().cause) == error;
}

bool exchange(Fixture& server, Observation& observation, bool cancel = false)
{
    if (!server.good) {
        return false;
    }
    auto backend = HttpsTransport::create(
        {.address = "127.0.0.1",
         .hostname = "localhost",
         .target = "/rpc",
         .port = server.port(),
         .caFile = server.publicCertificate.string()});
    if (!backend) {
        return false;
    }
    rpc::Client client{**backend};
    const auto accepted = client.submit(
        "eth_chainId",
        "[]",
        {.deadline = Clock::now() + std::chrono::seconds{5}},
        observation.callback());
    if (!accepted || accepted->value != 1 || observation.calls != 0) {
        return false;
    }
    const auto end = Clock::now() + std::chrono::seconds{3};
    while (Clock::now() < end && observation.calls == 0) {
        (*backend)->poll();
        server.poll();
        if (cancel && server.read) {
            (*backend)->cancel();
        }
        std::this_thread::sleep_for(std::chrono::milliseconds{1});
    }
    (*backend)->poll();
    return observation.calls == 1 && (*backend)->idle() && server.read &&
           server.request.get().body() ==
               R"({"jsonrpc":"2.0","id":"1","method":"eth_chainId","params":[]})";
}

}

int main(int argc, char** argv)
{
    if (argc != 3) {
        return 1;
    }
    const std::string_view test{argv[1]};
    const std::filesystem::path certificate{argv[2]};
    Observation observation{};
    if (test == "success") {
        // Mock Base Sepolia response, not a live network identity assertion.
        Fixture server{wire(R"({"jsonrpc":"2.0","id":"1","result":"0x14a34"})"), certificate};
        return exchange(server, observation) && observation.result && *observation.result &&
                       std::holds_alternative<codec::Success>(**observation.result) &&
                       std::get<codec::Success>(**observation.result).json == R"("0x14a34")"
                   ? 0
                   : 2;
    }
    if (test == "remote-error") {
        Fixture server{
            wire(R"({"jsonrpc":"2.0","id":"1","error":{"code":-32601,"message":"Missing"}})"),
            certificate};
        return exchange(server, observation) && observation.result && *observation.result &&
                       std::holds_alternative<codec::RemoteError>(**observation.result) &&
                       std::get<codec::RemoteError>(**observation.result).code == -32601
                   ? 0
                   : 3;
    }
    if (test == "correlation") {
        Fixture server{wire(R"({"jsonrpc":"2.0","id":"2","result":null})"), certificate};
        return exchange(server, observation) &&
                       failed(
                           observation, codec::Error::CorrelationMismatch, Delivery::ReplyReceived)
                   ? 0
                   : 4;
    }
    if (test == "cancel") {
        Fixture server{"", certificate};
        return exchange(server, observation, true) &&
                       failed(observation, transport::Error::Cancelled, Delivery::Unknown)
                   ? 0
                   : 5;
    }
    if (test == "rate-limit") {
        Fixture server{
            "HTTP/1.1 429 Too Many Requests\r\nContent-Length: 4\r\n\r\nnull", certificate};
        return exchange(server, observation) &&
                       failed(observation, transport::Error::RateLimited, Delivery::ReplyReceived)
                   ? 0
                   : 6;
    }
    return 1;
}
