#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <stop_token>
#include <thread>
#include <utility>

#include "support/wss_fixture.hpp"

import onchain.transport;
import onchain.transport.websocket;

namespace {

namespace transport = onchain::transport;

using transport::Clock;

using transport::Delivery;

using transport::Error;

using transport::WssEndpoint;

using transport::WssTransport;

using onchain::test::wss::Fixture;

WssEndpoint endpoint(const Fixture& server)
{
    return {
        .address = "127.0.0.1",
        .hostname = "localhost",
        .target = "/rpc",
        .port = server.port(),
        .caFile = server.certificate.string()};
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
    auto client = WssTransport::create(endpoint(server));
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
        auto client = WssTransport::create(endpoint(server));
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
        auto route = endpoint(server);
        if (wrongHostname) {
            route.hostname = "wrong.invalid";
        } else {
            route.caFile.clear();
        }
        auto client = WssTransport::create(route);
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
    auto client = WssTransport::create(endpoint(server));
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

using transport::WssSession;

using transport::SessionState;

struct StatusObservation final {
    std::size_t calls{};
    std::optional<transport::SessionStatus> result{};

    [[nodiscard]] transport::SessionCompletion callback()
    {
        return [this](transport::SessionStatus status) noexcept {
            ++calls;
            result.emplace(std::move(status));
        };
    }

    [[nodiscard]] bool succeeded() const
    {
        return calls == 1 && result && *result;
    }
};

transport::Options controls(std::size_t limit = 1024)
{
    return {.deadline = Clock::now() + std::chrono::seconds{5}, .replyLimit = limit};
}

bool pumpSession(Fixture& server, WssSession& session)
{
    const auto end = Clock::now() + std::chrono::seconds{5};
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

int sessionTest(const std::filesystem::path& path)
{
    StatusObservation opened{}, closed{};
    Fixture server{"", path, false, true};
    auto session = WssSession::create(endpoint(server));
    if (!server.good || !session || (*session)->state() != SessionState::Idle ||
        (*session)->send("before", controls(), opened.callback()) ||
        !(*session)->connect(controls(), opened.callback()) ||
        (*session)->state() != SessionState::Connecting || opened.calls != 0 ||
        (*session)->connect(controls(), opened.callback()) || !pumpSession(server, **session) ||
        !opened.succeeded() || (*session)->state() != SessionState::Open) {
        return 50;
    }
    for (const std::string_view message : {"first", "second", "third"}) {
        StatusObservation sent{};
        Observation received{};
        auto payload = std::string{message};
        if (!(*session)->send(payload, controls(), sent.callback()) ||
            (*session)->receive(controls(), received.callback())) {
            return 51;
        }
        payload.clear();
        if (!pumpSession(server, **session) || !sent.succeeded() ||
            (*session)->state() != SessionState::Open ||
            !(*session)->receive(controls(), received.callback()) ||
            !pumpSession(server, **session) || received.calls != 1 || !received.result ||
            !*received.result || **received.result != message ||
            (*session)->state() != SessionState::Open) {
            return 52;
        }
    }
    if (server.messages != 3 || !(*session)->close(controls(), closed.callback()) ||
        (*session)->state() != SessionState::Closing || !pumpSession(server, **session) ||
        !closed.succeeded() || (*session)->state() != SessionState::Closed ||
        (*session)->connect(controls(), opened.callback())) {
        return 53;
    }
    (*session)->poll();
    return closed.calls == 1 ? 0 : 54;
}

int sessionFailureTest(const std::filesystem::path& path)
{
    // A bounded receive failure terminates the logical connection.
    {
        StatusObservation opened{}, sent{};
        Observation received{};
        Fixture server{std::string(128, 'x'), path, false, true};
        auto session = WssSession::create(endpoint(server));
        if (!server.good || !session || !(*session)->connect(controls(), opened.callback()) ||
            !pumpSession(server, **session) || !opened.succeeded() ||
            !(*session)->send("request", controls(), sent.callback()) ||
            !pumpSession(server, **session) || !sent.succeeded() ||
            !(*session)->receive(controls(4), received.callback()) ||
            !pumpSession(server, **session) ||
            !failed(received, Error::SizeLimit, Delivery::Unknown) ||
            (*session)->state() != SessionState::Failed ||
            (*session)->receive(controls(), received.callback())) {
            return 60;
        }
    }
    // Abort before the accepted send starts: no application bytes were sent.
    {
        StatusObservation opened{}, sent{};
        Fixture server{"", path};
        auto session = WssSession::create(endpoint(server));
        if (!server.good || !session || !(*session)->connect(controls(), opened.callback()) ||
            !pumpSession(server, **session) || !opened.succeeded() ||
            !(*session)->send("request", controls(), sent.callback())) {
            return 61;
        }
        (*session)->abort();
        (*session)->poll();
        (*session)->poll();
        if (sent.calls != 1 || !sent.result || *sent.result ||
            sent.result->error() != transport::Failure{Error::Cancelled, Delivery::NotSent} ||
            (*session)->state() != SessionState::Failed || server.read) {
            return 62;
        }
    }
    // The destructor cancels and drains an accepted pending receive.
    {
        StatusObservation opened{}, sent{};
        Observation received{};
        Fixture server{"", path};
        auto session = WssSession::create(endpoint(server));
        if (!server.good || !session || !(*session)->connect(controls(), opened.callback()) ||
            !pumpSession(server, **session) || !opened.succeeded() ||
            !(*session)->send("request", controls(), sent.callback()) ||
            !pumpSession(server, **session) || !sent.succeeded() ||
            !(*session)->receive(controls(), received.callback())) {
            return 63;
        }
        (*session)->poll();
        session->reset();
        if (!failed(received, Error::Cancelled, Delivery::Unknown)) {
            return 64;
        }
    }
    return 0;
}

int sessionPeerTest(const std::filesystem::path& path)
{
    StatusObservation opened{}, sent{};
    Observation received{};
    Fixture server{"", path, false, false, true};
    auto session = WssSession::create(endpoint(server));
    if (!server.good || !session || !(*session)->connect(controls(), opened.callback()) ||
        !pumpSession(server, **session) || !opened.succeeded() ||
        !(*session)->send("request", controls(), sent.callback()) ||
        !pumpSession(server, **session) || !sent.succeeded() ||
        !(*session)->receive(controls(), received.callback()) || !pumpSession(server, **session) ||
        !failed(received, Error::PeerClosed, Delivery::Unknown) ||
        (*session)->state() != SessionState::Closed) {
        return 70;
    }
    return 0;
}

bool statusFailed(const StatusObservation& observation, Error error, Delivery delivery)
{
    return observation.calls == 1 && observation.result && !*observation.result &&
           observation.result->error() == transport::Failure{error, delivery};
}

int sessionTrustTest(const std::filesystem::path& path)
{
    for (const bool wrongHostname : {false, true}) {
        StatusObservation opened{};
        Fixture server{"reply", path};
        auto route = endpoint(server);
        if (wrongHostname) {
            route.hostname = "wrong.invalid";
        } else {
            route.caFile.clear();
        }
        auto session = WssSession::create(route);
        if (!server.good || !session || !(*session)->connect(controls(), opened.callback()) ||
            !pumpSession(server, **session) ||
            !statusFailed(opened, Error::TlsFailure, Delivery::NotSent) ||
            (*session)->state() != SessionState::Failed || server.read ||
            (*session)->connect(controls(), opened.callback())) {
            return 80;
        }
    }
    auto invalid = WssSession::create({.address = "127.0.0.1", .hostname = "bad\r\n"});
    return !invalid && invalid.error() == transport::WssError::InvalidEndpoint ? 0 : 81;
}

int sessionControlsTest(const std::filesystem::path& path)
{
    // Rejected options do not reserve an operation. Accepted cancellation is terminal.
    {
        StatusObservation opened{};
        Fixture server{"", path};
        auto session = WssSession::create(endpoint(server));
        if (!server.good || !session) {
            return 90;
        }
        const auto expired = (*session)->connect({.deadline = Clock::now()}, opened.callback());
        const auto invalid = (*session)->connect(controls(0), opened.callback());
        std::stop_source stop{};
        auto options = controls();
        options.cancellation = stop.get_token();
        if (expired || expired.error() != Error::DeadlineExceeded || invalid ||
            invalid.error() != Error::InvalidLimit || (*session)->busy() || opened.calls != 0 ||
            !(*session)->connect(options, opened.callback())) {
            return 91;
        }
        // Start TCP/TLS without allowing the fixture to complete the handshake.
        (*session)->poll();
        (*session)->poll();
        stop.request_stop();
        if (!pumpSession(server, **session) ||
            !statusFailed(opened, Error::Cancelled, Delivery::NotSent) ||
            (*session)->state() != SessionState::Failed || server.read) {
            return 92;
        }
    }
    // A stop request after acceptance but before write is NotSent.
    {
        StatusObservation opened{}, sent{};
        Fixture server{"", path};
        auto session = WssSession::create(endpoint(server));
        if (!server.good || !session || !(*session)->connect(controls(), opened.callback()) ||
            !pumpSession(server, **session) || !opened.succeeded()) {
            return 93;
        }
        std::stop_source stop{};
        auto options = controls();
        options.cancellation = stop.get_token();
        if (!(*session)->send("request", options, sent.callback())) {
            return 94;
        }
        stop.request_stop();
        if (!pumpSession(server, **session) ||
            !statusFailed(sent, Error::Cancelled, Delivery::NotSent) ||
            (*session)->state() != SessionState::Failed || server.read) {
            return 95;
        }
    }
    // Pending receive expiration, or cancellation after starting a receive.
    for (const bool cancel : {false, true}) {
        StatusObservation opened{}, sent{};
        Observation received{};
        Fixture server{"", path};
        auto session = WssSession::create(endpoint(server));
        if (!server.good || !session || !(*session)->connect(controls(), opened.callback()) ||
            !pumpSession(server, **session) || !opened.succeeded() ||
            !(*session)->send("request", controls(), sent.callback()) ||
            !pumpSession(server, **session) || !sent.succeeded()) {
            return 96;
        }
        std::stop_source stop{};
        auto options = controls();
        options.cancellation = stop.get_token();
        if (!cancel) {
            options.deadline = Clock::now() + std::chrono::milliseconds{100};
        }
        if (!(*session)->receive(options, received.callback())) {
            return 97;
        }
        (*session)->poll();
        if (cancel) {
            stop.request_stop();
        } else {
            std::this_thread::sleep_until(options.deadline);
        }
        if (!pumpSession(server, **session) ||
            !failed(
                received, cancel ? Error::Cancelled : Error::DeadlineExceeded, Delivery::Unknown) ||
            (*session)->state() != SessionState::Failed) {
            return 98;
        }
        (*session)->poll();
        if (received.calls != 1) {
            return 99;
        }
    }
    // Accepted close that expires before progress cannot claim graceful shutdown.
    {
        StatusObservation opened{}, closed{};
        Fixture server{"", path};
        auto session = WssSession::create(endpoint(server));
        if (!server.good || !session || !(*session)->connect(controls(), opened.callback()) ||
            !pumpSession(server, **session) || !opened.succeeded()) {
            return 100;
        }
        auto options = controls();
        options.deadline = Clock::now() + std::chrono::milliseconds{100};
        if (!(*session)->close(options, closed.callback())) {
            return 101;
        }
        std::this_thread::sleep_until(options.deadline);
        if (!pumpSession(server, **session) ||
            !statusFailed(closed, Error::DeadlineExceeded, Delivery::Unknown) ||
            (*session)->state() != SessionState::Failed) {
            return 102;
        }
    }
    return 0;
}

int sessionFramesTest(const std::filesystem::path& path)
{
    StatusObservation opened{}, sent{}, closed{};
    Observation first{}, empty{};
    Fixture server{"", path, false, true, false, {{"fragmented text", ""}}};
    server.fragmentFirst = true;
    auto session = WssSession::create(endpoint(server));
    if (!server.good || !session || !(*session)->connect(controls(), opened.callback()) ||
        !pumpSession(server, **session) || !opened.succeeded()) {
        return 110;
    }
    bool chained{};
    if (!(*session)->send(
            "request",
            controls(),
            [&](transport::SessionStatus result) noexcept {
                ++sent.calls;
                sent.result.emplace(std::move(result));
                if (*sent.result) {
                    try {
                        chained = (*session)->receive(controls(15), first.callback()).has_value();
                    } catch (...) {
                        chained = false;
                    }
                }
            }) ||
        !pumpSession(server, **session) || !sent.succeeded() || !chained || first.calls != 1 ||
        !first.result || !*first.result || **first.result != "fragmented text" ||
        (*session)->state() != SessionState::Open) {
        return 111;
    }
    if (!(*session)->receive(controls(1), empty.callback()) || !pumpSession(server, **session) ||
        empty.calls != 1 || !empty.result || !*empty.result || !(**empty.result).empty() ||
        (*session)->state() != SessionState::Open) {
        return 112;
    }
    if (!(*session)->close(controls(), closed.callback()) || !pumpSession(server, **session) ||
        !closed.succeeded() || !server.pongReceived ||
        (*session)->state() != SessionState::Closed) {
        return 113;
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
    if (test == "session") {
        return sessionTest(path);
    }
    if (test == "session-failure") {
        return sessionFailureTest(path);
    }
    if (test == "session-peer") {
        return sessionPeerTest(path);
    }
    if (test == "session-trust") {
        return sessionTrustTest(path);
    }
    if (test == "session-controls") {
        return sessionControlsTest(path);
    }
    if (test == "session-frames") {
        return sessionFramesTest(path);
    }
    return 1;
}
