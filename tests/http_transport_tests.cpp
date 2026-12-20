#include <array>
#include <chrono>
#include <cstdint>
#include <expected>
#include <span>
#include <stop_token>
#include <string>
#include <string_view>
#include <utility>

import onchain.transport;
import onchain.transport.http;

namespace {

namespace transport = onchain::transport;
namespace http = transport::http;

constexpr transport::Clock::time_point now{};

auto options() -> transport::Options
{
    return {.deadline = now + std::chrono::seconds{1}};
}

auto request() -> std::expected<http::Request, transport::Error>
{
    return http::Request::create(http::Method::Get, "/data", {}, "", options(), now);
}

int ownership()
{
    std::string target{"/data?a=%20"};
    std::string field{"X-Test"};
    std::string value{"value"};
    std::string body{"a\0b", 3};
    const std::array fields{http::FieldView{field, value}};
    const auto req = http::Request::create(http::Method::Post, target, fields, body, options(), now);
    target.clear();
    field.clear();
    value.clear();
    body.clear();
    if (!req || req->target() != "/data?a=%20" || req->fields().size() != 1 ||
        req->fields()[0].name != "X-Test" || req->fields()[0].value != "value" ||
        req->body() != std::string_view{"a\0b", 3} || req->method() != http::Method::Post) {
        return 1;
    }
    std::string challenge{"fixture"};
    const std::array responseFields{
        http::FieldView{"PAYMENT-REQUIRED", challenge}, http::FieldView{"payment-required", "second"}};
    const auto response = http::acceptReply(*req, 402, responseFields, "", now);
    challenge.clear();
    return response && response->status() == 402 && response->body().empty() &&
                   response->fields().size() == 2 && response->fields()[0].value == "fixture" &&
                   response->fields()[1].name == "payment-required" && response->fields()[1].value == "second"
               ? 0
               : 1;
}

int invalid()
{
    using transport::Error;
    const auto make = [](std::string_view path, std::span<const http::FieldView> fields = {},
                          http::Method method = http::Method::Get, std::string_view body = "") {
        return http::Request::create(method, path, fields, body, options(), now);
    };
    const std::array invalidName{http::FieldView{"Bad Name", "a"}};
    const std::array invalidValue{http::FieldView{"X-Test", "bad\nvalue"}};
    const std::array reserved{http::FieldView{"HoSt", "example.com"}};
    const std::array duplicate{http::FieldView{"X-Test", "a"}, http::FieldView{"x-test", "b"}};
    for (const auto path : {"", "https://example.com/data", "//example.com", "/a#b", "/a b", "/%Q0", "/%"}) {
        const auto result = make(path);
        if (result || result.error() != Error::InvalidPayload) {
            return 1;
        }
    }
    if (make("/", invalidName) || make("/", invalidValue) || make("/", reserved) || make("/", duplicate) ||
        make("/", {}, http::Method::Get, "body") || make("/", {}, static_cast<http::Method>(99))) {
        return 1;
    }
    const auto req = request();
    if (!req) {
        return 1;
    }
    for (const auto status : {101, 199, 600}) {
        const auto reply = http::acceptReply(*req, static_cast<std::uint16_t>(status), {}, "", now);
        if (reply ||
            reply.error() != transport::Failure{Error::InvalidReply, transport::Delivery::ReplyReceived}) {
            return 1;
        }
    }
    return !http::acceptReply(*req, 204, {}, "body", now) && !http::acceptReply(*req, 304, {}, "body", now) &&
                   !http::acceptReply(*req, 200, invalidValue, "", now) &&
                   http::acceptReply(*req, 204, {}, "", now) && http::acceptReply(*req, 429, {}, "", now)
               ? 0
               : 1;
}

int limits()
{
    using transport::Error;
    const std::string large(http::maximumHeaderBytes, 'x');
    const std::array fields{http::FieldView{"X-Test", large}};
    std::array<http::FieldView, http::maximumHeaderCount + 1> tooMany{};
    const std::string target(http::maximumTargetSize + 1, '/');
    auto controls = options();
    controls.replyLimit = 2;
    const auto req = http::Request::create(http::Method::Get, "/", {}, "", controls, now);
    if (!req) {
        return 1;
    }
    const auto oversized = http::acceptReply(*req, 402, {}, "abc", now);
    const auto late = http::acceptReply(*req, 402, {}, "", controls.deadline);
    const auto bigHeaders = http::acceptReply(*req, 402, fields, "", now);
    const auto manyHeaders = http::acceptReply(*req, 402, tooMany, "", now);
    const auto badTarget = http::Request::create(http::Method::Get, target, {}, "", controls, now);
    controls.replyLimit = 0;
    const auto badLimit = http::Request::create(http::Method::Get, "/", {}, "", controls, now);
    return !oversized && oversized.error().code == Error::SizeLimit && !late &&
                   late.error() ==
                       transport::Failure{Error::DeadlineExceeded, transport::Delivery::ReplyReceived} &&
                   !bigHeaders && bigHeaders.error().code == Error::SizeLimit && !manyHeaders &&
                   manyHeaders.error().code == Error::SizeLimit && !badTarget &&
                   badTarget.error() == Error::SizeLimit && !badLimit &&
                   badLimit.error() == Error::InvalidLimit && http::acceptReply(*req, 402, {}, "ab", now)
               ? 0
               : 1;
}

class FixtureTransport final : public http::Transport {
public:
    auto submit(
        http::Request request, http::Completion completion) -> std::expected<void, transport::Error> override
    {
        if (!completion) {
            return std::unexpected{transport::Error::InvalidCompletion};
        }
        if (const auto checked = request.check(now); !checked) {
            return std::unexpected{checked.error()};
        }
        http::Result result = std::unexpected{transport::Failure{transport::Error::IoFailure}};
        try {
            const std::array fields{http::FieldView{"Payment-Required", "fixture"}};
            result = http::acceptReply(request, 402, fields, "", now);
        } catch (...) {
            // The fixture never performs I/O.
        }
        completion(std::move(result));
        return {};
    }
};

int lifecycle()
{
    FixtureTransport adapter;
    std::stop_source stop;
    auto controls = options();
    controls.cancellation = stop.get_token();
    const auto req = http::Request::create(http::Method::Get, "/", {}, "", controls, now);
    if (!req) {
        return 1;
    }
    int calls{};
    bool received{};
    const auto accepted = adapter.submit(*req, [&](http::Result result) noexcept {
        ++calls;
        received = result && result->status() == 402;
    });
    const auto missing = adapter.submit(*req, {});
    stop.request_stop();
    const auto cancelled = adapter.submit(*req, [&](http::Result) noexcept {
        ++calls;
    });
    const auto late = http::acceptReply(*req, 402, {}, "", controls.deadline);
    return accepted && received && calls == 1 && !missing &&
                   missing.error() == transport::Error::InvalidCompletion && !cancelled &&
                   cancelled.error() == transport::Error::Cancelled && !late &&
                   late.error() ==
                       transport::Failure{transport::Error::Cancelled, transport::Delivery::ReplyReceived}
               ? 0
               : 1;
}

}

int main(int argc, char** argv)
{
    if (argc != 2) {
        return 2;
    }
    const std::string_view test{argv[1]};
    if (test == "ownership") {
        return ownership();
    }
    if (test == "invalid") {
        return invalid();
    }
    if (test == "limits") {
        return limits();
    }
    if (test == "lifecycle") {
        return lifecycle();
    }
    return 2;
}
