module;

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <variant>

module onchain.payment.x402.http;

import onchain.encoding.base64;
import onchain.payment.x402;
import onchain.payment.x402.json;
import onchain.transport.http;

namespace onchain::payment::x402::http {

namespace {

constexpr std::string_view requiredName{"payment-required"};

constexpr char lowerAscii(char value) noexcept
{
    return value >= 'A' && value <= 'Z' ? static_cast<char>(value - 'A' + 'a') : value;
}

bool isRequired(std::string_view name) noexcept
{
    if (name.size() != requiredName.size()) {
        return false;
    }
    for (std::size_t index{}; index < name.size(); ++index) {
        if (lowerAscii(name[index]) != requiredName[index]) {
            return false;
        }
    }
    return true;
}

std::string_view trimOws(std::string_view value) noexcept
{
    while (!value.empty() && (value.front() == ' ' || value.front() == '\t')) {
        value.remove_prefix(1);
    }
    while (!value.empty() && (value.back() == ' ' || value.back() == '\t')) {
        value.remove_suffix(1);
    }
    return value;
}

}

auto decodeRequired(std::uint16_t status, std::span<const Header> headers,
                    const Policy& policy) -> std::expected<Requirement, Failure>
{
    if (status != 402) {
        return std::unexpected{Failure{Error::UnexpectedStatus}};
    }
    if (headers.size() > maximumHeaderCount) {
        return std::unexpected{Failure{Error::HeaderLimit}};
    }
    std::size_t remaining{maximumHeaderBytes};
    std::optional<std::string_view> required;
    for (const auto& header : headers) {
        if (header.name.size() > remaining) {
            return std::unexpected{Failure{Error::HeaderLimit}};
        }
        remaining -= header.name.size();
        if (header.value.size() > remaining) {
            return std::unexpected{Failure{Error::HeaderLimit}};
        }
        remaining -= header.value.size();
        if (isRequired(header.name)) {
            if (required) {
                return std::unexpected{Failure{Error::DuplicatePaymentRequired}};
            }
            required = trimOws(header.value);
        }
    }
    if (!required) {
        return std::unexpected{Failure{Error::MissingPaymentRequired}};
    }
    const auto decoded = encoding::base64::decode(*required, json::maximumMessageSize);
    if (!decoded) {
        return std::unexpected{Failure{decoded.error()}};
    }
    auto result = json::decode(*decoded, policy);
    if (!result) {
        return std::unexpected{Failure{result.error()}};
    }
    return std::move(*result);
}

auto decodeRequired(const transport::http::Response& response, const Policy& policy)
    -> std::expected<Requirement, Failure>
{
    if (response.status() != 402) {
        return std::unexpected{Failure{Error::UnexpectedStatus}};
    }
    const auto fields = response.fields();
    if (fields.size() > maximumHeaderCount) {
        return std::unexpected{Failure{Error::HeaderLimit}};
    }
    std::array<Header, maximumHeaderCount> headers{};
    for (std::size_t index{}; index < fields.size(); ++index) {
        headers[index] = {.name = fields[index].name, .value = fields[index].value};
    }
    return decodeRequired(response.status(), std::span<const Header>{headers}.first(fields.size()),
                          policy);
}

}
