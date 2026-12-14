module;

#include <algorithm>
#include <array>
#include <charconv>
#include <chrono>
#include <expected>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>

module onchain.identity.siwe;

import onchain.core;

namespace onchain::identity::siwe {

namespace {

bool lowerAlpha(char c) noexcept
{
    return c >= 'a' && c <= 'z';
}

bool digit(char c) noexcept
{
    return c >= '0' && c <= '9';
}

bool alphanumeric(char c) noexcept
{
    return lowerAlpha(c) || (c >= 'A' && c <= 'Z') || digit(c);
}

bool validDomain(std::string_view value)
{
    if (value.empty() || value.size() > 253 || value.back() == '.') {
        return false;
    }
    while (!value.empty()) {
        const auto dot = value.find('.');
        const auto label = value.substr(0, dot);
        if (label.empty() || label.size() > 63 || label.front() == '-' || label.back() == '-' ||
            !std::ranges::all_of(label, [](char c) {
                return lowerAlpha(c) || digit(c) || c == '-';
            })) {
            return false;
        }
        if (dot == std::string_view::npos) {
            break;
        }
        value.remove_prefix(dot + 1);
    }
    return true;
}

bool validUri(std::string_view value, std::string_view domain)
{
    if (value.size() > 2048 || !value.starts_with("https://")) {
        return false;
    }
    value.remove_prefix(8);
    if (!value.starts_with(domain)) {
        return false;
    }
    value.remove_prefix(domain.size());
    return value.starts_with('/') && std::ranges::all_of(value, [](char c) {
               return alphanumeric(c) || c == '/' || c == '-' || c == '_' || c == '.' || c == '~';
           });
}

bool validNonce(std::string_view value)
{
    return value.size() >= 8 && value.size() <= 128 && std::ranges::all_of(value, alphanumeric);
}

auto timestamp(std::string_view value)
    -> std::optional<std::chrono::sys_time<std::chrono::milliseconds>>
{
    // The admitted calendar ends in 9999. Require representations capable of
    // holding the entire positive Unix-epoch interval and its projection.
    static_assert(std::numeric_limits<std::chrono::milliseconds::rep>::digits >= 48);
    static_assert(std::numeric_limits<std::chrono::seconds::rep>::digits >= 38);

    if ((value.size() != 20 && value.size() != 24) || value[4] != '-' || value[7] != '-' ||
        value[10] != 'T' || value[13] != ':' || value[16] != ':' || value.back() != 'Z' ||
        (value.size() == 24 && value[19] != '.')) {
        return std::nullopt;
    }
    const auto number = [](std::string_view part) -> std::optional<int> {
        if (!std::ranges::all_of(part, digit)) {
            return std::nullopt;
        }
        int result{};
        const auto [end, error] = std::from_chars(part.data(), part.data() + part.size(), result);
        if (error != std::errc{} || end != part.data() + part.size()) {
            return std::nullopt;
        }
        return result;
    };
    const auto year = number(value.substr(0, 4));
    const auto month = number(value.substr(5, 2));
    const auto day = number(value.substr(8, 2));
    const auto hour = number(value.substr(11, 2));
    const auto minute = number(value.substr(14, 2));
    const auto second = number(value.substr(17, 2));
    const auto fraction = value.size() == 24 ? number(value.substr(20, 3)) : std::optional{0};
    if (!year || !month || !day || !hour || !minute || !second || !fraction || *year < 1970 ||
        *hour > 23 || *minute > 59 || *second > 59) {
        return std::nullopt;
    }
    namespace time = std::chrono;
    const time::year_month_day date{
        time::year{*year},
        time::month{static_cast<unsigned>(*month)},
        time::day{static_cast<unsigned>(*day)}};
    if (!date.ok()) {
        return std::nullopt;
    }
    return time::time_point_cast<time::milliseconds>(time::sys_days{date}) + time::hours{*hour} +
           time::minutes{*minute} + time::seconds{*second} + time::milliseconds{*fraction};
}

auto validateMessage(
    std::string_view input,
    const Policy& policy,
    std::optional<std::chrono::sys_time<std::chrono::milliseconds>> notBefore = std::nullopt)
    -> std::expected<Message, Error>
{
    if (input.size() > maximumMessageSize) {
        return std::unexpected{Error::SizeLimit};
    }
    constexpr core::Address zero{core::Address::Bytes{}};
    if (policy.account == zero ||
        (policy.chainId != *core::UInt256::fromDecimal("8453") &&
         policy.chainId != *core::UInt256::fromDecimal("84532")) ||
        !validDomain(policy.domain) || !validUri(policy.uri, policy.domain) ||
        !validNonce(policy.nonce) || policy.maximumLifetime <= std::chrono::seconds::zero() ||
        policy.maximumLifetime > std::chrono::hours{24}) {
        return std::unexpected{Error::InvalidPolicy};
    }
    std::array<std::string_view, 10> lines{};
    auto remaining = input;
    for (std::size_t index{}; index < lines.size(); ++index) {
        const auto end = remaining.find('\n');
        if (index == lines.size() - 1) {
            if (end != std::string_view::npos) {
                return std::unexpected{Error::InvalidFormat};
            }
            lines[index] = remaining;
        } else {
            if (end == std::string_view::npos) {
                return std::unexpected{Error::InvalidFormat};
            }
            lines[index] = remaining.substr(0, end);
            remaining.remove_prefix(end + 1);
        }
    }
    constexpr std::string_view suffix{" wants you to sign in with your Ethereum account:"};
    if (!lines[0].ends_with(suffix) || !lines[2].empty() || !lines[4].starts_with("URI: ") ||
        lines[5] != "Version: 1" || !lines[6].starts_with("Chain ID: ") ||
        !lines[7].starts_with("Nonce: ") || !lines[8].starts_with("Issued At: ") ||
        !lines[9].starts_with("Expiration Time: ")) {
        return std::unexpected{Error::InvalidFormat};
    }
    auto origin = lines[0].substr(0, lines[0].size() - suffix.size());
    if (origin.starts_with("https://")) {
        origin.remove_prefix(8);
    }
    if (origin != policy.domain) {
        return std::unexpected{Error::OriginMismatch};
    }
    const auto account = core::Address::fromHex(lines[1]);
    if (!account || *account != policy.account) {
        return std::unexpected{Error::AccountMismatch};
    }
    // The first profile accepts no statement: three LF bytes follow the account.
    if (!lines[3].empty()) {
        return std::unexpected{Error::StatementMismatch};
    }
    if (lines[4].substr(5) != policy.uri) {
        return std::unexpected{Error::UriMismatch};
    }
    const auto chain = core::UInt256::fromDecimal(lines[6].substr(10));
    if (!chain || *chain != policy.chainId) {
        return std::unexpected{Error::ChainMismatch};
    }
    if (lines[7].substr(7) != policy.nonce) {
        return std::unexpected{Error::NonceMismatch};
    }
    const auto issued = timestamp(lines[8].substr(11));
    const auto expires = timestamp(lines[9].substr(17));
    if (!issued || !expires || *expires <= *issued) {
        return std::unexpected{Error::InvalidTime};
    }
    namespace time = std::chrono;
    // Parse and compare the bounded wire times exactly before projecting to the
    // existing whole-second clock/store contract. Never widen the validity window.
    const auto effectiveIssued = time::ceil<time::seconds>(*issued);
    const auto effectiveExpires = time::floor<time::seconds>(*expires);
    if (effectiveIssued >= effectiveExpires || policy.now < effectiveIssued ||
        policy.now >= effectiveExpires || *expires - *issued > policy.maximumLifetime ||
        (notBefore && (*notBefore < *issued || *notBefore >= *expires ||
                       policy.now < time::ceil<time::seconds>(*notBefore)))) {
        return std::unexpected{Error::OutsideWindow};
    }
    return Message{*account, *chain, effectiveIssued, effectiveExpires, std::string{input}};
}

}

auto validate(std::string_view input, const Policy& policy) -> std::expected<Message, Error>
{
    return validateMessage(input, policy);
}

auto validateExtended(std::string_view input, const ExtendedPolicy& policy)
    -> std::expected<Message, Error>
{
    if (input.size() > maximumMessageSize) {
        return std::unexpected{Error::SizeLimit};
    }
    constexpr std::string_view punctuation{"-._~:/?#[]@!$&'()*+,;="};
    const auto textCharacter = [&](char c) {
        return alphanumeric(c) || c == ' ' || punctuation.find(c) != std::string_view::npos;
    };
    const auto requestCharacter = [](char c) {
        constexpr std::string_view allowed{"-._~!$&'()*+,;=:@"};
        return alphanumeric(c) || allowed.find(c) != std::string_view::npos;
    };
    if (policy.statement.size() > 512 || !std::ranges::all_of(policy.statement, textCharacter) ||
        (policy.requestId && (policy.requestId->empty() || policy.requestId->size() > 128 ||
                              !std::ranges::all_of(*policy.requestId, requestCharacter))) ||
        policy.resources.size() > 16) {
        return std::unexpected{Error::InvalidPolicy};
    }
    std::optional<std::chrono::sys_time<std::chrono::milliseconds>> notBefore;
    if (policy.notBefore) {
        notBefore = timestamp(*policy.notBefore);
        if (!notBefore) {
            return std::unexpected{Error::InvalidPolicy};
        }
    }
    std::string suffix;
    if (policy.notBefore) {
        suffix += "\nNot Before: ";
        suffix += *policy.notBefore;
    }
    if (policy.requestId) {
        suffix += "\nRequest ID: ";
        suffix += *policy.requestId;
    }
    if (!policy.resources.empty()) {
        suffix += "\nResources:";
        for (std::size_t i{}; i < policy.resources.size(); ++i) {
            const auto resource = policy.resources[i];
            if (!resource.starts_with("https://") || resource.size() > 2048) {
                return std::unexpected{Error::InvalidPolicy};
            }
            const auto host = resource.substr(8, resource.substr(8).find('/'));
            if (!validDomain(host) || !validUri(resource, host) ||
                std::ranges::find(policy.resources.first(i), resource) !=
                    policy.resources.first(i).end()) {
                return std::unexpected{Error::InvalidPolicy};
            }
            if (suffix.size() + 3 + resource.size() > maximumMessageSize) {
                return std::unexpected{Error::InvalidPolicy};
            }
            suffix += "\n- ";
            suffix += resource;
        }
    }
    if (!input.ends_with(suffix)) {
        return std::unexpected{Error::OptionalFieldMismatch};
    }
    auto prefix = input.substr(0, input.size() - suffix.size());
    std::string base;
    if (!policy.statement.empty()) {
        const auto first = prefix.find('\n');
        const auto second =
            first == std::string_view::npos ? std::string_view::npos : prefix.find('\n', first + 1);
        if (second == std::string_view::npos) {
            return std::unexpected{Error::InvalidFormat};
        }
        const auto tail = prefix.substr(second + 1);
        std::string statement{"\n"};
        statement += policy.statement;
        statement += '\n';
        if (!tail.starts_with(statement)) {
            return std::unexpected{Error::StatementMismatch};
        }
        base = prefix.substr(0, second + 1);
        base += '\n';
        base += tail.substr(statement.size());
        prefix = base;
    }
    auto result = validateMessage(prefix, policy.identity, notBefore);
    if (!result) {
        return std::unexpected{result.error()};
    }
    result->text = input;
    return result;
}

}
