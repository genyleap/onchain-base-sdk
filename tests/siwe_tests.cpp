#include <array>
#include <chrono>
#include <expected>
#include <string>
#include <string_view>

import onchain.core;
import onchain.identity.siwe;

namespace {

namespace core = onchain::core;

namespace siwe = onchain::identity::siwe;

namespace time = std::chrono;

constexpr std::string_view fixture{
    "example.invalid wants you to sign in with your Ethereum account:\n"
    "0x0000000000000000000000000000000000000033\n\n\n"
    "URI: https://example.invalid/login\n"
    "Version: 1\n"
    "Chain ID: 84532\n"
    "Nonce: Fixture123\n"
    "Issued At: 2024-02-29T00:00:00Z\n"
    "Expiration Time: 2024-02-29T00:05:00Z"};

auto policy() -> siwe::Policy
{
    return {
        .account = *core::Address::fromHex("0x0000000000000000000000000000000000000033"),
        .chainId = *core::UInt256::fromDecimal("84532"),
        .domain = "example.invalid",
        .uri = "https://example.invalid/login",
        .nonce = "Fixture123",
        .now = time::sys_days{time::year{2024} / 2 / 29} + time::minutes{1},
        .maximumLifetime = time::minutes{5}};
}

auto changed(std::string_view before, std::string_view after) -> std::string
{
    std::string result{fixture};
    const auto position = result.find(before);
    if (position != std::string::npos) {
        result.replace(position, before.size(), after);
    }
    return result;
}

bool rejects(std::string_view input, siwe::Error error, const siwe::Policy& expected)
{
    const auto result = siwe::validate(input, expected);
    return !result && result.error() == error;
}

int run(std::string_view scenario)
{
    auto expected = policy();
    if (scenario == "extended") {
        constexpr std::array<std::string_view, 2> resources{
            "https://example.invalid/terms", "https://other.invalid/profile"};
        siwe::ExtendedPolicy extended{
            expected,
            "Accept terms: https://example.invalid/terms",
            "2024-02-29T00:00:30Z",
            "request-1",
            resources};
        auto message =
            changed("\n\n\nURI", "\n\nAccept terms: https://example.invalid/terms\n\nURI");
        message += "\nNot Before: 2024-02-29T00:00:30Z\nRequest ID: request-1"
                   "\nResources:\n- https://example.invalid/terms\n- https://other.invalid/profile";
        const auto original = message;
        const auto accepted = siwe::validateExtended(message, extended);
        message.clear();
        if (!accepted || accepted->text != original || accepted->account != expected.account ||
            siwe::validate(original, expected)) {
            return 11;
        }
        const auto rejectsExtended = [&](std::string_view text, siwe::Error error) {
            const auto result = siwe::validateExtended(text, extended);
            return !result && result.error() == error;
        };
        if (!rejectsExtended(original + "\n", siwe::Error::OptionalFieldMismatch) ||
            !rejectsExtended(fixture, siwe::Error::OptionalFieldMismatch)) {
            return 12;
        }
        extended.identity.now -= time::seconds{31};
        if (!rejectsExtended(original, siwe::Error::OutsideWindow)) {
            return 13;
        }
        extended.identity = expected;
        extended.statement = "Other statement";
        if (!rejectsExtended(original, siwe::Error::StatementMismatch)) {
            return 14;
        }
        extended.statement = "Accept terms: https://example.invalid/terms";
        extended.requestId = "other";
        if (!rejectsExtended(original, siwe::Error::OptionalFieldMismatch)) {
            return 15;
        }
        extended.requestId = "request-1";
        const std::array duplicate{resources[0], resources[0]};
        extended.resources = duplicate;
        if (!rejectsExtended(original, siwe::Error::InvalidPolicy)) {
            return 16;
        }
        const std::array reverse{resources[1], resources[0]};
        extended.resources = reverse;
        if (!rejectsExtended(original, siwe::Error::OptionalFieldMismatch)) {
            return 17;
        }
        const std::array<std::string_view, 1> invalid{
            "https://example.invalid@other.invalid/terms"};
        extended.resources = invalid;
        if (!rejectsExtended(original, siwe::Error::InvalidPolicy)) {
            return 18;
        }
        extended.resources = resources;
        extended.statement = "line\nbreak";
        if (!rejectsExtended(original, siwe::Error::InvalidPolicy)) {
            return 19;
        }
        return siwe::validateExtended(fixture, {expected}) ? 0 : 20;
    }
    if (scenario == "profile") {
        auto input = std::string{fixture};
        const auto result = siwe::validate(input, expected);
        input.clear();
        if (!result || result->text != fixture || result->account != expected.account ||
            result->chainId != expected.chainId ||
            result->expiresAt - result->issuedAt != time::minutes{5}) {
            return 1;
        }
        const auto explicitScheme = siwe::validate("https://" + std::string{fixture}, expected);
        expected.chainId = *core::UInt256::fromDecimal("8453");
        return explicitScheme && siwe::validate(changed("84532", "8453"), expected) ? 0 : 2;
    }
    if (scenario == "identity") {
        using siwe::Error;
        if (!rejects(
                changed("example.invalid wants", "other.invalid wants"),
                Error::OriginMismatch,
                expected) ||
            !rejects("http://" + std::string{fixture}, Error::OriginMismatch, expected) ||
            !rejects(changed("0000000033", "0000000034"), Error::AccountMismatch, expected) ||
            !rejects(changed("84532", "8453"), Error::ChainMismatch, expected) ||
            !rejects(changed("84532", "084532"), Error::ChainMismatch, expected) ||
            !rejects(changed("/login", "/other"), Error::UriMismatch, expected) ||
            !rejects(changed("Fixture123", "Fixture124"), Error::NonceMismatch, expected)) {
            return 3;
        }
        expected.uri = "https://example.invalid.evil.invalid/login";
        return rejects(fixture, Error::InvalidPolicy, expected) ? 0 : 4;
    }
    if (scenario == "time") {
        using siwe::Error;
        if (!rejects(
                changed("2024-02-29T00:00", "2023-02-29T00:00"), Error::InvalidTime, expected) ||
            !rejects(changed("00:00:00Z", "00:00:60Z"), Error::InvalidTime, expected) ||
            !rejects(changed("00:05:00Z", "00:00:00Z"), Error::InvalidTime, expected) ||
            !rejects(changed("00:05:00Z", "00:05:01Z"), Error::OutsideWindow, expected)) {
            return 5;
        }
        const auto fractional = [](std::string_view issued, std::string_view expires) {
            auto input = changed("00:00:00Z", issued);
            input.replace(input.find("00:05:00Z"), std::string_view{"00:05:00Z"}.size(), expires);
            return input;
        };
        const auto input = fractional("00:00:00.123Z", "00:05:00.123Z");
        const auto accepted = siwe::validate(input, expected);
        const auto start = expected.now - time::minutes{1};
        if (!accepted || accepted->text != input ||
            accepted->issuedAt != start + time::seconds{1} ||
            accepted->expiresAt != start + time::minutes{5} ||
            !rejects(
                fractional("00:00:00.123Z", "00:05:00.124Z"), Error::OutsideWindow, expected) ||
            !rejects(
                fractional("00:00:00.001Z", "00:00:01.999Z"), Error::OutsideWindow, expected) ||
            !rejects(fractional("00:00:00.999Z", "00:00:00.001Z"), Error::InvalidTime, expected)) {
            return 21;
        }
        for (const auto invalid :
             {"00:00:00.Z",
              "00:00:00.1Z",
              "00:00:00.0000Z",
              "00:00:00.0a0Z",
              "00:00:00.000z",
              "00:00:00+00:00"}) {
            if (!rejects(fractional(invalid, "00:05:00.123Z"), Error::InvalidTime, expected)) {
                return 22;
            }
        }
        auto edge = expected;
        edge.now = start;
        if (!rejects(input, Error::OutsideWindow, edge) ||
            !siwe::validate(fractional("00:00:00.000Z", "00:05:00.000Z"), edge)) {
            return 23;
        }
        edge.now = start + time::seconds{1};
        if (!siwe::validate(input, edge)) {
            return 24;
        }
        edge.now = start + time::minutes{5};
        if (!rejects(input, Error::OutsideWindow, edge)) {
            return 25;
        }
        for (auto extreme : {time::sys_seconds::min(), time::sys_seconds::max()}) {
            edge.now = extreme;
            if (!rejects(input, Error::OutsideWindow, edge)) {
                return 26;
            }
        }
        siwe::ExtendedPolicy extended{expected, {}, "2024-02-29T00:00:59.999Z"};
        const auto withNotBefore = input + "\nNot Before: " + std::string{*extended.notBefore};
        const auto extendedAccepted = siwe::validateExtended(withNotBefore, extended);
        if (!extendedAccepted || extendedAccepted->text != withNotBefore) {
            return 27;
        }
        extended.identity.now -= time::seconds{1};
        if (const auto rejected = siwe::validateExtended(withNotBefore, extended);
            rejected || rejected.error() != Error::OutsideWindow) {
            return 28;
        }
        extended.identity = expected;
        extended.notBefore = "2024-02-29T00:00:00.122Z";
        if (const auto rejected = siwe::validateExtended(
                input + "\nNot Before: " + std::string{*extended.notBefore}, extended);
            rejected || rejected.error() != Error::OutsideWindow) {
            return 29;
        }
        expected.now -= time::minutes{1};
        if (!siwe::validate(fixture, expected)) {
            return 6;
        }
        expected.now += time::minutes{5};
        return rejects(fixture, Error::OutsideWindow, expected) ? 0 : 7;
    }
    if (scenario == "malformed") {
        using siwe::Error;
        if (!rejects(std::string(siwe::maximumMessageSize + 1, 'x'), Error::SizeLimit, expected) ||
            !rejects(changed("Version: 1", "Version: 2"), Error::InvalidFormat, expected) ||
            !rejects(
                changed("\n\n\nURI", "\n\nStatement\n\nURI"), Error::InvalidFormat, expected) ||
            !rejects(std::string{fixture} + "\nResources:", Error::InvalidFormat, expected) ||
            !rejects(std::string{fixture} + "\n", Error::InvalidFormat, expected) ||
            !rejects(changed("Version: 1", "Version: 1\r"), Error::InvalidFormat, expected)) {
            return 8;
        }
        expected.nonce = "short";
        return rejects(fixture, Error::InvalidPolicy, expected) ? 0 : 9;
    }
    return 10;
}

}

int main(int argc, char** argv)
{
    return argc == 2 ? run(argv[1]) : 2;
}
