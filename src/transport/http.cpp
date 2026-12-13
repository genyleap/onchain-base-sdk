module;

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <stop_token>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

module onchain.transport.http;

import onchain.transport;

namespace onchain::transport::http {

namespace {

auto checkControls(const Options& options, Clock::time_point now) noexcept
    -> std::expected<void, Error>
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
    return {};
}

constexpr char lowerAscii(char c) noexcept
{
    return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c;
}

bool sameName(std::string_view a, std::string_view b) noexcept
{
    return std::ranges::equal(a, b, [](char left, char right) {
        return lowerAscii(left) == lowerAscii(right);
    });
}

constexpr bool alnum(char c) noexcept
{
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9');
}

constexpr bool hexDigit(char c) noexcept
{
    return (c >= '0' && c <= '9') || (lowerAscii(c) >= 'a' && lowerAscii(c) <= 'f');
}

bool validTarget(std::string_view target) noexcept
{
    if (target.empty() || target.size() > maximumTargetSize ||
        target.front() != '/' || target.starts_with("//")) {
        return false;
    }
    constexpr std::string_view punctuation{"-._~!$&'()*+,;=:@/?"};
    for (std::size_t i{}; i < target.size(); ++i) {
        const char c = target[i];
        if (c == '%') {
            if (target.size() - i < 3 || !hexDigit(target[i + 1]) || !hexDigit(target[i + 2])) {
                return false;
            }
            i += 2;
        } else if (!alnum(c) && punctuation.find(c) == std::string_view::npos) {
            return false;
        }
    }
    return true;
}

bool validName(std::string_view name) noexcept
{
    constexpr std::string_view punctuation{"!#$%&'*+-.^_`|~"};
    return !name.empty() && std::ranges::all_of(name, [punctuation](char c) {
        return alnum(c) || punctuation.find(c) != std::string_view::npos;
    });
}

bool validValue(std::string_view value) noexcept
{
    return std::ranges::all_of(value, [](char c) {
        return c == '\t' || (c >= 0x20 && c <= 0x7e);
    });
}

bool reserved(std::string_view name) noexcept
{
    constexpr std::array<std::string_view, 12> names{
        "host", "content-length", "transfer-encoding", "connection", "upgrade",
        "trailer", "te", "expect", "proxy-authorization", "proxy-connection",
        "keep-alive", "accept-encoding"};
    return std::ranges::any_of(names, [name](auto item) { return sameName(name, item); });
}

auto validateFields(std::span<const FieldView> fields, bool request)
    -> std::expected<void, Error>
{
    if (fields.size() > maximumHeaderCount) {
        return std::unexpected{Error::SizeLimit};
    }
    const auto invalid = request ? Error::InvalidPayload : Error::InvalidReply;
    std::size_t remaining{maximumHeaderBytes};
    for (std::size_t i{}; i < fields.size(); ++i) {
        const auto& field = fields[i];
        if (field.name.size() > remaining) {
            return std::unexpected{Error::SizeLimit};
        }
        remaining -= field.name.size();
        if (field.value.size() > remaining) {
            return std::unexpected{Error::SizeLimit};
        }
        remaining -= field.value.size();
        if (!validName(field.name) || !validValue(field.value)) {
            return std::unexpected{invalid};
        }
        if (request && (reserved(field.name) ||
            std::ranges::any_of(fields.first(i), [&field](const FieldView& prior) {
                return sameName(prior.name, field.name);
            }))) {
            return std::unexpected{invalid};
        }
    }
    return {};
}

auto copyFields(std::span<const FieldView> fields) -> std::vector<Field>
{
    std::vector<Field> result;
    result.reserve(fields.size());
    for (const auto& field : fields) {
        result.push_back({std::string{field.name}, std::string{field.value}});
    }
    return result;
}

}

Request::Request(Method method, std::string target, std::vector<Field> fields,
                 std::string body, Options options) noexcept
    : m_method(method), m_target(std::move(target)), m_fields(std::move(fields)),
      m_body(std::move(body)), m_options(std::move(options))
{
}

auto Request::create(Method method, std::string_view target, std::span<const FieldView> fields,
                     std::string_view body, Options options, Clock::time_point now)
    -> std::expected<Request, Error>
{
    if (const auto valid = checkControls(options, now); !valid) {
        return std::unexpected{valid.error()};
    }
    if (body.size() > maximumPayloadSize || target.size() > maximumTargetSize) {
        return std::unexpected{Error::SizeLimit};
    }
    if ((method != Method::Get && method != Method::Post) ||
        !validTarget(target) || (method == Method::Get && !body.empty())) {
        return std::unexpected{Error::InvalidPayload};
    }
    if (const auto valid = validateFields(fields, true); !valid) {
        return std::unexpected{valid.error()};
    }
    return Request{method, std::string{target}, copyFields(fields), std::string{body},
                   std::move(options)};
}

auto Request::check(Clock::time_point now) const noexcept -> std::expected<void, Error>
{
    return checkControls(m_options, now);
}

Method Request::method() const noexcept { return m_method; }
Options Request::options() const noexcept { return m_options; }
std::string_view Request::target() const& noexcept { return m_target; }
std::span<const Field> Request::fields() const& noexcept { return m_fields; }
std::string_view Request::body() const& noexcept { return m_body; }

Response::Response(std::uint16_t status, std::vector<Field> fields, std::string body) noexcept
    : m_status(status), m_fields(std::move(fields)), m_body(std::move(body))
{
}

std::uint16_t Response::status() const noexcept { return m_status; }
std::span<const Field> Response::fields() const& noexcept { return m_fields; }
std::string_view Response::body() const& noexcept { return m_body; }

auto acceptReply(const Request& request, std::uint16_t status, std::span<const FieldView> fields,
                 std::string_view body, Clock::time_point now) -> Result
{
    const auto failure = [](Error error) { return std::unexpected{Failure{error, Delivery::ReplyReceived}}; };
    if (const auto valid = request.check(now); !valid) {
        return failure(valid.error());
    }
    if (body.size() > request.options().replyLimit) {
        return failure(Error::SizeLimit);
    }
    if (status < 200 || status > 599 ||
        ((status == 204 || status == 205 || status == 304) && !body.empty())) {
        return failure(Error::InvalidReply);
    }
    if (const auto valid = validateFields(fields, false); !valid) {
        return failure(valid.error());
    }
    return Response{status, copyFields(fields), std::string{body}};
}

}
