#include <array>
#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <variant>

import onchain.core;
import onchain.encoding.json;
import onchain.payment.x402;
import onchain.payment.x402.json;

namespace {

namespace core = onchain::core;

namespace x402 = onchain::payment::x402;

namespace wire = x402::json;

namespace tree = onchain::encoding::json;

constexpr std::string_view example{
    R"({"x402Version":2,"resource":{"url":"https://api.example.com/premium-data","description":"Data","mimeType":"application/json"},"accepts":[{"scheme":"exact","network":"eip155:84532","amount":"10000","asset":"0x036CbD53842c5426634e7929541eC2318f3dCF7e","payTo":"0x209693Bc6afc0C5328bA36FaF03C514EF312287C","maxTimeoutSeconds":60,"extra":{"name":"USDC","version":"2"}}],"extensions":{}})"};

auto policy() -> x402::Policy
{
    return {.chainId = *core::UInt256::fromDecimal("84532"),
        .asset = *core::Address::fromHex("0x036CbD53842c5426634e7929541eC2318f3dCF7e"),
        .recipient = *core::Address::fromHex("0x209693Bc6afc0C5328bA36FaF03C514EF312287C"),
        .maximumAmount = *core::UInt256::fromDecimal("10000"),
        .maximumTimeoutSeconds = 60,
        .resource = "https://api.example.com/premium-data",
        .domainName = "USDC",
        .domainVersion = "2"};
}

std::string changed(std::string_view oldText, std::string_view newText)
{
    std::string result{example};
    const auto position = result.find(oldText);
    if (position != std::string::npos) {
        result.replace(position, oldText.size(), newText);
    }
    return result;
}

template <typename E>
bool rejects(std::string_view input, E error)
{
    const auto result = wire::decode(input, policy());
    return !result && result.error() == wire::Failure{error};
}

int profile()
{
    std::string input{example};
    const auto result = wire::decode(input, policy());
    input.clear();
    if (!result || result->amount.toDecimal() != "10000" || result->chainId != policy().chainId ||
        result->asset != policy().asset || result->recipient != policy().recipient ||
        result->resource != policy().resource || result->domainName != "USDC" ||
        result->domainVersion != "2" || result->maxTimeoutSeconds != 60) {
        return 1;
    }
    return wire::decode(changed(R"("name":"USDC")",
                            R"("name":"USDC","assetTransferMethod":"eip3009","paymentFlow":"authorization")"),
               policy())
               ? 0
               : 1;
}

int malformed()
{
    using wire::Error;

    return rejects("{", tree::Error::InvalidJson) &&
                   rejects(changed(R"("x402Version":2)", R"("x402Version":2,"x402Version":2)"),
                       tree::Error::DuplicateKey) &&
                   rejects(changed(R"("name":"USDC")", R"("name":"USDC","\u006eame":"USDC")"),
                       tree::Error::DuplicateKey) &&
                   rejects(changed(R"("x402Version":2)", R"("x402Version":"2")"), Error::InvalidSchema) &&
                   rejects(changed(R"("amount":"10000")", R"("amount":10000)"), Error::InvalidSchema) &&
                   rejects(changed(R"("maxTimeoutSeconds":60)", R"("maxTimeoutSeconds":6e1)"),
                       Error::InvalidSchema) &&
                   rejects(changed(R"("maxTimeoutSeconds":60)", R"("maxTimeoutSeconds":18446744073709551616)"),
                       Error::InvalidSchema) &&
                   rejects(changed(R"("extensions":{})", R"("extensions":null)"), Error::InvalidSchema) &&
                   rejects(changed(R"("extensions":{})", R"("extensions":{"test":{}})"),
                       Error::UnsupportedExtensions) &&
                   rejects(changed(R"("extensions":{})", R"("extensions":{},"unknown":true)"),
                       Error::UnsupportedField) &&
                   rejects(changed(R"("name":"USDC")", R"("name":"USDC","other":true)"),
                       Error::UnsupportedField) &&
                   rejects(R"({"x402Version":2,"resource":{},"accepts":[]})", Error::UnsupportedOptions)
               ? 0
               : 1;
}

int limits()
{
    using wire::Error;

    const std::string oversized(wire::maximumMessageSize + 1, ' ');
    return rejects(oversized, Error::SizeLimit) &&
                   rejects(changed(R"("amount":"10000")", R"("amount":"10001")"),
                       x402::Error::AmountExceedsLimit) &&
                   rejects(changed(R"("network":"eip155:84532")", R"("network":"eip155:8453")"),
                       x402::Error::ChainMismatch) &&
                   rejects(changed(R"("x402Version":2)", R"("x402Version":1)"),
                       x402::Error::UnsupportedVersion) &&
                   rejects(changed(R"("name":"USDC")", R"("name":"USDC","paymentFlow":"upfront")"),
                       x402::Error::UnsupportedPaymentFlow) &&
                   rejects("[[[[[[[[[0]]]]]]]]]", tree::Error::DepthLimit)
               ? 0
               : 1;
}

auto settlementPolicy() -> wire::SettlementPolicy
{
    return {.chainId = policy().chainId,
        .payer = *core::Address::fromHex("0x857b06519E91e3A54538791bDbb0E22373e36b66"),
        .amount = *core::UInt256::fromDecimal("10000")};
}

// Pinned V2 section 5.3 example, a fictional remote report, not chain evidence.
constexpr std::string_view settled{
    R"({"success":true,"transaction":"0x1234567890abcdef1234567890abcdef1234567890abcdef1234567890abcdef","network":"eip155:84532","payer":"0x857b06519E91e3A54538791bDbb0E22373e36b66"})"};

std::string settlementChanged(std::string_view oldText, std::string_view newText)
{
    std::string result{settled};
    const auto position = result.find(oldText);
    if (position != std::string::npos) {
        result.replace(position, oldText.size(), newText);
    }
    return result;
}

template <typename E>
bool settlementRejects(std::string_view input, E error)
{
    const auto result = wire::decodeSettlement(input, settlementPolicy());
    return !result && result.error() == wire::SettlementFailure{error};
}

int settlementReports()
{
    auto input = std::string{settled};
    const auto report = wire::decodeSettlement(input, settlementPolicy());
    input.clear();
    if (!report || report->status != wire::SettlementStatus::ReportedSuccess ||
        report->chainId != settlementPolicy().chainId || report->payer != settlementPolicy().payer ||
        !report->transaction ||
        report->transaction->toHex() != "0x1234567890abcdef1234567890abcdef1234567890abcdef1234567890abcdef" ||
        report->amount || report->errorReason || report->errorMessage) {
        return 1;
    }
    const auto pending = wire::decodeSettlement(
        settlementChanged(R"("success":true)",
            R"("success":false,"errorReason":"settlement_pending","errorMessage":"Awaiting receipt")"),
        settlementPolicy());
    if (!pending || pending->status != wire::SettlementStatus::Pending ||
        pending->transaction != report->transaction || pending->errorReason != "settlement_pending" ||
        pending->errorMessage != "Awaiting receipt") {
        return 2;
    }
    const auto failed = wire::decodeSettlement(
        R"({"success":false,"transaction":"","network":"eip155:84532"})", settlementPolicy());
    if (!failed || failed->status != wire::SettlementStatus::ReportedFailure || failed->transaction ||
        failed->payer || failed->amount) {
        return 3;
    }
    const auto withAmount = wire::decodeSettlement(
        settlementChanged(R"("success":true)", R"("success":true,"amount":"10000","extensions":{})"),
        settlementPolicy());
    if (!withAmount || withAmount->amount != settlementPolicy().amount) {
        return 4;
    }
    const auto unconfirmed = wire::decodeSettlement(
        settlementChanged(R"("success":true)", R"("success":false,"errorReason":"unknown_error")"),
        settlementPolicy());
    return unconfirmed && unconfirmed->status == wire::SettlementStatus::ReportedFailure &&
                   unconfirmed->transaction == report->transaction
               ? 0
               : 5;
}

int settlementRejections()
{
    using wire::SettlementError;
    using wire::Error;
    return settlementRejects(R"({"success":true,"transaction":"","network":"eip155:84532"})",
               SettlementError::InconsistentStatus) &&
                   settlementRejects(
                       R"({"success":false,"errorReason":"settlement_pending","transaction":"","network":"eip155:84532"})",
                       SettlementError::InconsistentStatus) &&
                   settlementRejects(settlementChanged(R"("success":true)",
                                         R"("success":true,"errorReason":"settlement_pending")"),
                       SettlementError::InconsistentStatus) &&
                   settlementRejects(
                       settlementChanged(R"("success":true)", R"("success":"true")"), Error::InvalidSchema) &&
                   settlementRejects(
                       settlementChanged(R"("success":true)", R"("success":true,"\u0073uccess":false)"),
                       tree::Error::DuplicateKey) &&
                   settlementRejects(
                       settlementChanged(R"("success":true)", R"("success":true,"amount":"010000")"),
                       SettlementError::InvalidAmount) &&
                   settlementRejects(
                       settlementChanged(R"("success":true)", R"("success":true,"amount":"9999")"),
                       SettlementError::AmountMismatch) &&
                   settlementRejects(
                       settlementChanged(R"("success":true)", R"("success":true,"amount":10000)"),
                       Error::InvalidSchema) &&
                   settlementRejects(
                       settlementChanged("eip155:84532", "eip155:8453"), SettlementError::NetworkMismatch) &&
                   settlementRejects(settlementChanged("0x857b06519E91e3A54538791bDbb0E22373e36b66",
                                         "0x0000000000000000000000000000000000000001"),
                       SettlementError::PayerMismatch) &&
                   settlementRejects(
                       settlementChanged("0x1234567890abcdef1234567890abcdef1234567890abcdef1234567890abcdef",
                           "0x0000000000000000000000000000000000000000000000000000000000000000"),
                       SettlementError::InvalidTransaction) &&
                   settlementRejects(
                       settlementChanged(R"("success":true)", R"("success":true,"extensions":{"test":{}})"),
                       Error::UnsupportedExtensions) &&
                   settlementRejects(settlementChanged(R"("success":true)", R"("success":true,"extra":{})"),
                       Error::UnsupportedField) &&
                   settlementRejects(settlementChanged(R"("success":true)",
                                         R"("success":false,"errorReason":"bad\u0000reason")"),
                       Error::InvalidSchema) &&
                   settlementRejects(std::string(wire::maximumMessageSize + 1, ' '), Error::SizeLimit)
               ? 0
               : 1;
}

constexpr std::string_view payloadSignature{
    "0x0000000000000000000000000000000000000000000000000000000000000001"
    "0000000000000000000000000000000000000000000000000000000000000002"
    "1b"};

auto payloadExpectation() -> wire::PayloadExpectation
{
    return {.requirement = policy(),
        .payer = *core::Address::fromHex("0x0000000000000000000000000000000000000033"),
        .nonce = *core::Hash256::fromHex("0x0000000000000000000000000000000000000000000000000000000000000001"),
        .validAfter = 970,
        .validBefore = 1060,
        .signature = payloadSignature};
}

// Synthetic structural-only input. No real signature or live authorization.
std::string payloadFixture()
{
    return std::string{
               R"({"x402Version":2,"resource":{"url":"https://api.example.com/premium-data"},"accepted":{"scheme":"exact","network":"eip155:84532","amount":"10000","asset":"0x036CbD53842c5426634e7929541eC2318f3dCF7e","payTo":"0x209693Bc6afc0C5328bA36FaF03C514EF312287C","maxTimeoutSeconds":60,"extra":{"name":"USDC","version":"2"}},"payload":{"signature":")"} +
           std::string{payloadSignature} +
           R"(","authorization":{"from":"0x0000000000000000000000000000000000000033","to":"0x209693Bc6afc0C5328bA36FaF03C514EF312287C","value":"10000","validAfter":"970","validBefore":"1060","nonce":"0x0000000000000000000000000000000000000000000000000000000000000001"}},"extensions":{}})";
}

std::string payloadChanged(std::string_view from, std::string_view to)
{
    auto input = payloadFixture();
    const auto pos = input.find(from);
    if (pos != std::string::npos) {
        input.replace(pos, from.size(), to);
    }
    return input;
}

template <typename E>
bool payloadRejects(std::string_view input, E error)
{
    const auto result = wire::validatePayload(input, payloadExpectation());
    return !result && result.error() == wire::PayloadFailure{error};
}

int payloadProfile()
{
    const auto input = payloadFixture();
    const auto uppercase = payloadChanged("1b\"", "1B\"");
    auto expected = payloadExpectation();
    if (!wire::validatePayload(input, expected) || !wire::validatePayload(uppercase, expected) ||
        !wire::validatePayload(
            payloadChanged(R"("name":"USDC")",
                R"("name":"USDC","assetTransferMethod":"eip3009","paymentFlow":"authorization")"),
            expected)) {
        return 1;
    }
    expected.validBefore = expected.validAfter;
    const auto invalid = wire::validatePayload(input, expected);
    return !invalid && invalid.error() == wire::PayloadFailure{wire::PayloadError::InvalidExpectation} ? 0
                                                                                                       : 2;
}

int payloadInvalid()
{
    using wire::PayloadError;
    using wire::Error;
    const auto malformedSignature = payloadChanged("1b\"", "1d\"");
    const auto wrongSignature = payloadChanged("1b\"", "1c\"");
    return payloadRejects(payloadChanged(R"("amount":"10000")", R"("amount":"9999")"),
               PayloadError::RequirementMismatch) &&
                   payloadRejects(payloadChanged(R"("maxTimeoutSeconds":60)", R"("maxTimeoutSeconds":59)"),
                       PayloadError::RequirementMismatch) &&
                   payloadRejects(payloadChanged(R"("value":"10000")", R"("value":"9999")"),
                       PayloadError::AuthorizationMismatch) &&
                   payloadRejects(payloadChanged(R"("validBefore":"1060")", R"("validBefore":"1061")"),
                       PayloadError::AuthorizationMismatch) &&
                   payloadRejects(payloadChanged(R"("validAfter":"970")", R"("validAfter":"0970")"),
                       PayloadError::InvalidAuthorization) &&
                   payloadRejects(payloadChanged(R"("validAfter":"970")", R"("validAfter":970)"),
                       wire::Failure{Error::InvalidSchema}) &&
                   payloadRejects(payloadChanged("0000000000000000000000000000000000000033",
                                      "0000000000000000000000000000000000000034"),
                       PayloadError::AuthorizationMismatch) &&
                   payloadRejects(
                       payloadChanged(
                           R"("nonce":"0x0000000000000000000000000000000000000000000000000000000000000001")",
                           R"("nonce":"0x0000000000000000000000000000000000000000000000000000000000000002")"),
                       PayloadError::AuthorizationMismatch) &&
                   payloadRejects(payloadChanged("https://api.example.com/premium-data",
                                      "https://example.invalid/other"),
                       wire::Failure{x402::Error::ResourceMismatch}) &&
                   payloadRejects(malformedSignature, PayloadError::InvalidSignature) &&
                   payloadRejects(wrongSignature, PayloadError::SignatureMismatch) &&
                   payloadRejects(
                       payloadChanged(R"("value":"10000")", R"("value":"10000","\u0076alue":"10000")"),
                       wire::Failure{tree::Error::DuplicateKey}) &&
                   payloadRejects(payloadChanged(R"("extensions":{})", R"("extensions":{"unknown":{}})"),
                       wire::Failure{Error::UnsupportedExtensions}) &&
                   payloadRejects(payloadChanged(R"("value":"10000")", R"("value":"10000","other":true)"),
                       wire::Failure{Error::UnsupportedField}) &&
                   payloadRejects(
                       std::string(wire::maximumMessageSize + 1, ' '), wire::Failure{Error::SizeLimit})
               ? 0
               : 3;
}

}

int main(int argc, char** argv)
{
    if (argc != 2) {
        return 2;
    }
    const std::string_view test{argv[1]};
    if (test == "profile") {
        return profile();
    }
    if (test == "malformed") {
        return malformed();
    }
    if (test == "limits") {
        return limits();
    }
    if (test == "settlement") {
        return settlementReports();
    }
    if (test == "settlement-invalid") {
        return settlementRejections();
    }
    if (test == "payload") {
        return payloadProfile();
    }
    if (test == "payload-invalid") {
        return payloadInvalid();
    }
    return 2;
}
