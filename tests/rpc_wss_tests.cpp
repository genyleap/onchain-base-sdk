#include <chrono>
#include <cstddef>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <variant>

#include "support/wss_fixture.hpp"

import onchain.rpc.client;
import onchain.rpc.codec;
import onchain.transport;
import onchain.transport.websocket;

namespace {

namespace rpc = onchain::rpc::client;

namespace codec = onchain::rpc::codec;

namespace transport = onchain::transport;

using onchain::test::wss::Fixture;

using transport::Clock;

using transport::Delivery;

using transport::WssTransport;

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
    auto backend = WssTransport::create(
        {.address = "127.0.0.1",
         .hostname = "localhost",
         .target = "/rpc",
         .port = server.port(),
         .caFile = server.certificate.string()});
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
    return observation.calls == 1 && (*backend)->idle() && server.read && server.receivedText &&
           server.received == R"({"jsonrpc":"2.0","id":"1","method":"eth_chainId","params":[]})";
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
        Fixture server{R"({"jsonrpc":"2.0","id":"1","result":"0x14a34"})", certificate};
        return exchange(server, observation) && observation.result && *observation.result &&
                       std::holds_alternative<codec::Success>(**observation.result) &&
                       std::get<codec::Success>(**observation.result).json == R"("0x14a34")"
                   ? 0
                   : 2;
    }
    if (test == "remote-error") {
        Fixture server{
            R"({"jsonrpc":"2.0","id":"1","error":{"code":-32601,"message":"Missing"}})",
            certificate};
        return exchange(server, observation) && observation.result && *observation.result &&
                       std::holds_alternative<codec::RemoteError>(**observation.result) &&
                       std::get<codec::RemoteError>(**observation.result).code == -32601
                   ? 0
                   : 3;
    }
    if (test == "correlation") {
        Fixture server{R"({"jsonrpc":"2.0","id":"2","result":null})", certificate};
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
    if (test == "notification") {
        // A one-shot exchange never accepts a notification as correlated success.
        Fixture server{
            R"({"jsonrpc":"2.0","method":"eth_subscription","params":{"subscription":"0x1","result":null}})",
            certificate};
        return exchange(server, observation) && observation.result && !*observation.result &&
                       observation.result->error().delivery == Delivery::ReplyReceived &&
                       std::holds_alternative<codec::Error>(observation.result->error().cause)
                   ? 0
                   : 6;
    }
    if (test == "binary") {
        Fixture server{R"({"jsonrpc":"2.0","id":"1","result":null})", certificate, true};
        return exchange(server, observation) &&
                       failed(observation, transport::Error::InvalidReply, Delivery::ReplyReceived)
                   ? 0
                   : 7;
    }
    return 1;
}
