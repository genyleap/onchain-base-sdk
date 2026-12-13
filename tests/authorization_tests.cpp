#include <array>
#include <cstdint>
#include <expected>
#include <limits>
#include <string>
#include <string_view>
#include <variant>

import onchain.core;
import onchain.payment.x402;
import onchain.payment.x402.authorization;

namespace {

namespace core = onchain::core;
namespace x402 = onchain::payment::x402;
namespace auth = x402::authorization;

auto policy() -> auth::Policy
{
    return {
        .requirement = {
            .chainId = *core::UInt256::fromDecimal("84532"),
            .asset = *core::Address::fromHex("0x036CbD53842c5426634e7929541eC2318f3dCF7e"),
            .recipient = *core::Address::fromHex("0x209693Bc6afc0C5328bA36FaF03C514EF312287C"),
            .maximumAmount = *core::UInt256::fromDecimal("10000"),
            .maximumTimeoutSeconds = 60,
            .resource = "https://api.example.com/premium-data",
            .domainName = "USDC",
            .domainVersion = "2"},
        .expectedPayer = *core::Address::fromHex("0x0000000000000000000000000000000000000001"),
        .nowUnixSeconds = 1000,
        .maximumBackdateSeconds = 30};
}

auto requirement() -> x402::Requirement
{
    const auto constraints = policy().requirement;
    return {
        .chainId = constraints.chainId,
        .asset = constraints.asset,
        .recipient = constraints.recipient,
        .amount = constraints.maximumAmount,
        .maxTimeoutSeconds = constraints.maximumTimeoutSeconds,
        .resource = std::string{constraints.resource},
        .domainName = std::string{constraints.domainName},
        .domainVersion = std::string{constraints.domainVersion}};
}

auto fields() -> auth::Fields
{
    return {
        .payer = policy().expectedPayer,
        .nonce = *core::Hash256::fromHex(
            "0x0000000000000000000000000000000000000000000000000000000000000001"),
        .validAfter = 970,
        .validBefore = 1060};
}

template <typename E>
bool rejects(const x402::Requirement& input, const auth::Fields& value,
             const auth::Policy& constraints, E error)
{
    const auto result = auth::PreparedAuthorization::capture(input, value, constraints);
    return !result && result.error() == auth::Failure{error};
}

int ownership()
{
    auto input = requirement();
    auto value = fields();
    const auto prepared = auth::PreparedAuthorization::capture(input, value, policy());
    if (!prepared) {
        return 1;
    }
    input.resource.clear();
    input.amount = {};
    value.nonce = core::Hash256{core::Hash256::Bytes{}};
    const auto copy = *prepared;
    auto extracted = copy.requirement();
    extracted.resource.clear();
    return prepared->requirement().resource == policy().requirement.resource &&
                   copy.requirement().amount == policy().requirement.maximumAmount &&
                   copy.fields().nonce == fields().nonce &&
                   copy.fields().payer == fields().payer &&
                   copy.fields().validBefore == 1060 && copy.fields().validAfter == 970
               ? 0 : 1;
}

int invalid()
{
    auto input = requirement();
    auto value = fields();
    auto constraints = policy();
    input.amount = *core::UInt256::fromDecimal("10001");
    if (!rejects(input, value, constraints, x402::Error::AmountExceedsLimit)) {
        return 1;
    }
    input = requirement();
    input.resource = "https://other.example.com/premium-data";
    if (!rejects(input, value, constraints, x402::Error::ResourceMismatch)) {
        return 1;
    }
    input = requirement();
    input.chainId = *core::UInt256::fromDecimal("8453");
    if (!rejects(input, value, constraints, x402::Error::ChainMismatch)) {
        return 1;
    }
    input = requirement();
    input.domainVersion = "1";
    if (!rejects(input, value, constraints, x402::Error::DomainMismatch)) {
        return 1;
    }
    input = requirement();
    value.payer = input.recipient;
    if (!rejects(input, value, constraints, auth::Error::PayerMismatch)) {
        return 1;
    }
    value = fields();
    value.nonce = core::Hash256{core::Hash256::Bytes{}};
    if (!rejects(input, value, constraints, auth::Error::InvalidNonce)) {
        return 1;
    }
    constraints.expectedPayer = core::Address{core::Address::Bytes{}};
    return rejects(input, fields(), constraints, auth::Error::InvalidPolicy) ? 0 : 1;
}

int window()
{
    const auto input = requirement();
    auto value = fields();
    auto constraints = policy();
    value.validAfter = constraints.nowUnixSeconds;
    if (!rejects(input, value, constraints, auth::Error::InvalidWindow)) {
        return 1;
    }
    value = fields();
    value.validBefore = constraints.nowUnixSeconds;
    if (!rejects(input, value, constraints, auth::Error::InvalidWindow)) {
        return 1;
    }
    value = fields();
    value.validAfter = 969;
    if (!rejects(input, value, constraints, auth::Error::BackdateExceedsLimit)) {
        return 1;
    }
    value = fields();
    value.validBefore = 1061;
    if (!rejects(input, value, constraints, auth::Error::TimeoutExceedsLimit)) {
        return 1;
    }
    constexpr auto maximum = std::numeric_limits<std::uint64_t>::max();
    constraints.nowUnixSeconds = maximum - 1;
    value.validAfter = maximum - 2;
    value.validBefore = maximum;
    if (!auth::PreparedAuthorization::capture(input, value, constraints)) {
        return 1;
    }
    constraints.nowUnixSeconds = maximum;
    return rejects(input, value, constraints, auth::Error::InvalidWindow) ? 0 : 1;
}

}

int main(int argc, char** argv)
{
    if (argc != 2) {
        return 2;
    }
    const std::string_view name{argv[1]};
    if (name == "ownership") {
        return ownership();
    }
    if (name == "invalid") {
        return invalid();
    }
    if (name == "window") {
        return window();
    }
    return 2;
}
