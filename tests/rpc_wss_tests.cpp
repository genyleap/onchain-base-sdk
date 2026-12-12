#include <chrono>
#include <cstddef>
#include <filesystem>
#include <optional>
#include <stop_token>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <variant>
#include <vector>
#include <expected>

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

bool pumpSession(Fixture& server, transport::WssSession& session)
{
    const auto end = Clock::now() + std::chrono::seconds{4};
    while (Clock::now() < end) {
        session.poll();
        server.poll();
        if (!session.busy()) {
            return true;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds{1});
    }
    return false;
}

int routedSession(const std::filesystem::path& certificate, bool unknown)
{
    const auto notification =
        unknown
            ? R"({"jsonrpc":"2.0","method":"eth_subscription","params":{"subscription":"0x99","result":null}})"
            : R"({"jsonrpc":"2.0","method":"eth_subscription","params":{"subscription":"0x01","result":{"number":"0x2"}}})";
    Fixture server{
        "",
        certificate,
        false,
        true,
        false,
        {{R"({"jsonrpc":"2.0","id":"1","result":"0x01"})"},
         {notification, R"({"jsonrpc":"2.0","id":"2","result":"0x14a34"})"}}};
    std::optional<transport::SessionStatus> status{};
    std::optional<transport::Result> received{};
    auto session = transport::WssSession::create(
        {.address = "127.0.0.1",
         .hostname = "localhost",
         .target = "/rpc",
         .port = server.port(),
         .caFile = server.certificate.string()});
    codec::SessionRouter router{};
    const auto options = [] {
        return transport::Options{.deadline = Clock::now() + std::chrono::seconds{5}};
    };
    const auto done = [&](transport::SessionStatus result) noexcept {
        status.emplace(std::move(result));
    };
    const auto send = [&](std::string_view method, std::string_view params) {
        const auto request = router.begin(method, params);
        status.reset();
        if (!request || !(*session)->send(request->wire, options(), done) ||
            !pumpSession(server, **session) || !status || !*status) {
            router.invalidate();
            (*session)->abort();
            return false;
        }
        return true;
    };
    const auto receive = [&]() -> std::expected<codec::Inbound, codec::RoutingFailure> {
        received.reset();
        if (!(*session)->receive(
                options(),
                [&](transport::Result result) noexcept {
                    received.emplace(std::move(result));
                }) ||
            !pumpSession(server, **session) || !received || !*received) {
            router.invalidate();
            (*session)->abort();
            return std::unexpected{codec::RoutingFailure{codec::RoutingError::Closed}};
        }
        auto message = router.route(**received);
        if (!message) {
            (*session)->abort();
        }
        return message;
    };
    if (!server.good || !session || !(*session)->connect(options(), done) ||
        !pumpSession(server, **session) || !status || !*status ||
        !send("eth_subscribe", R"(["newHeads"])")) {
        return 10;
    }
    const auto acknowledged = receive();
    if (!acknowledged || !std::holds_alternative<codec::Response>(*acknowledged)) {
        return 11;
    }
    const auto& reply = std::get<codec::Response>(*acknowledged).reply;
    if (!std::holds_alternative<codec::Success>(reply) ||
        std::get<codec::Success>(reply).json != R"("0x01")" ||
        !router.registerSubscription("0x01") || !send("eth_chainId", "[]")) {
        return 12;
    }
    const auto event = receive();
    if (unknown) {
        return !event && std::holds_alternative<codec::RoutingError>(event.error()) &&
                       std::get<codec::RoutingError>(event.error()) ==
                           codec::RoutingError::UnknownSubscription &&
                       !router.active() && !router.pending() && router.subscriptionCount() == 0 &&
                       (*session)->state() == transport::SessionState::Failed
                   ? 0
                   : 13;
    }
    if (!event || !std::holds_alternative<codec::SubscriptionNotification>(*event) ||
        std::get<codec::SubscriptionNotification>(*event).subscription != "0x01" ||
        std::get<codec::SubscriptionNotification>(*event).result.json != R"({"number":"0x2"})" ||
        !router.pending() || router.pending()->value != 2) {
        return 14;
    }
    const auto response = receive();
    if (!response || !std::holds_alternative<codec::Response>(*response) ||
        !std::holds_alternative<codec::Success>(std::get<codec::Response>(*response).reply) ||
        std::get<codec::Success>(std::get<codec::Response>(*response).reply).json !=
            R"("0x14a34")" ||
        router.pending() || server.messages != 2) {
        return 15;
    }
    status.reset();
    if (!(*session)->close(options(), done) || !pumpSession(server, **session) || !status ||
        !*status) {
        return 16;
    }
    router.invalidate();
    return (*session)->state() == transport::SessionState::Closed ? 0 : 17;
}

int subscriptionSession(const std::filesystem::path& certificate, bool cancel)
{
    const std::string first{
        R"({"jsonrpc":"2.0","method":"eth_subscription","params":{"subscription":"0x01","result":{"number":"0x2"}}})"};
    const std::string second{
        R"({"jsonrpc":"2.0","method":"eth_subscription","params":{"subscription":"0x01","result":{"number":"0x3"}}})"};
    Fixture server{
        "",
        certificate,
        false,
        true,
        false,
        {{R"({"jsonrpc":"2.0","id":"1","result":"0x01"})", first},
         cancel ? std::vector<std::string>{}
                : std::vector<std::string>{second, R"({"jsonrpc":"2.0","id":"2","result":true})"}}};
    std::optional<transport::SessionStatus> status{};
    std::optional<transport::Result> received{};
    auto session = transport::WssSession::create(
        {.address = "127.0.0.1",
         .hostname = "localhost",
         .target = "/rpc",
         .port = server.port(),
         .caFile = server.certificate.string()});
    codec::SubscriptionSession lifecycle;
    const auto options = [](std::stop_token stop = {}) {
        return transport::Options{
            .deadline = Clock::now() + std::chrono::seconds{5}, .cancellation = stop};
    };
    const auto done = [&](transport::SessionStatus result) noexcept {
        status.emplace(std::move(result));
    };
    const auto send = [&](const auto& request) {
        status.reset();
        if (!request || !(*session)->send(request->wire, options(), done) ||
            !pumpSession(server, **session) || !status || !*status) {
            lifecycle.abandon();
            (*session)->abort();
            return false;
        }
        return true;
    };
    const auto receive = [&] {
        received.reset();
        if (!(*session)->receive(
                options(),
                [&](transport::Result result) noexcept {
                    received.emplace(std::move(result));
                }) ||
            !pumpSession(server, **session) || !received || !*received ||
            !lifecycle.receive(**received)) {
            lifecycle.abandon();
            (*session)->abort();
            return false;
        }
        return true;
    };
    if (!server.good || !session || !(*session)->connect(options(), done) ||
        !pumpSession(server, **session) || !status || !*status ||
        !send(lifecycle.subscribe(R"(["newHeads"])")) || !receive() ||
        lifecycle.phase() != codec::SubscriptionPhase::Active || !receive() ||
        lifecycle.queued() != 1 ||
        server.received !=
            R"({"jsonrpc":"2.0","id":"1","method":"eth_subscribe","params":["newHeads"]})" ||
        !send(lifecycle.unsubscribe()) ||
        lifecycle.phase() != codec::SubscriptionPhase::UnsubscribePending) {
        return 20;
    }
    if (cancel) {
        std::stop_source stop;
        received.reset();
        if (!(*session)->receive(
                options(stop.get_token()),
                [&](transport::Result result) noexcept {
                    received.emplace(std::move(result));
                }) ||
            !stop.request_stop() || !pumpSession(server, **session) || !received || *received ||
            received->error().code != transport::Error::Cancelled) {
            return 21;
        }
        lifecycle.abandon();
        (*session)->abort();
        const auto event = lifecycle.pop();
        return lifecycle.phase() == codec::SubscriptionPhase::Failed && event &&
                       event->result.json == R"({"number":"0x2"})" && !lifecycle.pop() &&
                       !lifecycle.subscribe(R"(["newHeads"])") &&
                       (*session)->state() == transport::SessionState::Failed
                   ? 0
                   : 22;
    }
    if (!receive() || lifecycle.queued() != 2 || !receive() ||
        lifecycle.phase() != codec::SubscriptionPhase::Closed || server.messages != 2 ||
        server.received !=
            R"({"jsonrpc":"2.0","id":"2","method":"eth_unsubscribe","params":["0x01"]})") {
        return 23;
    }
    const auto firstEvent = lifecycle.pop();
    const auto secondEvent = lifecycle.pop();
    if (!firstEvent || !secondEvent || firstEvent->result.json != R"({"number":"0x2"})" ||
        secondEvent->result.json != R"({"number":"0x3"})" || lifecycle.pop()) {
        return 24;
    }
    status.reset();
    if (!(*session)->close(options(), done) || !pumpSession(server, **session) || !status ||
        !*status || (*session)->state() != transport::SessionState::Closed) {
        return 25;
    }
    return 0;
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
    if (test == "session-route") {
        return routedSession(certificate, false);
    }
    if (test == "session-unknown") {
        return routedSession(certificate, true);
    }
    if (test == "subscription-session") {
        return subscriptionSession(certificate, false);
    }
    if (test == "subscription-cancel") {
        return subscriptionSession(certificate, true);
    }
    return 1;
}
