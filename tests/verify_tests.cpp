#include <cstdint>
#include <expected>
#include <string>
#include <string_view>
#include <variant>

import onchain.core;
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

int run(std::string_view scenario)
{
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
