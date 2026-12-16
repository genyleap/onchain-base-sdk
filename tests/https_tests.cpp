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

#include "support/https_fixture.hpp"

import onchain.transport;
import onchain.transport.https;
import onchain.transport.http;

namespace {

namespace http = boost::beast::http;

namespace transport = onchain::transport;

namespace exchange = transport::http;

using transport::Delivery;

using transport::Error;

using transport::HttpsEndpoint;

using transport::HttpsTransport;

using transport::Clock;

using onchain::test::https::Fixture;

HttpsEndpoint endpoint(const Fixture& fixture)
{
    return {
        .address = "127.0.0.1",
        .hostname = "localhost",
        .target = "/rpc",
        .port = fixture.port(),
        .caFile = fixture.publicCertificate.string()};
}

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

template <typename Client, typename Observed>
bool pump(Fixture& server, Client& client, const Observed& observation, bool untilRead = false)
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
    auto client = HttpsTransport::create(endpoint(server));
    auto value = request();
    if (!client || !(*client)->matchesEndpoint("LOCALHOST", server.port(), "/rpc") ||
        (*client)->matchesEndpoint("wrong.invalid", server.port(), "/rpc") ||
        (*client)->matchesEndpoint("localhost.", server.port(), "/rpc") ||
        (*client)->matchesEndpoint("localhost", 0, "/rpc") ||
        (*client)->matchesEndpoint("localhost", server.port(), "/RPC") ||
        (*client)->matchesEndpoint("localhost", server.port(), "/rpc?other=1") ||
        !(*client)->idle() || server.read || observation.calls != 0 ||
        !value || !(*client)->submit(*value, observation.callback()) ||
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
                       "localhost:" + std::to_string(endpoint(server).port)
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
        auto client = HttpsTransport::create(endpoint(server));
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
        auto route = endpoint(server);
        if (wrongHostname) {
            route.hostname = "wrong.invalid";
        } else {
            route.caFile.clear();
        }
        auto client = HttpsTransport::create(route);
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
    if (HttpsTransport::create(invalid)) {
        return 23;
    }
    invalid.address.clear();
    invalid.target = "/rpc?policy=example";
    const auto resolved = HttpsTransport::createResolved(invalid);
    if (!resolved) {
        return 24;
    }
    invalid.target = "/rpc?policy=other";
    return (*resolved)->matchesEndpoint("localhost", 443, "/rpc?policy=example") &&
                   !(*resolved)->matchesEndpoint("localhost", 443, invalid.target) &&
                   !(*resolved)->matchesEndpoint("localhost", 443, "/rpc") &&
                   (*resolved)->idle()
               ? 0
               : 25;
}

int controlsTest(const std::filesystem::path& certificate)
{
    Observation observation{};
    Fixture server{"", certificate};
    if (!server.good) {
        return 30;
    }
    auto client = HttpsTransport::create(endpoint(server));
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

int lifecycleTest(const std::filesystem::path& certificate)
{
    // Connection closed before the advertised body is complete.
    {
        Observation observation{};
        Fixture server{"HTTP/1.1 200 OK\r\nContent-Length: 4\r\n\r\nnu", certificate, true};
        auto client = HttpsTransport::create(endpoint(server));
        auto value = request();
        if (!server.good || !client || !value ||
            !(*client)->submit(*value, observation.callback()) ||
            !pump(server, **client, observation) ||
            !failed(observation, Error::InvalidReply, Delivery::Unknown) || !(*client)->idle()) {
            return 40;
        }
    }

    // Explicit cancellation before I/O and defensive destruction after a write.
    {
        Observation cancelled{}, destroyed{};
        Fixture server{"", certificate};
        auto client = HttpsTransport::create(endpoint(server));
        auto value = request();
        if (!server.good || !client || !value || !(*client)->submit(*value, cancelled.callback())) {
            return 41;
        }
        (*client)->cancel();
        (*client)->poll();
        (*client)->poll();
        if (!failed(cancelled, Error::Cancelled, Delivery::NotSent) || !(*client)->idle() ||
            !(*client)->submit(*value, destroyed.callback()) ||
            !pump(server, **client, destroyed, true)) {
            return 42;
        }
        client->reset();
        if (!failed(destroyed, Error::Cancelled, Delivery::Unknown)) {
            return 43;
        }
    }

    // Deadline after an actual request reached the peer.
    {
        Observation observation{};
        Fixture server{"", certificate};
        auto client = HttpsTransport::create(endpoint(server));
        const auto now = Clock::now();
        auto value =
            transport::Request::create("request", {.deadline = now + std::chrono::seconds{2}}, now);
        if (!server.good || !client || !value ||
            !(*client)->submit(*value, observation.callback()) ||
            !pump(server, **client, observation, true) || !pump(server, **client, observation) ||
            !failed(observation, Error::DeadlineExceeded, Delivery::Unknown)) {
            return 44;
        }
    }
    return 0;
}

int dnsTest(const std::filesystem::path& certificate)
{
    Observation cancelled{}, received{};
    Fixture server{"HTTP/1.1 200 OK\r\nContent-Length: 4\r\n\r\nnull", certificate};
    if (!server.good) {
        return 50;
    }
    auto route = endpoint(server);
    if (HttpsTransport::createResolved(route)) {
        return 51;
    }
    route.address.clear();
    if (HttpsTransport::create(route)) {
        return 52;
    }
    auto client = HttpsTransport::createResolved(route);
    auto value = request();
    if (!client || !value || !(*client)->submit(*value, cancelled.callback()) ||
        cancelled.calls != 0) {
        return 53;
    }

    // Start the lookup, but do not progress a subsequent TCP connect.
    (*client)->poll();
    (*client)->cancel();
    (*client)->poll();
    if (!failed(cancelled, Error::Cancelled, Delivery::NotSent)) {
        return 54;
    }
    const auto drainDeadline = Clock::now() + std::chrono::seconds{3};
    while (!(*client)->idle() && Clock::now() < drainDeadline) {
        (*client)->poll();
        std::this_thread::sleep_for(std::chrono::milliseconds{1});
    }
    if (!(*client)->idle() || cancelled.calls != 1 || server.read ||
        !(*client)->submit(*value, received.callback()) || !pump(server, **client, received)) {
        return 55;
    }
    return received.calls == 1 && received.result && *received.result &&
                   **received.result == "null" && server.read && (*client)->idle() &&
                   server.request.get()[http::field::host] ==
                       "localhost:" + std::to_string(server.port())
               ? 0
               : 56;
}

struct HttpObservation final {
    std::size_t calls{};
    std::optional<exchange::Result> result{};

    auto callback() -> exchange::Completion
    {
        return [this](exchange::Result value) noexcept {
            ++calls;
            result.emplace(std::move(value));
        };
    }
};

auto origin(const Fixture& fixture) -> transport::HttpsOrigin
{
    return {
        .address = "127.0.0.1",
        .hostname = "localhost",
        .port = fixture.port(),
        .caFile = fixture.publicCertificate.string()};
}

auto httpRequest(
    exchange::Method method = exchange::Method::Get,
    std::stop_token stop = {},
    std::size_t limit = 1024)
{
    const exchange::FieldView fields[]{{"X-Test", "fixture"}};
    return exchange::Request::create(
        method,
        "/premium?unit=1",
        fields,
        method == exchange::Method::Post ? "data" : "",
        {.deadline = Clock::now() + std::chrono::seconds{5},
         .cancellation = stop,
         .replyLimit = limit},
        Clock::now());
}

int httpStatusTest(const std::filesystem::path& certificate)
{
    for (const auto method : {exchange::Method::Get, exchange::Method::Post}) {
        HttpObservation observation{};
        Fixture server{
            "HTTP/1.1 402 Payment Required\r\nPayment-Required: first\r\n"
            "X-Other: value\r\npayment-required: second\r\nContent-Length: 0\r\n\r\n",
            certificate};
        auto client = transport::HttpsHttpTransport::create(origin(server));
        auto value = httpRequest(method);
        if (!server.good || !client || !value ||
            !(*client)->submit(*value, observation.callback()) ||
            (*client)->submit(*value, observation.callback()) ||
            !pump(server, **client, observation) || !observation.result || !*observation.result ||
            observation.calls != 1 || !(*client)->idle()) {
            return 60;
        }
        const auto& response = **observation.result;
        std::size_t count{};
        for (const auto& field : response.fields()) {
            if (field.name == "Payment-Required" || field.name == "payment-required") {
                if (count >= 2 || field.value != (count == 0 ? "first" : "second")) {
                    return 61;
                }
                ++count;
            }
        }
        const auto& incoming = server.request.get();
        if (response.status() != 402 || !response.body().empty() || count != 2 ||
            incoming.method() !=
                (method == exchange::Method::Get ? http::verb::get : http::verb::post) ||
            incoming.target() != "/premium?unit=1" || incoming["X-Test"] != "fixture" ||
            incoming.body() != value->body()) {
            return 62;
        }
    }
    HttpObservation observation{};
    Fixture server{"HTTP/1.1 429 Too Many Requests\r\nContent-Length: 4\r\n\r\nslow", certificate};
    auto client = transport::HttpsHttpTransport::create(origin(server));
    auto value = httpRequest();
    return server.good && client && value && (*client)->submit(*value, observation.callback()) &&
                   pump(server, **client, observation) && observation.result &&
                   *observation.result && (**observation.result).status() == 429 &&
                   (**observation.result).body() == "slow"
               ? 0
               : 63;
}

int httpRejectionsTest(const std::filesystem::path& certificate)
{
    const std::string_view replies[]{
        "HTTP/1.1 200 OK\r\nTransfer-Encoding: gzip, chunked\r\n\r\n1\r\nx\r\n0\r\n\r\n",
        "HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\nTrailer: X-Test\r\n\r\n0\r\nX-Test: value\r\n\r\n",
        "HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n1\r\nx\r\n0\r\nX-Test: value\r\n\r\n",
        "HTTP/1.1 200 OK\r\nTrailer: Payment-Required\r\nContent-Length: 0\r\n\r\n",
        "HTTP/1.1 101 Switching Protocols\r\nConnection: upgrade\r\nUpgrade: websocket\r\n\r\n",
        "HTTP/1.1 200 OK\r\nContent-Encoding: gzip\r\nContent-Length: 1\r\n\r\nx",
        "HTTP/1.1 200 OK\r\nConnection: close\r\n\r\nx"};
    for (const auto reply : replies) {
        HttpObservation observation{};
        Fixture server{std::string{reply}, certificate};
        auto client = transport::HttpsHttpTransport::create(origin(server));
        auto value = httpRequest();
        if (!server.good || !client || !value ||
            !(*client)->submit(*value, observation.callback()) ||
            !pump(server, **client, observation) || observation.calls != 1 || !observation.result ||
            *observation.result || observation.result->error().code != Error::InvalidReply ||
            !(*client)->idle()) {
            return 70;
        }
    }
    HttpObservation observation{};
    Fixture server{"HTTP/1.1 200 OK\r\nContent-Length: 5\r\n\r\nabcde", certificate};
    auto client = transport::HttpsHttpTransport::create(origin(server));
    auto value = httpRequest(exchange::Method::Get, {}, 4);
    return server.good && client && value && (*client)->submit(*value, observation.callback()) &&
                   pump(server, **client, observation) && observation.result &&
                   !*observation.result && observation.result->error().code == Error::SizeLimit
               ? 0
               : 71;
}

int httpChunkedTest(const std::filesystem::path& certificate)
{
    for (const auto method : {exchange::Method::Get, exchange::Method::Post}) {
        HttpObservation observation{};
        Fixture server{
            "HTTP/1.1 200 OK\r\nTransfer-Encoding: Chunked\r\n"
            "X-Test: first\r\nx-test: second\r\n\r\n"
            "2\r\nab\r\n3\r\ncde\r\n0\r\n\r\n",
            certificate};
        auto client = transport::HttpsHttpTransport::create(origin(server));
        auto value = httpRequest(method, {}, 5);
        if (!server.good || !client || !value ||
            !(*client)->submit(*value, observation.callback()) ||
            !pump(server, **client, observation) || observation.calls != 1 || !observation.result ||
            !*observation.result || !(*client)->idle()) {
            return 72;
        }
        const auto& reply = **observation.result;
        if (reply.status() != 200 || reply.body() != "abcde" || reply.fields().size() != 3) {
            return 73;
        }
    }
    const auto check = [&](std::string reply, std::size_t limit, std::optional<Error> expected) {
        HttpObservation observation{};
        Fixture server{std::move(reply), certificate};
        auto client = transport::HttpsHttpTransport::create(origin(server));
        auto request = httpRequest(exchange::Method::Get, {}, limit);
        if (!server.good || !client || !request ||
            !(*client)->submit(*request, observation.callback()) ||
            !pump(server, **client, observation) || observation.calls != 1 || !observation.result ||
            !(*client)->idle()) {
            return false;
        }
        if (expected) {
            return !*observation.result && observation.result->error().code == *expected;
        }
        return *observation.result && (**observation.result).status() == 402 &&
               (**observation.result).body().empty();
    };
    return check(
               "HTTP/1.1 402 Payment Required\r\nTransfer-Encoding: chunked\r\n\r\n0\r\n\r\n",
               1,
               {}) &&
                   check(
                       "HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n3\r\nabc\r\n2\r\nde\r\n0\r\n\r\n",
                       4,
                       Error::SizeLimit) &&
                   check(
                       "HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n1\r\nx\r\n0\r\nX-Test: value\r\n\r\n",
                       4,
                       Error::InvalidReply) &&
                   check(
                       "HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\ninvalid\r\n",
                       4,
                       Error::InvalidReply)
               ? 0
               : 74;
}

int httpControlsTest(const std::filesystem::path& certificate)
{
    HttpObservation observation{};
    Fixture server{"", certificate};
    auto client = transport::HttpsHttpTransport::create(origin(server));
    std::stop_source stop{};
    auto value = httpRequest(exchange::Method::Get, stop.get_token());
    if (!server.good || !client || !value || !(*client)->submit(*value, observation.callback()) ||
        !pump(server, **client, observation, true) || !stop.request_stop() ||
        !pump(server, **client, observation) || observation.calls != 1 || !observation.result ||
        *observation.result ||
        observation.result->error() != transport::Failure{Error::Cancelled, Delivery::Unknown} ||
        !(*client)->idle()) {
        return 80;
    }
    HttpObservation wrongHost{};
    Fixture wrongServer{"", certificate};
    auto route = origin(wrongServer);
    route.hostname = "wrong.invalid";
    auto wrong = transport::HttpsHttpTransport::create(route);
    auto request = httpRequest();
    return wrongServer.good && wrong && request &&
                   (*wrong)->submit(*request, wrongHost.callback()) &&
                   pump(wrongServer, **wrong, wrongHost) && wrongHost.result &&
                   !*wrongHost.result &&
                   wrongHost.result->error() ==
                       transport::Failure{Error::TlsFailure, Delivery::NotSent} &&
                   !wrongServer.read
               ? 0
               : 81;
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
    if (test == "lifecycle") {
        return lifecycleTest(certificate);
    }
    if (test == "dns") {
        return dnsTest(certificate);
    }
    if (test == "http-status") {
        return httpStatusTest(certificate);
    }
    if (test == "http-rejections") {
        return httpRejectionsTest(certificate);
    }
    if (test == "http-chunked") {
        return httpChunkedTest(certificate);
    }
    if (test == "http-controls") {
        return httpControlsTest(certificate);
    }
    return 1;
}
