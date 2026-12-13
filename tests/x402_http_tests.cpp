#include <array>
#include <chrono>
#include <cstdint>
#include <expected>
#include <span>
#include <string>
#include <string_view>
#include <variant>
#include <utility>

import onchain.core;
import onchain.encoding.base64;
import onchain.payment.x402;
import onchain.payment.x402.json;
import onchain.payment.x402.http;
import onchain.transport;
import onchain.transport.http;

namespace {

namespace core = onchain::core;
namespace base64 = onchain::encoding::base64;
namespace x402 = onchain::payment::x402;
namespace wire = x402::http;
namespace transport = onchain::transport;
namespace http = transport::http;

// Pinned x402 V2 HTTP specification PaymentRequired example.
constexpr std::string_view fixture{
    "eyJ4NDAyVmVyc2lvbiI6MiwiZXJyb3IiOiJQQVlNRU5ULVNJR05BVFVSRSBoZWFkZXIgaXMgcmVxdWlyZWQiLCJyZXNvdXJjZSI6eyJ1cmwiOiJodHRwczovL2FwaS5leGFtcGxlLmNvbS9wcmVtaXVtLWRhdGEiLCJkZXNjcmlwdGlvbiI6IkFjY2VzcyB0byBwcmVtaXVtIG1hcmtldCBkYXRhIiwibWltZVR5cGUiOiJhcHBsaWNhdGlvbi9qc29uIn0sImFjY2VwdHMiOlt7InNjaGVtZSI6ImV4YWN0IiwibmV0d29yayI6ImVpcDE1NTo4NDUzMiIsImFtb3VudCI6IjEwMDAwIiwiYXNzZXQiOiIweDAzNkNiRDUzODQyYzU0MjY2MzRlNzkyOTU0MWVDMjMxOGYzZENGN2UiLCJwYXlUbyI6IjB4MjA5NjkzQmM2YWZjMEM1MzI4YkEzNkZhRjAzQzUxNEVGMzEyMjg3QyIsIm1heFRpbWVvdXRTZWNvbmRzIjo2MCwiZXh0cmEiOnsibmFtZSI6IlVTREMiLCJ2ZXJzaW9uIjoiMiJ9fV19"};

auto policy() -> x402::Policy
{
    return {
        .chainId = *core::UInt256::fromDecimal("84532"),
        .asset = *core::Address::fromHex("0x036CbD53842c5426634e7929541eC2318f3dCF7e"),
        .recipient = *core::Address::fromHex("0x209693Bc6afc0C5328bA36FaF03C514EF312287C"),
        .maximumAmount = *core::UInt256::fromDecimal("10000"),
        .maximumTimeoutSeconds = 60,
        .resource = "https://api.example.com/premium-data",
        .domainName = "USDC",
        .domainVersion = "2"};
}

template <typename E>
bool rejects(std::uint16_t status, std::span<const wire::Header> fields, E error)
{
    const auto result = wire::decodeRequired(status, fields, policy());
    return !result && result.error() == wire::Failure{error};
}

int profile()
{
    const std::string value = " \t" + std::string{fixture} + "\t ";
    const std::array fields{wire::Header{"Content-Type", "application/json"},
                            wire::Header{"PaYmEnT-ReQuIrEd", value}};
    const auto result = wire::decodeRequired(402, fields, policy());
    return result && result->amount.toDecimal() == "10000" &&
                   result->chainId == policy().chainId && result->asset == policy().asset &&
                   result->recipient == policy().recipient &&
                   result->resource == policy().resource && result->maxTimeoutSeconds == 60
               ? 0
               : 1;
}

int invalid()
{
    using wire::Error;

    const std::array valid{wire::Header{"PAYMENT-REQUIRED", fixture}};
    const std::array duplicate{valid.front(), wire::Header{"payment-required", fixture}};
    const std::array missing{wire::Header{"payment-response", fixture}};
    const std::array malformed{wire::Header{"payment-required", "Zh=="}};
    const std::array combined{wire::Header{"payment-required", "Zg==,Zg=="}};
    const auto nonJson = base64::encode("not json");
    if (!nonJson) {
        return 1;
    }
    const std::array invalidJson{wire::Header{"payment-required", *nonJson}};
    const auto result = wire::decodeRequired(402, invalidJson, policy());
    auto constraints = policy();
    constraints.maximumAmount = *core::UInt256::fromDecimal("9999");
    const auto exceeded = wire::decodeRequired(402, valid, constraints);
    return rejects(200, valid, Error::UnexpectedStatus) &&
                   rejects(402, duplicate, Error::DuplicatePaymentRequired) &&
                   rejects(402, missing, Error::MissingPaymentRequired) &&
                   rejects(402, malformed, base64::Error::NonCanonical) &&
                   !wire::decodeRequired(402, combined, policy()) &&
                   !result && std::holds_alternative<x402::json::Failure>(result.error()) &&
                   !exceeded && exceeded.error() == wire::Failure{
                       x402::json::Failure{x402::Error::AmountExceedsLimit}}
               ? 0
               : 1;
}

int limits()
{
    std::array<wire::Header, wire::maximumHeaderCount + 1> fields{};
    const std::string large(wire::maximumHeaderBytes + 1, 'A');
    const std::array largeField{wire::Header{"Other", large}};
    const std::string tooMuch(x402::json::maximumMessageSize + 1, 'x');
    const auto encoded = base64::encode(tooMuch);
    if (!encoded) {
        return 1;
    }
    const std::array largePayload{wire::Header{"PAYMENT-REQUIRED", *encoded}};
    return rejects(402, fields, wire::Error::HeaderLimit) &&
                   rejects(402, largeField, wire::Error::HeaderLimit) &&
                   rejects(402, largePayload, base64::Error::SizeLimit)
               ? 0
               : 1;
}

int bridge()
{
    constexpr transport::Clock::time_point now{};
    const auto req = http::Request::create(http::Method::Get, "/premium-data", {}, "",
                                           {.deadline = now + std::chrono::seconds{1}}, now);
    if (!req) {
        return 1;
    }
    // Independently parsed response fixture; body is not a payment challenge.
    const auto makeResponse = [&req](std::uint16_t status, std::span<const http::FieldView> fields,
                                     std::string_view body) {
        return http::acceptReply(*req, status, fields, body, transport::Clock::time_point{});
    };
    auto result = [&]() -> std::expected<x402::Requirement, wire::Failure> {
        std::string header{fixture};
        const std::array fields{http::FieldView{"Content-Type", "application/json"},
                                http::FieldView{"PaYmEnT-ReQuIrEd", header}};
        const auto response = makeResponse(402, fields, "{}");
        header.clear();
        if (!response) {
            return std::unexpected{wire::Failure{wire::Error::MissingPaymentRequired}};
        }
        return wire::decodeRequired(*response, policy());
    }();
    if (!result || result->amount.toDecimal() != "10000" ||
        result->resource != policy().resource || result->recipient != policy().recipient) {
        return 1;
    }
    const std::array duplicate{http::FieldView{"PAYMENT-REQUIRED", fixture},
                               http::FieldView{"payment-required", fixture}};
    const std::array valid{duplicate.front()};
    const auto repeated = makeResponse(402, duplicate, "");
    const auto ok = makeResponse(200, valid, "");
    const auto bodyOnly = makeResponse(402, {}, fixture);
    const auto badBase64 = makeResponse(402, std::array{http::FieldView{"Payment-Required", "Zh=="}}, "");
    if (!repeated || !ok || !bodyOnly || !badBase64) {
        return 1;
    }
    auto constraints = policy();
    constraints.maximumAmount = *core::UInt256::fromDecimal("9999");
    const auto validResponse = makeResponse(402, valid, "");
    if (!validResponse) {
        return 1;
    }
    const auto rejectsResponse = [](const http::Response& response, wire::Failure expected) {
        const auto decoded = wire::decodeRequired(response, policy());
        return !decoded && decoded.error() == expected;
    };
    const auto exceeded = wire::decodeRequired(*validResponse, constraints);
    return rejectsResponse(*repeated, wire::Failure{wire::Error::DuplicatePaymentRequired}) &&
                   rejectsResponse(*ok, wire::Failure{wire::Error::UnexpectedStatus}) &&
                   rejectsResponse(*bodyOnly, wire::Failure{wire::Error::MissingPaymentRequired}) &&
                   rejectsResponse(*badBase64, wire::Failure{base64::Error::NonCanonical}) &&
                   !exceeded && exceeded.error() == wire::Failure{
                       x402::json::Failure{x402::Error::AmountExceedsLimit}}
               ? 0
               : 1;
}

}

int main(int argc, char** argv)
{
    if (argc != 2) {
        return 2;
    }
    const std::string_view name{argv[1]};
    if (name == "profile") {
        return profile();
    }
    if (name == "invalid") {
        return invalid();
    }
    if (name == "limits") {
        return limits();
    }
    if (name == "bridge") {
        return bridge();
    }
    return 2;
}
