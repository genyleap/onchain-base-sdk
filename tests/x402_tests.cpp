#include <array>
#include <cstdint>
#include <expected>
#include <initializer_list>
#include <limits>
#include <string>
#include <string_view>

import onchain.core;
import onchain.payment.x402;

namespace {

namespace core = onchain::core;

namespace x402 = onchain::payment::x402;

constexpr std::string_view resource{"https://api.example.com/premium-data"};

constexpr std::string_view asset{"0x036CbD53842c5426634e7929541eC2318f3dCF7e"};

constexpr std::string_view recipient{"0x209693Bc6afc0C5328bA36FaF03C514EF312287C"};

auto fields() -> x402::RequirementFields
{
    return {
        .version = 2,
        .resource = resource,
        .scheme = "exact",
        .network = "eip155:84532",
        .amount = "10000",
        .asset = asset,
        .payTo = recipient,
        .maxTimeoutSeconds = 60,
        .domainName = "USDC",
        .domainVersion = "2"};
}

auto policy() -> x402::Policy
{
    return {
        .chainId = *core::UInt256::fromDecimal("84532"),
        .asset = *core::Address::fromHex(asset),
        .recipient = *core::Address::fromHex(recipient),
        .maximumAmount = *core::UInt256::fromDecimal("10000"),
        .maximumTimeoutSeconds = 60,
        .resource = resource,
        .domainName = "USDC",
        .domainVersion = "2"};
}

bool rejects(const x402::RequirementFields& input, x402::Error error,
             const x402::Policy& constraints = policy())
{
    const auto result = x402::validate(input, constraints);
    return !result && result.error() == error;
}

int profile()
{
    auto input = fields();
    auto constraints = policy();
    const auto result = x402::validate(input, constraints);
    if (!result || result->chainId != constraints.chainId ||
        result->asset != constraints.asset || result->recipient != constraints.recipient ||
        result->amount != constraints.maximumAmount || result->maxTimeoutSeconds != 60 ||
        result->resource != resource || result->domainName != "USDC" ||
        result->domainVersion != "2") {
        return 1;
    }
    input.assetTransferMethod = "eip3009";
    input.paymentFlow = "authorization";
    input.asset = "0x036cbd53842c5426634e7929541ec2318f3dcf7e";
    if (!x402::validate(input, constraints)) {
        return 1;
    }
    input.network = "eip155:8453";
    if (!rejects(input, x402::Error::ChainMismatch)) {
        return 1;
    }
    constraints.chainId = *core::UInt256::fromDecimal("8453");
    return x402::validate(input, constraints) ? 0 : 1;
}

int invalid()
{
    using x402::Error;

    auto input = fields();
    input.version = 1;
    if (!rejects(input, Error::UnsupportedVersion)) {
        return 1;
    }
    input = fields();
    input.scheme = "upto";
    if (!rejects(input, Error::UnsupportedScheme)) {
        return 1;
    }
    input = fields();
    for (const auto network : {"eip155:084532", "84532", "eip155:1", "solana:84532"}) {
        input.network = network;
        if (!rejects(input, Error::UnsupportedNetwork)) {
            return 1;
        }
    }
    input = fields();
    for (const auto method : {"", "permit2", "erc7710"}) {
        input.assetTransferMethod = method;
        if (!rejects(input, Error::UnsupportedTransferMethod)) {
            return 1;
        }
    }
    input = fields();
    for (const auto flow : {"", "upfront", "escrow"}) {
        input.paymentFlow = flow;
        if (!rejects(input, Error::UnsupportedPaymentFlow)) {
            return 1;
        }
    }
    input = fields();
    input.resource = "https://other.example.com/premium-data";
    if (!rejects(input, Error::ResourceMismatch)) {
        return 1;
    }
    input = fields();
    input.asset = recipient;
    if (!rejects(input, Error::AssetMismatch)) {
        return 1;
    }
    input.asset = "0x0000000000000000000000000000000000000000";
    if (!rejects(input, Error::InvalidAsset)) {
        return 1;
    }
    input = fields();
    input.payTo = asset;
    if (!rejects(input, Error::RecipientMismatch)) {
        return 1;
    }
    input.payTo = "merchant";
    if (!rejects(input, Error::InvalidRecipient)) {
        return 1;
    }
    input = fields();
    input.domainName = "Other";
    if (!rejects(input, Error::DomainMismatch)) {
        return 1;
    }
    input = fields();
    input.domainVersion = "";
    if (!rejects(input, Error::DomainMismatch)) {
        return 1;
    }
    auto constraints = policy();
    constraints.maximumAmount = {};
    return rejects(fields(), Error::InvalidPolicy, constraints) ? 0 : 1;
}

int limits()
{
    using x402::Error;

    auto input = fields();
    for (const auto amount : {"0", "00", "01", "-1", "1.0", "1e4", ""}) {
        input.amount = amount;
        if (!rejects(input, Error::InvalidAmount)) {
            return 1;
        }
    }
    input.amount = "10001";
    if (!rejects(input, Error::AmountExceedsLimit)) {
        return 1;
    }
    constexpr std::string_view maximum{
        "115792089237316195423570985008687907853269984665640564039457584007913129639935"};
    constexpr std::string_view overflow{
        "115792089237316195423570985008687907853269984665640564039457584007913129639936"};
    auto constraints = policy();
    constraints.maximumAmount = *core::UInt256::fromDecimal(maximum);
    input.amount = maximum;
    if (!x402::validate(input, constraints)) {
        return 1;
    }
    input.amount = overflow;
    if (!rejects(input, Error::InvalidAmount, constraints)) {
        return 1;
    }
    input = fields();
    for (const auto timeout : {std::uint64_t{0}, std::uint64_t{61},
                              std::numeric_limits<std::uint64_t>::max()}) {
        input.maxTimeoutSeconds = timeout;
        if (!rejects(input, Error::InvalidTimeout)) {
            return 1;
        }
    }
    input = fields();
    const std::string oversized(2049, 'x');
    input.resource = oversized;
    if (!rejects(input, Error::ResourceMismatch)) {
        return 1;
    }
    input = fields();
    input.domainName = std::string_view{"USDC\0", 5};
    if (!rejects(input, Error::DomainMismatch)) {
        return 1;
    }
    return 0;
}

int ownership()
{
    auto input = fields();
    auto constraints = policy();
    std::string url{resource};
    std::string name{"USDC"};
    std::string version{"2"};
    input.resource = constraints.resource = url;
    input.domainName = constraints.domainName = name;
    input.domainVersion = constraints.domainVersion = version;
    const auto result = x402::validate(input, constraints);
    url.assign("changed");
    name.assign("changed");
    version.assign("changed");
    return result && result->resource == resource && result->domainName == "USDC" &&
                   result->domainVersion == "2"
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
    if (test == "invalid") {
        return invalid();
    }
    if (test == "limits") {
        return limits();
    }
    if (test == "ownership") {
        return ownership();
    }
    return 2;
}
