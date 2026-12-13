#include <array>
#include <expected>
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

auto changed(std::string_view oldText, std::string_view newText) -> std::string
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
    if (!result || result->amount.toDecimal() != "10000" ||
        result->chainId != policy().chainId || result->asset != policy().asset ||
        result->recipient != policy().recipient || result->resource != policy().resource ||
        result->domainName != "USDC" || result->domainVersion != "2" ||
        result->maxTimeoutSeconds != 60) {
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
                   rejects(changed(R"("x402Version":2)", R"("x402Version":"2")"),
                           Error::InvalidSchema) &&
                   rejects(changed(R"("amount":"10000")", R"("amount":10000)"),
                           Error::InvalidSchema) &&
                   rejects(changed(R"("maxTimeoutSeconds":60)", R"("maxTimeoutSeconds":6e1)"),
                           Error::InvalidSchema) &&
                   rejects(changed(R"("maxTimeoutSeconds":60)", R"("maxTimeoutSeconds":18446744073709551616)"),
                           Error::InvalidSchema) &&
                   rejects(changed(R"("extensions":{})", R"("extensions":null)"),
                           Error::InvalidSchema) &&
                   rejects(changed(R"("extensions":{})", R"("extensions":{"test":{}})"),
                           Error::UnsupportedExtensions) &&
                   rejects(changed(R"("extensions":{})", R"("extensions":{},"unknown":true)"),
                           Error::UnsupportedField) &&
                   rejects(changed(R"("name":"USDC")", R"("name":"USDC","other":true)"),
                           Error::UnsupportedField) &&
                   rejects(R"({"x402Version":2,"resource":{},"accepts":[]})",
                           Error::UnsupportedOptions)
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
    return 2;
}
