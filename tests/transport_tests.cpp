#include <chrono>
#include <cstddef>
#include <expected>
#include <functional>
#include <memory>
#include <optional>
#include <stop_token>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

import onchain.transport;

namespace {

namespace transport = onchain::transport;

using transport::Clock;

using transport::Error;

using transport::Delivery;

constexpr Clock::time_point now{};

constexpr auto deadline = now + std::chrono::seconds{10};

template <typename T>
concept RvaluePayload = requires(T&& value) { std::move(value).payload(); };

static_assert(!RvaluePayload<transport::Request>);
static_assert(!std::is_copy_constructible_v<transport::Completion>);

template <typename T>
bool hasError(const std::expected<T, Error>& result, Error code)
{
    return !result && result.error() == code;
}

bool hasFailure(const transport::Result& result, Error code, Delivery delivery)
{
    return !result && result.error() == transport::Failure{code, delivery};
}

int testRequest()
{
    std::string source{"request"};
    auto request = transport::Request::create(source, {.deadline = deadline}, now);
    if (!request) {
        return 1;
    }
    source.assign("changed");
    if (request->payload() != "request" || !request->check(now) ||
        request->options().replyLimit != transport::defaultReplyLimit) {
        return 2;
    }
    if (!hasError(request->check(deadline), Error::DeadlineExceeded) ||
        !hasError(
            transport::Request::create("", {.deadline = deadline}, now), Error::EmptyPayload) ||
        !hasError(
            transport::Request::create("request", {.deadline = now}, now),
            Error::DeadlineExceeded)) {
        return 3;
    }
    if (!hasError(
            transport::Request::create("x", {.deadline = deadline, .replyLimit = 0}, now),
            Error::InvalidLimit) ||
        !hasError(
            transport::Request::create(
                "x", {.deadline = deadline, .replyLimit = transport::maximumPayloadSize + 1}, now),
            Error::InvalidLimit)) {
        return 4;
    }
    std::stop_source stop{};
    const auto cancellable = transport::Request::create(
        "x", {.deadline = deadline, .cancellation = stop.get_token()}, now);
    if (!cancellable || !stop.request_stop() ||
        !hasError(cancellable->check(deadline), Error::Cancelled) ||
        !hasError(
            transport::Request::create(
                "x", {.deadline = deadline, .cancellation = stop.get_token()}, now),
            Error::Cancelled)) {
        return 5;
    }
    std::string largest(transport::maximumPayloadSize, 'x');
    if (!transport::Request::create(largest, {.deadline = deadline}, now)) {
        return 6;
    }
    largest.push_back('x');
    return hasError(
               transport::Request::create(largest, {.deadline = deadline}, now), Error::SizeLimit)
               ? 0
               : 7;
}

int testReply()
{
    std::stop_source stop{};
    const auto request = transport::Request::create(
        "request", {.deadline = deadline, .cancellation = stop.get_token(), .replyLimit = 3}, now);
    if (!request) {
        return 10;
    }
    std::string input{"a\0b", 3};
    const auto reply = transport::acceptReply(*request, input, now);
    input.clear();
    if (!reply || *reply != std::string("a\0b", 3) ||
        !hasFailure(
            transport::acceptReply(*request, "", now),
            Error::InvalidReply,
            Delivery::ReplyReceived) ||
        !hasFailure(
            transport::acceptReply(*request, "abcd", now),
            Error::SizeLimit,
            Delivery::ReplyReceived) ||
        !hasFailure(
            transport::acceptReply(*request, "abc", deadline),
            Error::DeadlineExceeded,
            Delivery::ReplyReceived)) {
        return 11;
    }
    if (!stop.request_stop() || !hasFailure(
                                    transport::acceptReply(*request, "abc", deadline),
                                    Error::Cancelled,
                                    Delivery::ReplyReceived)) {
        return 12;
    }
    return transport::Failure{}.delivery == Delivery::Unknown ? 0 : 13;
}

/** @brief Deterministic deferred fixture, not a network adapter. */
class Deferred final : public transport::Transport {
public:
    [[nodiscard]] auto submit(transport::Request request, transport::Completion completion)
        -> std::expected<void, Error> override
    {
        if (!completion) {
            return std::unexpected{Error::InvalidCompletion};
        }
        if (const auto valid = request.check(now); !valid) {
            return std::unexpected{valid.error()};
        }
        if (m_request) {
            return std::unexpected{Error::Unavailable};
        }
        m_request.emplace(std::move(request));
        m_completion = std::move(completion);
        return {};
    }

    [[nodiscard]] bool finish(std::string_view reply, Clock::time_point time)
    {
        if (!m_request) {
            return false;
        }
        auto result = transport::acceptReply(*m_request, reply, time);
        m_request.reset();
        auto completion = std::move(m_completion);
        completion(std::move(result));
        return true;
    }

private:
    std::optional<transport::Request> m_request{};
    transport::Completion m_completion{};
};

int testCompletion()
{
    Deferred deferred{};
    std::size_t calls{};
    std::optional<transport::Result> result{};
    auto request = transport::Request::create("request", {.deadline = deadline}, now);
    if (!request ||
        !deferred.submit(
            std::move(*request),
            [owner = std::make_unique<int>(42), &calls, &result](transport::Result reply) noexcept {
                if (*owner == 42) {
                    ++calls;
                    result.emplace(std::move(reply));
                }
            }) ||
        calls != 0) {
        return 20;
    }
    auto second = transport::Request::create("second", {.deadline = deadline}, now);
    if (!second || !hasError(deferred.submit(*second, {}), Error::InvalidCompletion) ||
        !hasError(
            deferred.submit(
                *second,
                [&calls](transport::Result) noexcept {
                    ++calls;
                }),
            Error::Unavailable) ||
        calls != 0) {
        return 21;
    }
    if (!deferred.finish("response", now) || deferred.finish("again", now) || calls != 1 ||
        !result || !*result || **result != "response") {
        return 22;
    }

    std::stop_source stop{};
    auto cancelled = transport::Request::create(
        "request", {.deadline = deadline, .cancellation = stop.get_token()}, now);
    if (!cancelled || !stop.request_stop() ||
        !hasError(
            deferred.submit(
                *cancelled,
                [&calls](transport::Result) noexcept {
                    ++calls;
                }),
            Error::Cancelled) ||
        calls != 1) {
        return 23;
    }
    return deferred.submit(
               std::move(*second),
               [&calls, &result](transport::Result reply) noexcept {
                   ++calls;
                   result.emplace(std::move(reply));
               }) &&
                   deferred.finish("late", deadline) && calls == 2 && result &&
                   hasFailure(*result, Error::DeadlineExceeded, Delivery::ReplyReceived)
               ? 0
               : 24;
}

}

int main(int argc, char** argv)
{
    if (argc != 2) {
        return 1;
    }
    const std::string_view test{argv[1]};
    if (test == "request") {
        return testRequest();
    }
    if (test == "reply") {
        return testReply();
    }
    if (test == "completion") {
        return testCompletion();
    }
    return 1;
}
