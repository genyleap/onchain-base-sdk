#include <array>
#include <chrono>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <variant>
#include <utility>

#include "support/x402_fixture.hpp"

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

using onchain::test::x402::fixture;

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


namespace json = x402::json;

auto settlementPolicy() -> json::SettlementPolicy
{
    return {.chainId = policy().chainId,
            .payer = *core::Address::fromHex("0x857b06519E91e3A54538791bDbb0E22373e36b66"),
            .amount = *core::UInt256::fromDecimal("10000")};
}

// Pinned V2 HTTP transport's example response, not actual chain evidence.
constexpr std::string_view settlementFixture{
    "eyJzdWNjZXNzIjp0cnVlLCJ0cmFuc2FjdGlvbiI6IjB4MTIzNDU2Nzg5MGFiY2RlZjEyMzQ1Njc4OTBhYmNkZWYxMjM0NTY3ODkwYWJjZGVmMTIzNDU2Nzg5MGFiY2RlZiIsIm5ldHdvcmsiOiJlaXAxNTU6ODQ1MzIiLCJwYXllciI6IjB4ODU3YjA2NTE5RTkxZTNBNTQ1Mzg3OTFiRGJiMEUyMjM3M2UzNmI2NiJ9"};

int settlement()
{
    const std::string value = " \t" + std::string{settlementFixture} + "\t ";
    const std::array fields{wire::Header{"Content-Type", "application/json"},
                            wire::Header{"PaYmEnT-ReSpOnSe", value}};
    const auto result = wire::decodeResponse(200, fields, settlementPolicy());
    if (!result || result->httpStatus != 200 ||
        result->report.status != json::SettlementStatus::ReportedSuccess ||
        !result->report.transaction || !result->report.payer ||
        *result->report.payer != settlementPolicy().payer) {
        return 1;
    }
    // HTTP delivery and settlement are independent claims.
    const auto error = wire::decodeResponse(500, fields, settlementPolicy());
    if (!error || error->httpStatus != 500 ||
        error->report.status != json::SettlementStatus::ReportedSuccess ||
        error->report.transaction != result->report.transaction) {
        return 2;
    }
    const auto pending = base64::encode(
        R"({"success":false,"errorReason":"settlement_pending","transaction":"0x1234567890abcdef1234567890abcdef1234567890abcdef1234567890abcdef","network":"eip155:84532"})");
    const auto failed = base64::encode(
        R"({"success":false,"transaction":"","network":"eip155:84532","errorReason":"insufficient_funds"})");
    if (!pending || !failed) {
        return 3;
    }
    const auto pendingReport = wire::decodeResponse(402,
        std::array{wire::Header{"PAYMENT-RESPONSE", *pending}}, settlementPolicy());
    const auto failedReport = wire::decodeResponse(402,
        std::array{wire::Header{"PAYMENT-RESPONSE", *failed}}, settlementPolicy());
    return pendingReport && pendingReport->report.status == json::SettlementStatus::Pending &&
                   pendingReport->report.transaction == result->report.transaction &&
                   failedReport && failedReport->report.status == json::SettlementStatus::ReportedFailure &&
                   !failedReport->report.transaction ? 0 : 4;
}

template <typename E>
bool rejectsSettlement(std::uint16_t status, std::span<const wire::Header> fields, E error)
{
    const auto result = wire::decodeResponse(status, fields, settlementPolicy());
    return !result && result.error() == wire::SettlementFailure{error};
}

int settlementInvalid()
{
    using wire::Error;
    const std::array valid{wire::Header{"PAYMENT-RESPONSE", settlementFixture}};
    const std::array duplicate{valid.front(), wire::Header{"payment-response", ""}};
    const std::array missing{wire::Header{"PAYMENT-REQUIRED", fixture}};
    const std::array malformed{wire::Header{"payment-response", "Zh=="}};
    const std::array combined{wire::Header{"payment-response", "Zg==,Zg=="}};
    const std::array<wire::Header, wire::maximumHeaderCount + 1> excessive{};
    const std::string large(wire::maximumHeaderBytes + 1, 'A');
    const auto oversized = base64::encode(std::string(json::maximumMessageSize + 1, 'x'));
    const auto wrongNetwork = base64::encode(
        R"({"success":false,"transaction":"","network":"eip155:8453"})");
    if (!oversized || !wrongNetwork) {
        return 1;
    }
    return rejectsSettlement(101, valid, Error::UnexpectedStatus) &&
        rejectsSettlement(600, valid, Error::UnexpectedStatus) &&
        rejectsSettlement(200, duplicate, Error::DuplicatePaymentResponse) &&
        rejectsSettlement(402, missing, Error::MissingPaymentResponse) &&
        rejectsSettlement(200, malformed, base64::Error::NonCanonical) &&
        !wire::decodeResponse(200, combined, settlementPolicy()) &&
        rejectsSettlement(200, excessive, Error::HeaderLimit) &&
        rejectsSettlement(200, std::array{valid.front(), wire::Header{"Other", large}}, Error::HeaderLimit) &&
        rejectsSettlement(200, std::array{wire::Header{"payment-response", *oversized}}, base64::Error::SizeLimit) &&
        rejectsSettlement(402, std::array{wire::Header{"payment-response", *wrongNetwork}},
                          json::SettlementFailure{json::SettlementError::NetworkMismatch}) ? 0 : 2;
}

int settlementBridge()
{
    constexpr transport::Clock::time_point now{};
    const auto req = http::Request::create(http::Method::Get, "/premium-data", {}, "",
                                           {.deadline = now + std::chrono::seconds{1}}, now);
    if (!req) {
        return 1;
    }
    const auto result = [&]() -> std::expected<wire::SettlementResponse, wire::SettlementFailure> {
        std::string header{settlementFixture};
        const auto response = http::acceptReply(*req, 200,
            std::array{http::FieldView{"PaYmEnT-ReSpOnSe", header}}, "{}", now);
        header.clear();
        if (!response) {
            return std::unexpected{wire::SettlementFailure{wire::Error::MissingPaymentResponse}};
        }
        return wire::decodeResponse(*response, settlementPolicy());
    }();
    if (!result || result->httpStatus != 200 || !result->report.transaction ||
        result->report.status != json::SettlementStatus::ReportedSuccess) {
        return 2;
    }
    const auto duplicate = http::acceptReply(*req, 402,
        std::array{http::FieldView{"Payment-Response", settlementFixture},
                   http::FieldView{"Other", "separate"},
                   http::FieldView{"payment-response", settlementFixture}}, "", now);
    const auto bodyOnly = http::acceptReply(*req, 200, {}, settlementFixture, now);
    if (!duplicate || !bodyOnly) {
        return 3;
    }
    const auto repeated = wire::decodeResponse(*duplicate, settlementPolicy());
    const auto missing = wire::decodeResponse(*bodyOnly, settlementPolicy());
    return !repeated && repeated.error() == wire::SettlementFailure{wire::Error::DuplicatePaymentResponse} &&
                   !missing && missing.error() == wire::SettlementFailure{wire::Error::MissingPaymentResponse}
               ? 0 : 4;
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
    if (name == "settlement") {
        return settlement();
    }
    if (name == "settlement-invalid") {
        return settlementInvalid();
    }
    if (name == "settlement-bridge") {
        return settlementBridge();
    }
    return 2;
}
