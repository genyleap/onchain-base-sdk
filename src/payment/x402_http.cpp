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
constexpr std::string_view responseName{"payment-response"};

constexpr char lowerAscii(char value) noexcept
{
    return value >= 'A' && value <= 'Z' ? static_cast<char>(value - 'A' + 'a') : value;
}

bool matchesName(std::string_view name, std::string_view expected) noexcept
{
    if (name.size() != expected.size()) {
        return false;
    }
    for (std::size_t index{}; index < name.size(); ++index) {
        if (lowerAscii(name[index]) != expected[index]) {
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

auto selectHeader(std::span<const Header> headers, std::string_view name,
                  Error missing, Error duplicate) -> std::expected<std::string_view, Error>
{
    if (headers.size() > maximumHeaderCount) {
        return std::unexpected{Error::HeaderLimit};
    }
    std::size_t remaining{maximumHeaderBytes};
    std::optional<std::string_view> selected;
    for (const auto& header : headers) {
        if (header.name.size() > remaining) {
            return std::unexpected{Error::HeaderLimit};
        }
        remaining -= header.name.size();
        if (header.value.size() > remaining) {
            return std::unexpected{Error::HeaderLimit};
        }
        remaining -= header.value.size();
        if (matchesName(header.name, name)) {
            if (selected) {
                return std::unexpected{duplicate};
            }
            selected = trimOws(header.value);
        }
    }
    if (!selected) {
        return std::unexpected{missing};
    }
    return *selected;
}

auto projectHeaders(const transport::http::Response& response,
                    std::array<Header, maximumHeaderCount>& storage)
    -> std::expected<std::span<const Header>, Error>
{
    const auto fields = response.fields();
    if (fields.size() > storage.size()) {
        return std::unexpected{Error::HeaderLimit};
    }
    for (std::size_t index{}; index < fields.size(); ++index) {
        storage[index] = {.name = fields[index].name, .value = fields[index].value};
    }
    return std::span<const Header>{storage}.first(fields.size());
}

}

auto decodeRequired(std::uint16_t status, std::span<const Header> headers,
                    const Policy& policy) -> std::expected<Requirement, Failure>
{
    if (status != 402) {
        return std::unexpected{Failure{Error::UnexpectedStatus}};
    }
    const auto required = selectHeader(headers, requiredName, Error::MissingPaymentRequired,
                                       Error::DuplicatePaymentRequired);
    if (!required) {
        return std::unexpected{Failure{required.error()}};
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
    std::array<Header, maximumHeaderCount> storage{};
    const auto headers = projectHeaders(response, storage);
    if (!headers) {
        return std::unexpected{Failure{headers.error()}};
    }
    return decodeRequired(response.status(), *headers, policy);
}

auto decodeResponse(std::uint16_t status, std::span<const Header> headers,
                    const json::SettlementPolicy& policy)
    -> std::expected<SettlementResponse, SettlementFailure>
{
    if (status < 200 || status > 599) {
        return std::unexpected{SettlementFailure{Error::UnexpectedStatus}};
    }
    const auto selected = selectHeader(headers, responseName, Error::MissingPaymentResponse,
                                       Error::DuplicatePaymentResponse);
    if (!selected) {
        return std::unexpected{SettlementFailure{selected.error()}};
    }
    const auto decoded = encoding::base64::decode(*selected, json::maximumMessageSize);
    if (!decoded) {
        return std::unexpected{SettlementFailure{decoded.error()}};
    }
    auto report = json::decodeSettlement(*decoded, policy);
    if (!report) {
        return std::unexpected{SettlementFailure{report.error()}};
    }
    return SettlementResponse{.httpStatus = status, .report = std::move(*report)};
}

auto decodeResponse(const transport::http::Response& response,
                    const json::SettlementPolicy& policy)
    -> std::expected<SettlementResponse, SettlementFailure>
{
    std::array<Header, maximumHeaderCount> storage{};
    const auto headers = projectHeaders(response, storage);
    if (!headers) {
        return std::unexpected{SettlementFailure{headers.error()}};
    }
    return decodeResponse(response.status(), *headers, policy);
}

}
