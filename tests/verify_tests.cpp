#include <array>
#include <chrono>
#include <cstdint>
#include <expected>
#include <string>
#include <string_view>
#include <variant>

import onchain.core;
import onchain.identity.siwe;
import onchain.identity.verify;
import onchain.encoding.json;

namespace {

namespace verify = onchain::identity::verify;

namespace core = onchain::core;

auto policy() -> verify::Policy
{
    return {
        core::Address::fromHex("0x0000000000000000000000000000000000000033").value(),
        "fixture_action"};
}

constexpr std::string_view success{
    R"({"token":"synthetic-token","action":"fixture_action","wallet":"0x0000000000000000000000000000000000000033"})"};

bool fails(std::uint16_t status, std::string_view body, verify::Error error)
{
    const auto result = verify::decodeResponse(status, body, policy());
    return !result && result.error() == verify::Failure{error};
}

namespace siwe = onchain::identity::siwe;

constexpr std::string_view prefix{
    "example.invalid wants you to sign in with your Ethereum account:\n"
    "0x0000000000000000000000000000000000000033\n\n\n"
    "URI: https://example.invalid/login\n"
    "Version: 1\n"
    "Chain ID: 84532\n"
    "Nonce: Fixture123\n"
    "Issued At: 2024-02-29T00:00:00Z\n"
    "Expiration Time: 2024-02-29T00:05:00Z"};

constexpr std::string_view resources{"\nResources:\n- urn:verify:provider:x"
                                     "\n- urn:verify:provider:x:verified:eq:true"
                                     "\n- urn:verify:provider:x:followers:gte:100"
                                     "\n- urn:verify:action:fixture_action"};

constexpr std::array traits{
    verify::Trait{"verified", verify::Operation::Equal, "true"},
    verify::Trait{"followers", verify::Operation::GreaterEqual, "100"}};

auto requestPolicy() -> verify::RequestPolicy
{
    namespace time = std::chrono;
    return {
        {policy().wallet,
         core::UInt256::fromDecimal("84532").value(),
         "example.invalid",
         "https://example.invalid/login",
         "Fixture123",
         time::sys_days{time::year{2024} / 2 / 29} + time::minutes{1},
         time::minutes{5}},
        verify::Provider::X,
        "fixture_action",
        traits};
}

int resourceChecks()
{
    const auto expected = requestPolicy();
    const auto input = std::string{prefix} + std::string{resources};
    const auto result = verify::validateRequest(input, expected);
    if (!result || result->text != input || result->account != expected.identity.account ||
        siwe::validate(input, expected.identity)) {
        return 11;
    }
    const auto reordered = std::string{prefix} + "\nResources:\n- urn:verify:action:fixture_action"
                                                 "\n- urn:verify:provider:x:followers:gte:100"
                                                 "\n- urn:verify:provider:x:verified:eq:true"
                                                 "\n- urn:verify:provider:x";
    if (!verify::validateRequest(reordered, expected)) {
        return 12;
    }
    for (const auto& extra :
         {"\n- urn:verify:provider:x",
          "\n- urn:verify:action:other",
          "\n- urn:verify:provider:coinbase",
          "\n- urn:unknown:resource",
          "\n- urn:verify:provider:x:followers:gte:1",
          "\n",
          "\r"}) {
        if (verify::validateRequest(input + extra, expected)) {
            return 13;
        }
    }
    for (const auto& replacement :
         {"followers:gte:1",
          "followers:gt:100",
          "followers:gte:0100",
          "followers:gte:1000",
          "followers:gte:100%20"}) {
        auto modified = input;
        const auto offset = modified.find("followers:gte:100");
        modified.replace(offset, std::string_view{"followers:gte:100"}.size(), replacement);
        if (verify::validateRequest(modified, expected)) {
            return 14;
        }
    }
    const auto missing = input.substr(0, input.rfind('\n'));
    if (verify::validateRequest(missing, expected) || verify::validateRequest(prefix, expected)) {
        return 15;
    }
    auto altered = input;
    altered.replace(altered.find("Fixture123"), 10, "Fixture124");
    const auto rejected = verify::validateRequest(altered, expected);
    return !rejected && rejected.error() == verify::RequestFailure{siwe::Error::NonceMismatch} ? 0
                                                                                               : 16;
}

int resourcePolicyChecks()
{
    auto expected = requestPolicy();
    const auto input = std::string{prefix} + std::string{resources};
    const auto invalid = [&] {
        const auto result = verify::validateRequest(input, expected);
        return !result &&
               result.error() == verify::RequestFailure{verify::RequestError::InvalidPolicy};
    };
    for (const auto trait :
         {verify::Trait{"verified", verify::Operation::Greater, "true"},
          verify::Trait{"followers", verify::Operation::Equal, "01"},
          verify::Trait{"followers", verify::Operation::Equal, "-1"},
          verify::Trait{"followers", verify::Operation::Equal, "1:2"},
          verify::Trait{"unknown", verify::Operation::Equal, "1"},
          verify::Trait{"verified_type", verify::Operation::Equal, "blue"}}) {
        const std::array list{trait};
        expected.traits = list;
        if (!invalid()) {
            return 17;
        }
    }
    const std::array duplicates{traits[0], traits[0]};
    expected.traits = duplicates;
    if (!invalid()) {
        return 18;
    }
    expected = requestPolicy();
    expected.action = "base_verify_token";
    if (!invalid()) {
        return 19;
    }
    expected = requestPolicy();
    expected.traits = {};
    const auto minimal =
        std::string{prefix} +
        "\nResources:\n- urn:verify:provider:x\n- urn:verify:action:fixture_action";
    if (!verify::validateRequest(minimal, expected) || verify::validateRequest(input, expected)) {
        return 20;
    }
    const auto oversized =
        verify::validateRequest(std::string(siwe::maximumMessageSize + 1, 'x'), expected);
    return !oversized &&
                   oversized.error() == verify::RequestFailure{verify::RequestError::SizeLimit}
               ? 0
               : 21;
}

int run(std::string_view scenario)
{
    if (scenario == "resources") {
        return resourceChecks();
    }
    if (scenario == "resource-policy") {
        return resourcePolicyChecks();
    }
    if (scenario == "reports") {
        const auto result = verify::decodeResponse(200, success, policy());
        if (!result || !std::holds_alternative<verify::TokenReport>(*result)) {
            return 1;
        }
        const auto& record = std::get<verify::TokenReport>(*result);
        if (record.wallet != policy().wallet || record.action != policy().action ||
            record.token != "synthetic-token") {
            return 2;
        }
        const auto absent =
            verify::decodeResponse(404, R"({"error":"verification_not_found"})", policy());
        const auto traits = verify::decodeResponse(
            400,
            R"({"code":9,"message":"verification_traits_not_satisfied","details":[]})",
            policy());
        const auto unauthorized =
            verify::decodeResponse(401, R"({"error":"unauthorized"})", policy());
        return absent && traits && unauthorized &&
                       std::get<verify::Rejection>(*absent) ==
                           verify::Rejection::VerificationNotFound &&
                       std::get<verify::Rejection>(*traits) ==
                           verify::Rejection::TraitsNotSatisfied &&
                       std::get<verify::Rejection>(*unauthorized) == verify::Rejection::Unauthorized
                   ? 0
                   : 3;
    }
    if (scenario == "correlation") {
        auto expected = policy();
        expected.action = "other";
        const auto action = verify::decodeResponse(200, success, expected);
        expected = policy();
        expected.wallet =
            core::Address::fromHex("0x0000000000000000000000000000000000000044").value();
        const auto wallet = verify::decodeResponse(200, success, expected);
        expected.action = "";
        const auto invalid = verify::decodeResponse(200, success, expected);
        return !action && action.error() == verify::Failure{verify::Error::ActionMismatch} &&
                       !wallet &&
                       wallet.error() == verify::Failure{verify::Error::WalletMismatch} &&
                       !invalid && invalid.error() == verify::Failure{verify::Error::InvalidPolicy}
                   ? 0
                   : 4;
    }
    if (scenario == "malformed") {
        for (
            const auto body :
            {"null",
             "[]",
             "{}",
             R"({"token":42})",
             R"({"token":"","action":"fixture_action","wallet":"0x0000000000000000000000000000000000000033"})",
             R"({"token":"a b","action":"fixture_action","wallet":"0x0000000000000000000000000000000000000033"})"}) {
            if (!fails(200, body, verify::Error::InvalidSchema)) {
                return 5;
            }
        }
        const auto duplicate =
            verify::decodeResponse(200, R"({"token":"a","token":"b"})", policy());
        if (duplicate ||
            duplicate.error() != verify::Failure{onchain::encoding::json::Error::DuplicateKey}) {
            return 6;
        }
        return fails(404, success, verify::Error::InvalidSchema) &&
                       fails(200, R"({"error":"unauthorized"})", verify::Error::InvalidSchema) &&
                       fails(
                           400,
                           R"({"code":9,"message":"verification_traits_not_satisfied","details":[1]})",
                           verify::Error::InvalidSchema) &&
                       fails(429, "{}", verify::Error::UnsupportedStatus) &&
                       fails(500, "{}", verify::Error::UnsupportedStatus)
                   ? 0
                   : 7;
    }
    if (scenario == "limits") {
        const auto body = std::string(verify::maximumResponseSize + 1, ' ');
        return fails(200, body, verify::Error::SizeLimit) ? 0 : 8;
    }
    return 9;
}

}

int main(int argc, char** argv)
{
    return argc == 2 ? run(argv[1]) : 10;
}
