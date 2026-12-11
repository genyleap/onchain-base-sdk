module;

#include <chrono>
#include <expected>
#include <string>
#include <string_view>
#include <utility>

module onchain.transport;

namespace onchain::transport {

namespace {

[[nodiscard]] auto validate(
    std::string_view payload,
    const Options& options,
    Clock::time_point now) noexcept -> std::expected<void, Error>
{
    if (options.cancellation.stop_requested()) {
        return std::unexpected{Error::Cancelled};
    }
    if (now >= options.deadline) {
        return std::unexpected{Error::DeadlineExceeded};
    }
    if (options.replyLimit == 0 || options.replyLimit > maximumPayloadSize) {
        return std::unexpected{Error::InvalidLimit};
    }
    if (payload.empty()) {
        return std::unexpected{Error::EmptyPayload};
    }
    if (payload.size() > maximumPayloadSize) {
        return std::unexpected{Error::SizeLimit};
    }
    return {};
}

}

Request::Request(std::string payload, Options options) noexcept
    : m_payload(std::move(payload)), m_options(std::move(options))
{
}

auto Request::create(std::string_view payload, Options options, Clock::time_point now)
    -> std::expected<Request, Error>
{
    if (const auto valid = validate(payload, options, now); !valid) {
        return std::unexpected{valid.error()};
    }
    return Request{std::string{payload}, std::move(options)};
}

auto Request::check(Clock::time_point now) const noexcept -> std::expected<void, Error>
{
    return validate(m_payload, m_options, now);
}

std::string_view Request::payload() const& noexcept
{
    return m_payload;
}

Options Request::options() const noexcept
{
    return m_options;
}

auto acceptReply(const Request& request, std::string_view payload, Clock::time_point now) -> Result
{
    if (const auto valid = request.check(now); !valid) {
        return std::unexpected{Failure{.code = valid.error(), .delivery = Delivery::ReplyReceived}};
    }
    if (payload.empty()) {
        return std::unexpected{
            Failure{.code = Error::InvalidReply, .delivery = Delivery::ReplyReceived}};
    }
    if (payload.size() > request.options().replyLimit) {
        return std::unexpected{
            Failure{.code = Error::SizeLimit, .delivery = Delivery::ReplyReceived}};
    }
    return std::string{payload};
}

}
