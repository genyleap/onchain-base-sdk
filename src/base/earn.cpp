module;

#include <algorithm>
#include <array>
#include <charconv>
#include <chrono>
#include <format>
#include <type_traits>
#include <utility>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

module onchain.base.earn;

import onchain.core;
import onchain.encoding.json;
import onchain.encoding.abi;
import onchain.evm.contract;
import onchain.evm.contract.erc20;
import onchain.base.finality;

namespace onchain::base::earn {

namespace {

namespace json = encoding::json;

auto fieldOf(const json::Node& object, std::string_view key, json::Kind kind) -> const json::Node*
{
    const auto* value = json::field(object, key);
    return value && value->kind == kind ? value : nullptr;
}

bool printable(std::string_view value, std::size_t maximum)
{
    return !value.empty() && value.size() <= maximum && std::ranges::all_of(value, [](char c) {
        return c >= ' ' && c <= '~';
    });
}

/** @brief Validate a decoded JSON string, not arbitrary UTF-8 bytes. */
bool diagnosticMessage(std::string_view value)
{
    if (value.empty() || value.size() > 2048 || !std::ranges::all_of(value, [](unsigned char c) {
            return c >= 0x20 && c != 0x7f;
        })) {
        return false;
    }
    // Reject C1 control characters and Unicode line/paragraph separators.
    for (std::size_t i{}; i + 1 < value.size(); ++i) {
        const auto lead = static_cast<unsigned char>(value[i]);
        const auto next = static_cast<unsigned char>(value[i + 1]);
        if (lead == 0xc2 && next >= 0x80 && next <= 0x9f) {
            return false;
        }
    }
    return !value.contains("\xe2\x80\xa8") && !value.contains("\xe2\x80\xa9");
}

bool validId(std::string_view id)
{
    if (id.size() != 36) {
        return false;
    }
    for (std::size_t i{}; i < id.size(); ++i) {
        const auto c = id[i];
        if (i == 8 || i == 13 || i == 18 || i == 23) {
            if (c != '-') {
                return false;
            }
        } else if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) {
            return false;
        }
    }
    return true;
}

auto addressOf(const json::Node& object, std::string_view key) -> std::optional<core::Address>
{
    const auto* value = fieldOf(object, key, json::Kind::String);
    if (!value) {
        return {};
    }
    const auto address = core::Address::fromHex(value->text);
    if (!address || *address == core::Address{core::Address::Bytes{}}) {
        return {};
    }
    return *address;
}

auto tokenOf(const json::Node& object, std::string_view key) -> std::optional<Token>
{
    const auto* node = fieldOf(object, key, json::Kind::Object);
    if (!node) {
        return {};
    }
    const auto address = addressOf(*node, "address");
    const auto* symbol = fieldOf(*node, "symbol", json::Kind::String);
    const auto* decimals = fieldOf(*node, "decimals", json::Kind::Number);
    if (!address || !symbol || !printable(symbol->text, 32) || !decimals) {
        return {};
    }
    unsigned count{};
    const auto* end = decimals->text.data() + decimals->text.size();
    const auto result = std::from_chars(decimals->text.data(), end, count);
    if (result.ec != std::errc{} || result.ptr != end || count > 255) {
        return {};
    }
    return Token{*address, symbol->text, static_cast<std::uint8_t>(count)};
}

bool optionalFlag(const json::Node& object, std::string_view key, std::optional<bool>& result)
{
    const auto* value = json::field(object, key);
    if (!value) {
        return true;
    }
    if (value->kind != json::Kind::Bool || (value->text != "true" && value->text != "false")) {
        return false;
    }
    result = value->text == "true";
    return true;
}

auto vaultOf(const json::Node& node) -> std::expected<Vault, Error>
{
    const auto* id = fieldOf(node, "vaultId", json::Kind::String);
    const auto* name = fieldOf(node, "name", json::Kind::String);
    const auto* network = fieldOf(node, "network", json::Kind::String);
    const auto* provider = fieldOf(node, "provider", json::Kind::String);
    const auto* mode = fieldOf(node, "withdrawalMode", json::Kind::String);
    const auto address = addressOf(node, "vaultAddress");
    const auto asset = tokenOf(node, "asset");
    const auto share = tokenOf(node, "share");
    if (!id || !validId(id->text) || !name || !printable(name->text, 128) || !network ||
        !provider || !mode || !address || !asset || !share) {
        return std::unexpected{Error::InvalidSchema};
    }
    if (network->text != "base") {
        return std::unexpected{Error::InvalidNetwork};
    }
    if (provider->text != "morpho" && provider->text != "upshift") {
        return std::unexpected{Error::UnsupportedProvider};
    }
    const bool morpho = provider->text == "morpho";
    if (mode->text != (morpho ? "synchronous" : "queued") ||
        (morpho && *address != share->address) || asset->address == share->address) {
        return std::unexpected{Error::InconsistentVault};
    }
    Vault result{
        id->text,
        name->text,
        morpho ? Provider::Morpho : Provider::Upshift,
        morpho ? WithdrawalMode::Synchronous : WithdrawalMode::Queued,
        *address,
        *asset,
        *share,
        {},
        {},
        {}};
    if (!optionalFlag(node, "depositsPaused", result.depositsPaused) ||
        !optionalFlag(node, "withdrawalsPaused", result.withdrawalsPaused)) {
        return std::unexpected{Error::InvalidSchema};
    }
    if (const auto* lag = json::field(node, "redemptionLagSeconds")) {
        if (lag->kind != json::Kind::String) {
            return std::unexpected{Error::InvalidSchema};
        }
        const auto number = core::UInt256::fromDecimal(lag->text);
        if (!number) {
            return std::unexpected{Error::InvalidSchema};
        }
        result.redemptionLagSeconds = *number;
    }
    return result;
}

bool optionalAmount(
    const json::Node& node,
    std::string_view key,
    std::optional<core::UInt256>& result)
{
    const auto* value = json::field(node, key);
    if (!value) {
        return true;
    }
    if (value->kind != json::Kind::String) {
        return false;
    }
    const auto number = core::UInt256::fromDecimal(value->text);
    if (!number) {
        return false;
    }
    result = *number;
    return true;
}

constexpr std::uint64_t maximumUnixSeconds{253402300799};

auto utcTimestamp(std::string_view text) -> std::optional<std::int64_t>
{
    if (text.size() != 20 || text[4] != '-' || text[7] != '-' || text[10] != 'T' ||
        text[13] != ':' || text[16] != ':' || text[19] != 'Z') {
        return std::nullopt;
    }
    const auto read = [&](std::size_t offset, std::size_t size) -> int {
        int number{};
        for (const auto digit : text.substr(offset, size)) {
            if (digit < '0' || digit > '9') {
                return -1;
            }
            number = number * 10 + digit - '0';
        }
        return number;
    };
    const auto year = read(0, 4);
    const auto month = read(5, 2);
    const auto day = read(8, 2);
    const auto hour = read(11, 2);
    const auto minute = read(14, 2);
    const auto second = read(17, 2);
    if (year < 1 || month < 1 || month > 12 || day < 1 || day > 31 || hour < 0 || hour > 23 ||
        minute < 0 || minute > 59 || second < 0 || second > 59) {
        return std::nullopt;
    }
    namespace time = std::chrono;
    const time::year_month_day date{
        time::year{year},
        time::month{static_cast<unsigned>(month)},
        time::day{static_cast<unsigned>(day)}};
    if (!date.ok()) {
        return std::nullopt;
    }
    // The four-digit year bounds the signed day count and all arithmetic.
    const auto days = static_cast<std::int64_t>(time::sys_days{date}.time_since_epoch().count());
    return days * 86400 + hour * 3600 + minute * 60 + second;
}

bool utcSecond(std::string_view text)
{
    return utcTimestamp(text).has_value();
}

bool optionalTime(const json::Node& node, std::string_view key, std::optional<std::string>& result)
{
    const auto* value = json::field(node, key);
    if (!value) {
        return true;
    }
    if (value->kind != json::Kind::String || !utcSecond(value->text)) {
        return false;
    }
    result = value->text;
    return true;
}

bool decimalUsd(std::string_view text)
{
    if (text.empty() || text.size() > 79) {
        return false;
    }
    const auto dot = text.find('.');
    const auto whole = text.substr(0, dot);
    if (whole.empty() || (whole.size() > 1 && whole.front() == '0')) {
        return false;
    }
    const auto digits = [](std::string_view value) {
        return !value.empty() && std::ranges::all_of(value, [](char digit) {
            return digit >= '0' && digit <= '9';
        });
    };
    return digits(whole) && (dot == std::string_view::npos || digits(text.substr(dot + 1)));
}

auto bps(const json::Node& node, std::string_view key) -> std::optional<std::int32_t>
{
    const auto* value = fieldOf(node, key, json::Kind::Number);
    if (!value || value->text == "-0") {
        return {};
    }
    std::int32_t result{};
    const auto* end = value->text.data() + value->text.size();
    const auto parsed = std::from_chars(value->text.data(), end, result);
    if (parsed.ec != std::errc{} || parsed.ptr != end) {
        return {};
    }
    return result;
}

bool optionalWindow(const json::Node& node, std::string_view key, std::optional<ApyWindow>& result)
{
    const auto* value = json::field(node, key);
    if (!value) {
        return true;
    }
    const auto total = bps(*value, "totalBps");
    const auto base = bps(*value, "baseBps");
    const auto reward = bps(*value, "rewardBps");
    if (value->kind != json::Kind::Object || !total || !base || !reward ||
        static_cast<std::int64_t>(*base) + *reward != *total) {
        return false;
    }
    result = ApyWindow{*total, *base, *reward};
    return true;
}

bool optionalMetrics(const json::Node& node, std::optional<Metrics>& result)
{
    const auto* value = json::field(node, "metrics");
    if (!value) {
        return true;
    }
    if (value->kind != json::Kind::Object) {
        return false;
    }
    Metrics metrics{};
    if (const auto* apy = json::field(*value, "apy")) {
        Apy windows{};
        if (apy->kind != json::Kind::Object || !optionalWindow(*apy, "oneHour", windows.oneHour) ||
            !optionalWindow(*apy, "oneDay", windows.oneDay) ||
            !optionalWindow(*apy, "sevenDay", windows.sevenDay) ||
            !optionalWindow(*apy, "thirtyDay", windows.thirtyDay) ||
            !optionalTime(*apy, "updatedAt", windows.updatedAt)) {
            return false;
        }
        metrics.apy = std::move(windows);
    }
    if (const auto* usd = json::field(*value, "tvlUsd")) {
        if (usd->kind != json::Kind::String || !decimalUsd(usd->text)) {
            return false;
        }
        metrics.tvlUsd = usd->text;
    }
    if (!optionalAmount(*value, "tvlUnderlying", metrics.tvlUnderlying) ||
        !optionalTime(*value, "tvlUpdatedAt", metrics.tvlUpdatedAt)) {
        return false;
    }
    result = std::move(metrics);
    return true;
}

bool validVaultPolicy(const VaultPolicy& vault)
{
    constexpr core::Address zero{core::Address::Bytes{}};
    return validId(vault.id) && vault.vault != zero && vault.asset != zero && vault.share != zero &&
           vault.asset != vault.share &&
           (vault.provider == Provider::Upshift ||
            (vault.provider == Provider::Morpho && vault.vault == vault.share));
}

template <typename Read>
bool sameRead(const Read& observed, const Read& expected)
{
    return observed.method == expected.method && observed.block == expected.block &&
           observed.call.target.chainId == expected.call.target.chainId &&
           observed.call.target.address == expected.call.target.address &&
           observed.call.calldata == expected.call.calldata;
}

template <typename T>
auto compareValue(const std::optional<T>& value, const T& chain) -> ValueComparison
{
    return !value            ? ValueComparison::Unavailable
           : *value == chain ? ValueComparison::Equal
                             : ValueComparison::Different;
}

bool validPolicy(const core::Address& wallet, const VaultPolicy& vault)
{
    return wallet != core::Address{core::Address::Bytes{}} && validVaultPolicy(vault);
}

auto identity(const json::Node& node, const core::Address& wallet, std::string_view id)
    -> std::expected<void, Error>
{
    const auto address = addressOf(node, "address");
    const auto* vault = fieldOf(node, "vaultId", json::Kind::String);
    const auto* network = fieldOf(node, "network", json::Kind::String);
    if (!address || !vault || !validId(vault->text) || !network) {
        return std::unexpected{Error::InvalidSchema};
    }
    if (network->text != "base") {
        return std::unexpected{Error::InvalidNetwork};
    }
    if (*address != wallet) {
        return std::unexpected{Error::WalletMismatch};
    }
    if (vault->text != id) {
        return std::unexpected{Error::VaultMismatch};
    }
    return {};
}

auto amountOf(const json::Node& node, bool signedAmount) -> std::optional<Amount>
{
    const auto token = tokenOf(node, "token");
    const auto* value = fieldOf(node, "amount", json::Kind::String);
    if (!token || !value) {
        return {};
    }
    auto text = std::string_view{value->text};
    const bool negative = text.starts_with('-');
    if (negative) {
        text.remove_prefix(1);
    }
    const auto magnitude = core::UInt256::fromDecimal(text);
    if (!magnitude || (negative && (!signedAmount || *magnitude == core::UInt256{}))) {
        return {};
    }
    Amount result{*token, negative, *magnitude, {}};
    if (const auto* usd = json::field(node, "amountUsd")) {
        auto decimal = std::string_view{usd->text};
        const bool minus = decimal.starts_with('-');
        if (minus) {
            decimal.remove_prefix(1);
        }
        if (usd->kind != json::Kind::String || (minus && !signedAmount) || !decimalUsd(decimal)) {
            return {};
        }
        result.usd = usd->text;
    }
    return result;
}

bool optionalRewards(const json::Node& node, std::optional<std::vector<Amount>>& result)
{
    const auto* value = json::field(node, "claimableRewards");
    if (!value) {
        return true;
    }
    if (value->kind != json::Kind::Array || value->children.size() > 128) {
        return false;
    }
    result.emplace();
    for (const auto& entry : value->children) {
        const auto amount = amountOf(entry, false);
        if (!amount) {
            return false;
        }
        result->push_back(*amount);
    }
    return true;
}

bool assetAmount(
    const json::Node& node,
    std::string_view key,
    const VaultPolicy& vault,
    bool signedAmount,
    std::optional<Amount>& result)
{
    const auto* value = json::field(node, key);
    if (!value) {
        return true;
    }
    auto amount = amountOf(*value, signedAmount);
    if (!amount || amount->token.address != vault.asset ||
        amount->token.decimals != vault.assetDecimals) {
        return false;
    }
    result = std::move(*amount);
    return true;
}

auto positionOf(const json::Node& node, const core::Address& wallet, const VaultPolicy& vault)
    -> std::expected<Position, Error>
{
    if (const auto checked = identity(node, wallet, vault.id); !checked) {
        return std::unexpected{checked.error()};
    }
    const auto asset = tokenOf(node, "asset");
    const auto share = tokenOf(node, "share");
    if (!asset || !share) {
        return std::unexpected{Error::InvalidSchema};
    }
    if (asset->address != vault.asset || share->address != vault.share ||
        asset->decimals != vault.assetDecimals || share->decimals != vault.shareDecimals) {
        return std::unexpected{Error::VaultMismatch};
    }
    std::optional<core::UInt256> shares, assets, net;
    if (!optionalAmount(node, "shares", shares) || !shares ||
        !optionalAmount(node, "assets", assets) || !assets ||
        !optionalAmount(node, "assetsAfterFee", net)) {
        return std::unexpected{Error::InvalidSchema};
    }
    if (net && (vault.provider != Provider::Upshift || !assets->checkedSubtract(*net))) {
        return std::unexpected{Error::InconsistentVault};
    }
    Position result{std::string{vault.id}, wallet, *asset, *share, *shares, *assets, net, {}, {}};
    if (!optionalFlag(node, "rewardsAvailable", result.rewardsAvailable) ||
        !optionalRewards(node, result.claimableRewards)) {
        return std::unexpected{Error::InvalidSchema};
    }
    if (result.rewardsAvailable && *result.rewardsAvailable) {
        if (vault.provider != Provider::Morpho) {
            return std::unexpected{Error::InconsistentVault};
        }
        if (!result.claimableRewards) {
            result.claimableRewards.emplace();
        }
    } else if (result.claimableRewards && !result.claimableRewards->empty()) {
        return std::unexpected{Error::InconsistentVault};
    } else {
        result.claimableRewards.reset();
    }
    return result;
}

auto response(std::uint16_t status, std::string_view body) -> std::expected<json::Node, Failure>
{
    if (status != 200) {
        return std::unexpected{Failure{Error::UnsupportedStatus}};
    }
    if (body.size() > maximumCatalogSize) {
        return std::unexpected{Failure{Error::SizeLimit}};
    }
    auto root = json::parse(body);
    if (!root) {
        return std::unexpected{Failure{root.error()}};
    }
    return std::move(*root);
}

auto periodName(Period period) -> std::string_view
{
    switch (period) {
    case Period::Lifetime:
        return "lifetime";
    case Period::SevenDays:
        return "7d";
    case Period::ThirtyDays:
        return "30d";
    case Period::Custom:
        return "custom";
    }
    return {};
}

}

auto decodeServiceError(std::uint16_t status, std::string_view body)
    -> std::expected<ServiceError, Failure>
{
    const auto code = static_cast<ServiceErrorStatus>(status);
    switch (code) {
    case ServiceErrorStatus::InvalidRequest:
    case ServiceErrorStatus::Forbidden:
    case ServiceErrorStatus::NotFound:
    case ServiceErrorStatus::MethodNotAllowed:
    case ServiceErrorStatus::PreconditionFailed:
    case ServiceErrorStatus::RateLimited:
    case ServiceErrorStatus::InternalError:
    case ServiceErrorStatus::Unavailable:
        break;
    default:
        return std::unexpected{Failure{Error::UnsupportedStatus}};
    }
    if (body.size() > 16 * 1024) {
        return std::unexpected{Failure{Error::SizeLimit}};
    }
    const auto root = json::parse(body);
    if (!root) {
        return std::unexpected{Failure{root.error()}};
    }
    const auto* type = fieldOf(*root, "errorType", json::Kind::String);
    const auto* message = fieldOf(*root, "errorMessage", json::Kind::String);
    const auto* correlation = fieldOf(*root, "correlationId", json::Kind::String);
    if (!type || !message || !correlation || !printable(type->text, 128) ||
        !diagnosticMessage(message->text) || !printable(correlation->text, 128)) {
        return std::unexpected{Failure{Error::InvalidSchema}};
    }
    return ServiceError{code, type->text, message->text, correlation->text};
}

auto decodePosition(
    std::uint16_t status,
    std::string_view body,
    const core::Address& wallet,
    const VaultPolicy& vault) -> std::expected<Position, Failure>
{
    if (!validPolicy(wallet, vault)) {
        return std::unexpected{Failure{Error::InvalidPolicy}};
    }
    const auto root = response(status, body);
    if (!root) {
        return std::unexpected{root.error()};
    }
    auto result = positionOf(*root, wallet, vault);
    if (!result) {
        return std::unexpected{Failure{result.error()}};
    }
    return std::move(*result);
}

auto decodePositions(
    std::uint16_t status,
    std::string_view body,
    const core::Address& wallet,
    std::span<const VaultPolicy> vaults) -> std::expected<Positions, Failure>
{
    if (wallet == core::Address{core::Address::Bytes{}} || vaults.size() > 128) {
        return std::unexpected{Failure{Error::InvalidPolicy}};
    }
    for (std::size_t i{}; i < vaults.size(); ++i) {
        if (!validPolicy(wallet, vaults[i]) ||
            std::ranges::any_of(vaults.first(i), [&](const VaultPolicy& prior) {
                return prior.id == vaults[i].id;
            })) {
            return std::unexpected{Failure{Error::InvalidPolicy}};
        }
    }
    const auto root = response(status, body);
    if (!root) {
        return std::unexpected{root.error()};
    }
    const auto* rows = fieldOf(*root, "positions", json::Kind::Array);
    if (!rows) {
        return std::unexpected{Failure{Error::InvalidSchema}};
    }
    if (rows->children.size() > 128) {
        return std::unexpected{Failure{Error::SizeLimit}};
    }
    Positions result{};
    if (const auto* next = json::field(*root, "nextPageToken")) {
        if (next->kind != json::Kind::String ||
            (!next->text.empty() && !printable(next->text, 1024))) {
            return std::unexpected{Failure{Error::InvalidSchema}};
        }
        result.nextPageToken = next->text;
    }
    for (const auto& row : rows->children) {
        const auto* id = fieldOf(row, "vaultId", json::Kind::String);
        if (!id || !validId(id->text)) {
            return std::unexpected{Failure{Error::InvalidSchema}};
        }
        const auto vault = std::ranges::find_if(vaults, [&](const VaultPolicy& candidate) {
            return candidate.id == id->text;
        });
        if (vault == vaults.end()) {
            return std::unexpected{Failure{Error::VaultMismatch}};
        }
        if (std::ranges::any_of(result.positions, [&](const Position& prior) {
                return prior.vaultId == id->text;
            })) {
            return std::unexpected{Failure{Error::DuplicateVault}};
        }
        auto position = positionOf(row, wallet, *vault);
        if (!position) {
            return std::unexpected{Failure{position.error()}};
        }
        result.positions.push_back(std::move(*position));
    }
    return result;
}

namespace {

auto observePosition(Position position) -> std::expected<PositionObservation, Failure>
{
    std::optional<core::UInt256> difference;
    if (position.assetsAfterFee) {
        const auto checked = position.assets.checkedSubtract(*position.assetsAfterFee);
        if (!checked) {
            return std::unexpected{Failure{Error::InconsistentVault}};
        }
        difference = *checked;
    }
    return PositionObservation{std::move(position), difference};
}

}

auto decodePositionObservation(
    std::uint16_t status,
    std::string_view body,
    const core::Address& wallet,
    const VaultPolicy& vault) -> std::expected<PositionObservation, Failure>
{
    auto position = decodePosition(status, body, wallet, vault);
    if (!position) {
        return std::unexpected{position.error()};
    }
    return observePosition(std::move(*position));
}

auto decodePositionsObservation(
    std::uint16_t status,
    std::string_view body,
    const core::Address& wallet,
    std::span<const VaultPolicy> vaults) -> std::expected<PositionsObservation, Failure>
{
    auto page = decodePositions(status, body, wallet, vaults);
    if (!page) {
        return std::unexpected{page.error()};
    }
    PositionsObservation result{{}, {}, std::move(page->nextPageToken)};
    for (const auto& vault : vaults) {
        if (std::ranges::none_of(page->positions, [&](const Position& position) {
                return position.vaultId == vault.id;
            })) {
            result.missingVaultIds.emplace_back(vault.id);
        }
    }
    result.positions.reserve(page->positions.size());
    for (auto& position : page->positions) {
        auto observed = observePosition(std::move(position));
        if (!observed) {
            return std::unexpected{observed.error()};
        }
        result.positions.push_back(std::move(*observed));
    }
    return result;
}

auto decodeEarnings(std::uint16_t status, std::string_view body, const EarningsPolicy& policy)
    -> std::expected<Earnings, Failure>
{
    const auto period = periodName(policy.period);
    if (!validPolicy(policy.wallet, policy.vault) || period.empty() ||
        (policy.period == Period::Custom
             ? (!policy.start || !utcSecond(*policy.start) ||
                (policy.end && (!utcSecond(*policy.end) || *policy.end <= *policy.start)))
             : (policy.start.has_value() || policy.end.has_value()))) {
        return std::unexpected{Failure{Error::InvalidPolicy}};
    }
    const auto root = response(status, body);
    if (!root) {
        return std::unexpected{root.error()};
    }
    if (const auto checked = identity(*root, policy.wallet, policy.vault.id); !checked) {
        return std::unexpected{Failure{checked.error()}};
    }
    const auto* reported = fieldOf(*root, "period", json::Kind::String);
    std::optional<bool> available;
    if (!reported || !optionalFlag(*root, "earningsAvailable", available) || !available) {
        return std::unexpected{Failure{Error::InvalidSchema}};
    }
    if (reported->text != period) {
        return std::unexpected{Failure{Error::PeriodMismatch}};
    }
    Earnings result{
        std::string{policy.vault.id}, policy.wallet, policy.period, *available, {}, {}, {}, {}, {}};
    if (!assetAmount(*root, "returnToDate", policy.vault, true, result.returnToDate) ||
        !assetAmount(*root, "currentValue", policy.vault, false, result.currentValue) ||
        !optionalRewards(*root, result.claimableRewards) ||
        !optionalTime(*root, "fetchedAt", result.fetchedAt) ||
        (!*available && result.returnToDate)) {
        return std::unexpected{Failure{Error::InvalidSchema}};
    }
    if (const auto* window = json::field(*root, "periodReturn")) {
        std::optional<bool> ready;
        const auto* start = fieldOf(*window, "start", json::Kind::String);
        const auto* end = fieldOf(*window, "end", json::Kind::String);
        if (policy.period == Period::Lifetime || !start || !end || !utcSecond(start->text) ||
            !utcSecond(end->text) || start->text >= end->text ||
            !optionalFlag(*window, "available", ready) || !ready) {
            return std::unexpected{Failure{Error::InvalidSchema}};
        }
        if ((policy.start && *policy.start != start->text) ||
            (policy.end && *policy.end != end->text)) {
            return std::unexpected{Failure{Error::PeriodMismatch}};
        }
        PeriodReturn value{*ready, start->text, end->text, {}};
        if (!assetAmount(*window, "amount", policy.vault, true, value.amount) ||
            (*ready != value.amount.has_value()) || (!*available && *ready)) {
            return std::unexpected{Failure{Error::InvalidSchema}};
        }
        result.periodReturn = std::move(value);
    }
    return result;
}

namespace {

auto incentiveStatusOf(const json::Node& node, Provider provider)
    -> std::expected<std::optional<IncentiveStatus>, Error>
{
    const auto* incentives = json::field(node, "incentives");
    if (!incentives) {
        return std::optional<IncentiveStatus>{};
    }
    if (provider != Provider::Upshift) {
        return std::unexpected{Error::InconsistentVault};
    }
    std::optional<bool> available, stale;
    const auto* campaigns = fieldOf(*incentives, "campaigns", json::Kind::Array);
    if (incentives->kind != json::Kind::Object ||
        !optionalFlag(*incentives, "available", available) || !available ||
        !optionalFlag(*incentives, "stale", stale) || !stale || !campaigns) {
        return std::unexpected{Error::InvalidSchema};
    }
    if (campaigns->children.size() > 128) {
        return std::unexpected{Error::SizeLimit};
    }
    return std::optional{IncentiveStatus{*available, *stale, campaigns->children.size()}};
}

auto detailsOf(const json::Node& node, const VaultPolicy& policy)
    -> std::expected<VaultDetails, Failure>
{
    auto vault = vaultOf(node);
    if (!vault) {
        return std::unexpected{Failure{vault.error()}};
    }
    if (vault->id != policy.id || vault->provider != policy.provider ||
        vault->address != policy.vault || vault->asset.address != policy.asset ||
        vault->share.address != policy.share || vault->asset.decimals != policy.assetDecimals ||
        vault->share.decimals != policy.shareDecimals) {
        return std::unexpected{Failure{Error::VaultMismatch}};
    }
    VaultDetails result{std::move(*vault), {}, {}, {}, {}};
    if (!optionalMetrics(node, result.metrics) ||
        !optionalAmount(node, "sharePrice", result.sharePrice) ||
        !optionalAmount(node, "totalAssets", result.totalAssets) ||
        !optionalAmount(node, "totalSupply", result.totalSupply)) {
        return std::unexpected{Failure{Error::InvalidSchema}};
    }
    if (result.vault.provider == Provider::Upshift && (result.totalAssets || result.totalSupply)) {
        return std::unexpected{Failure{Error::InconsistentVault}};
    }
    return result;
}

}

auto decodeVault(std::uint16_t status, std::string_view body, const VaultPolicy& policy)
    -> std::expected<VaultDetails, Failure>
{
    if (status != 200) {
        return std::unexpected{Failure{Error::UnsupportedStatus}};
    }
    if (body.size() > maximumCatalogSize) {
        return std::unexpected{Failure{Error::SizeLimit}};
    }
    const auto root = json::parse(body);
    if (!root) {
        return std::unexpected{Failure{root.error()}};
    }
    const auto* node = fieldOf(*root, "vault", json::Kind::Object);
    if (!node) {
        return std::unexpected{Failure{Error::InvalidSchema}};
    }
    return detailsOf(*node, policy);
}

auto assessMetricsAge(const std::optional<Metrics>& metrics, const MetricAgePolicy& policy)
    -> std::expected<MetricsAge, MetricAgeError>
{
    if (policy.nowUnixSeconds > maximumUnixSeconds) {
        return std::unexpected{MetricAgeError::InvalidReferenceTime};
    }
    const MetricAge unavailable{MetricAgeState::Unavailable, {}};
    if (!metrics) {
        return MetricsAge{unavailable, unavailable, unavailable};
    }

    const auto assess = [&](bool hasValue,
                            const std::optional<std::string>& timestamp,
                            std::uint64_t maximumAge) -> std::expected<MetricAge, MetricAgeError> {
        const auto parsed = timestamp ? utcTimestamp(*timestamp) : std::nullopt;
        if (timestamp && !parsed) {
            return std::unexpected{MetricAgeError::InvalidTimestamp};
        }
        if (!hasValue) {
            return unavailable;
        }
        if (!parsed) {
            return MetricAge{MetricAgeState::MissingTimestamp, {}};
        }
        const auto now = static_cast<std::int64_t>(policy.nowUnixSeconds);
        if (*parsed > now) {
            return MetricAge{MetricAgeState::FutureTimestamp, {}};
        }
        // Both timestamps are bounded to four-digit calendar years.
        const auto age = static_cast<std::uint64_t>(now - *parsed);
        return MetricAge{
            age <= maximumAge ? MetricAgeState::WithinAgeLimit : MetricAgeState::Stale, age};
    };
    const auto& apy = metrics->apy;
    const std::optional<std::string> missingTimestamp{};
    const auto apyAge = assess(
        apy && (apy->oneHour || apy->oneDay || apy->sevenDay || apy->thirtyDay),
        apy ? apy->updatedAt : missingTimestamp,
        policy.maximumApyAgeSeconds);
    const auto tvlAge = assess(
        metrics->tvlUsd || metrics->tvlUnderlying,
        metrics->tvlUpdatedAt,
        policy.maximumTvlAgeSeconds);
    if (!apyAge || !tvlAge) {
        return std::unexpected{MetricAgeError::InvalidTimestamp};
    }
    return MetricsAge{
        *apyAge,
        metrics->tvlUsd ? *tvlAge : unavailable,
        metrics->tvlUnderlying ? *tvlAge : unavailable};
}

auto prepareVaultRead(const VaultPolicy& policy, const base::finality::BlockPosition& block)
    -> std::expected<VaultReadPlan, VaultReadFailure>
{
    namespace abi = encoding::abi;
    namespace contract = evm::contract;
    namespace erc20 = contract::erc20;
    if (!validVaultPolicy(policy) || policy.provider != Provider::Morpho ||
        policy.shareDecimals > 77) {
        return std::unexpected{VaultReadFailure{VaultReadError::InvalidPolicy}};
    }
    if (block.chainId != *core::UInt256::fromQuantity("0x2105") ||
        block.hash == core::Hash256{core::Hash256::Bytes{}}) {
        return std::unexpected{VaultReadFailure{VaultReadError::InvalidBlock}};
    }
    const contract::Target vault{block.chainId, policy.vault};
    const contract::Target asset{block.chainId, policy.asset};
    const auto wholeShare =
        core::UInt256::fromDecimal("1" + std::string(policy.shareDecimals, '0'));
    if (!wholeShare) {
        return std::unexpected{VaultReadFailure{VaultReadError::InvalidPolicy}};
    }
    const std::array<abi::Value, 1> argument{*wholeShare};
    const auto encoded = abi::encode(argument);
    if (!encoded) {
        return std::unexpected{VaultReadFailure{encoded.error()}};
    }
    constexpr std::array<std::uint8_t, 4> assetSelector{0x38, 0xd5, 0x2e, 0x0f};
    constexpr std::array<std::uint8_t, 4> totalAssetsSelector{0x01, 0xe1, 0xd1, 0x14};
    constexpr std::array<std::uint8_t, 4> convertSelector{0x07, 0xa2, 0xd1, 0x3a};
    const auto assetCall = contract::bindCall(vault, assetSelector, {});
    const auto totalAssets = contract::bindCall(vault, totalAssetsSelector, {});
    const auto convert = contract::bindCall(vault, convertSelector, *encoded);
    for (const auto* call : {&assetCall, &totalAssets, &convert}) {
        if (!*call) {
            return std::unexpected{VaultReadFailure{call->error()}};
        }
    }
    const auto assetDecimals = erc20::decimals(asset);
    const auto shareDecimals = erc20::decimals(vault);
    const auto supply = erc20::totalSupply(vault);
    for (const auto* call : {&assetDecimals, &shareDecimals, &supply}) {
        if (!*call) {
            return std::unexpected{VaultReadFailure{call->error()}};
        }
    }
    return VaultReadPlan{
        {{VaultReadMethod::Asset, *assetCall, block},
         {VaultReadMethod::AssetDecimals, *assetDecimals, block},
         {VaultReadMethod::ShareDecimals, *shareDecimals, block},
         {VaultReadMethod::TotalAssets, *totalAssets, block},
         {VaultReadMethod::TotalSupply, *supply, block},
         {VaultReadMethod::ConvertWholeShare, *convert, block}}};
}

auto confirmVaultRead(
    const VaultPolicy& policy,
    const base::finality::BlockPosition& block,
    std::span<const VaultReadReply> replies)
    -> std::expected<VaultChainObservation, VaultReadFailure>
{
    namespace abi = encoding::abi;
    namespace erc20 = evm::contract::erc20;
    const auto plan = prepareVaultRead(policy, block);
    if (!plan) {
        return std::unexpected{plan.error()};
    }
    if (replies.size() != plan->size()) {
        return std::unexpected{VaultReadFailure{VaultReadError::ObservationMismatch}};
    }
    for (std::size_t i{}; i < plan->size(); ++i) {
        const auto& expected = (*plan)[i];
        const auto& observed = replies[i].read;
        if (!sameRead(observed, expected)) {
            return std::unexpected{VaultReadFailure{VaultReadError::ObservationMismatch}};
        }
    }
    constexpr std::array schema{abi::Type::Address};
    const auto asset = abi::decode(schema, replies[0].data);
    if (!asset) {
        return std::unexpected{VaultReadFailure{asset.error()}};
    }
    if (std::get<core::Address>(asset->front()) != policy.asset) {
        return std::unexpected{VaultReadFailure{VaultReadError::AssetMismatch}};
    }
    const auto assetDecimals = erc20::decodeDecimals(replies[1].data);
    const auto shareDecimals = erc20::decodeDecimals(replies[2].data);
    if (!assetDecimals || !shareDecimals) {
        return std::unexpected{
            VaultReadFailure{!assetDecimals ? assetDecimals.error() : shareDecimals.error()}};
    }
    if (*assetDecimals != policy.assetDecimals || *shareDecimals != policy.shareDecimals) {
        return std::unexpected{VaultReadFailure{VaultReadError::DecimalsMismatch}};
    }
    const auto assets = erc20::decodeAmount(replies[3].data);
    const auto supply = erc20::decodeAmount(replies[4].data);
    const auto conversion = erc20::decodeAmount(replies[5].data);
    for (const auto* amount : {&assets, &supply, &conversion}) {
        if (!*amount) {
            return std::unexpected{VaultReadFailure{amount->error()}};
        }
    }
    return VaultChainObservation{
        block,
        policy.vault,
        policy.asset,
        *assetDecimals,
        *shareDecimals,
        *assets,
        *supply,
        *conversion};
}

auto compareVaultRead(
    std::uint16_t status,
    std::string_view body,
    const VaultPolicy& policy,
    const base::finality::BlockPosition& block,
    std::span<const VaultReadReply> replies) -> std::expected<VaultComparison, VaultReadFailure>
{
    const auto observed = confirmVaultRead(policy, block, replies);
    if (!observed) {
        return std::unexpected{observed.error()};
    }
    auto reported = decodeVault(status, body, policy);
    if (!reported) {
        return std::unexpected{VaultReadFailure{reported.error()}};
    }
    const auto assets = compareValue(reported->totalAssets, observed->totalAssets);
    const auto supply = compareValue(reported->totalSupply, observed->totalSupply);
    const auto price = compareValue(reported->sharePrice, observed->assetsPerWholeShare);
    return VaultComparison{std::move(*reported), *observed, assets, supply, price};
}

auto prepareQueueRead(const VaultPolicy& policy, const base::finality::BlockPosition& block)
    -> std::expected<QueueReadPlan, VaultReadFailure>
{
    namespace contract = evm::contract;
    namespace erc20 = contract::erc20;
    if (!validVaultPolicy(policy) || policy.provider != Provider::Upshift ||
        policy.vault == policy.share || policy.vault == policy.asset) {
        return std::unexpected{VaultReadFailure{VaultReadError::InvalidPolicy}};
    }
    if (block.chainId != *core::UInt256::fromQuantity("0x2105") ||
        block.hash == core::Hash256{core::Hash256::Bytes{}}) {
        return std::unexpected{VaultReadFailure{VaultReadError::InvalidBlock}};
    }
    const contract::Target vault{block.chainId, policy.vault};
    const auto asset = contract::bindCall(vault, {0x38, 0xd5, 0x2e, 0x0f}, {});
    const auto share = contract::bindCall(vault, {0xf5, 0xae, 0x49, 0x7a}, {});
    const auto deposits = contract::bindCall(vault, {0x60, 0xda, 0x3e, 0x83}, {});
    const auto withdrawals = contract::bindCall(vault, {0xe9, 0xf2, 0x83, 0x8e}, {});
    const auto lag = contract::bindCall(vault, {0x24, 0xe8, 0x6d, 0x67}, {});
    for (const auto* call : {&asset, &share, &deposits, &withdrawals, &lag}) {
        if (!*call) {
            return std::unexpected{VaultReadFailure{call->error()}};
        }
    }
    const auto assetDecimals = erc20::decimals({block.chainId, policy.asset});
    const auto shareDecimals = erc20::decimals({block.chainId, policy.share});
    if (!assetDecimals || !shareDecimals) {
        return std::unexpected{
            VaultReadFailure{!assetDecimals ? assetDecimals.error() : shareDecimals.error()}};
    }
    return QueueReadPlan{
        {{QueueReadMethod::Asset, *asset, block},
         {QueueReadMethod::Share, *share, block},
         {QueueReadMethod::AssetDecimals, *assetDecimals, block},
         {QueueReadMethod::ShareDecimals, *shareDecimals, block},
         {QueueReadMethod::DepositsPaused, *deposits, block},
         {QueueReadMethod::WithdrawalsPaused, *withdrawals, block},
         {QueueReadMethod::LagDuration, *lag, block}}};
}

auto confirmQueueRead(
    const VaultPolicy& policy,
    const base::finality::BlockPosition& block,
    std::span<const QueueReadReply> replies)
    -> std::expected<QueueChainObservation, VaultReadFailure>
{
    namespace abi = encoding::abi;
    namespace erc20 = evm::contract::erc20;
    const auto plan = prepareQueueRead(policy, block);
    if (!plan) {
        return std::unexpected{plan.error()};
    }
    if (replies.size() != plan->size()) {
        return std::unexpected{VaultReadFailure{VaultReadError::ObservationMismatch}};
    }
    for (std::size_t i{}; i < plan->size(); ++i) {
        if (!sameRead(replies[i].read, (*plan)[i])) {
            return std::unexpected{VaultReadFailure{VaultReadError::ObservationMismatch}};
        }
    }
    constexpr std::array addressSchema{abi::Type::Address};
    constexpr std::array boolSchema{abi::Type::Bool};
    const auto asset = abi::decode(addressSchema, replies[0].data);
    const auto share = abi::decode(addressSchema, replies[1].data);
    const auto deposits = abi::decode(boolSchema, replies[4].data);
    const auto withdrawals = abi::decode(boolSchema, replies[5].data);
    for (const auto* value : {&asset, &share, &deposits, &withdrawals}) {
        if (!*value) {
            return std::unexpected{VaultReadFailure{value->error()}};
        }
    }
    if (std::get<core::Address>(asset->front()) != policy.asset) {
        return std::unexpected{VaultReadFailure{VaultReadError::AssetMismatch}};
    }
    if (std::get<core::Address>(share->front()) != policy.share) {
        return std::unexpected{VaultReadFailure{VaultReadError::ShareMismatch}};
    }
    const auto assetDecimals = erc20::decodeDecimals(replies[2].data);
    const auto shareDecimals = erc20::decodeDecimals(replies[3].data);
    const auto lag = erc20::decodeAmount(replies[6].data);
    if (!assetDecimals || !shareDecimals) {
        return std::unexpected{
            VaultReadFailure{!assetDecimals ? assetDecimals.error() : shareDecimals.error()}};
    }
    if (*assetDecimals != policy.assetDecimals || *shareDecimals != policy.shareDecimals) {
        return std::unexpected{VaultReadFailure{VaultReadError::DecimalsMismatch}};
    }
    if (!lag) {
        return std::unexpected{VaultReadFailure{lag.error()}};
    }
    return QueueChainObservation{
        block,
        policy.vault,
        policy.asset,
        policy.share,
        *assetDecimals,
        *shareDecimals,
        std::get<bool>(deposits->front()),
        std::get<bool>(withdrawals->front()),
        *lag};
}

auto compareQueueRead(
    std::uint16_t status,
    std::string_view body,
    const VaultPolicy& policy,
    const base::finality::BlockPosition& block,
    std::span<const QueueReadReply> replies) -> std::expected<QueueComparison, VaultReadFailure>
{
    const auto observed = confirmQueueRead(policy, block, replies);
    if (!observed) {
        return std::unexpected{observed.error()};
    }
    auto reported = decodeVault(status, body, policy);
    if (!reported) {
        return std::unexpected{VaultReadFailure{reported.error()}};
    }
    const auto deposits = compareValue(reported->vault.depositsPaused, observed->depositsPaused);
    const auto withdrawals =
        compareValue(reported->vault.withdrawalsPaused, observed->withdrawalsPaused);
    const auto lag = compareValue(reported->vault.redemptionLagSeconds, observed->lagSeconds);
    return QueueComparison{std::move(*reported), *observed, deposits, withdrawals, lag};
}

auto decodeVaultObservation(std::uint16_t status, std::string_view body, const VaultPolicy& policy)
    -> std::expected<VaultObservation, Failure>
{
    const auto root = response(status, body);
    if (!root) {
        return std::unexpected{root.error()};
    }
    const auto* node = fieldOf(*root, "vault", json::Kind::Object);
    if (!node) {
        return std::unexpected{Failure{Error::InvalidSchema}};
    }
    auto details = detailsOf(*node, policy);
    if (!details) {
        return std::unexpected{details.error()};
    }
    VaultObservation result{std::move(*details), {}};
    const auto incentives = incentiveStatusOf(*node, result.details.vault.provider);
    if (!incentives) {
        return std::unexpected{Failure{incentives.error()}};
    }
    result.incentives = *incentives;
    return result;
}

auto projectQueuedClaimDate(
    const VaultPolicy& vault,
    std::uint64_t minedUnixSeconds,
    const core::UInt256& lagSeconds,
    std::optional<std::string_view> estimatedDate)
    -> std::expected<ClaimDateProjection, ClaimDateError>
{
    if (!validVaultPolicy(vault) || vault.provider != Provider::Upshift) {
        return std::unexpected{ClaimDateError::InvalidPolicy};
    }
    if (estimatedDate &&
        (estimatedDate->size() != 10 || !utcSecond(std::string{*estimatedDate} + "T00:00:00Z"))) {
        return std::unexpected{ClaimDateError::InvalidEstimate};
    }

    // 9999-12-31T23:59:59Z. Bound the full integer before any conversion.
    if (minedUnixSeconds > maximumUnixSeconds) {
        return std::unexpected{ClaimDateError::TimeOutOfRange};
    }
    const auto remaining = maximumUnixSeconds - minedUnixSeconds;
    const auto bytes = lagSeconds.bytes();
    std::uint64_t lag{};
    for (const auto byte : bytes) {
        if (byte > remaining || lag > (remaining - byte) / 256) {
            return std::unexpected{ClaimDateError::TimeOutOfRange};
        }
        lag = lag * 256 + byte;
    }

    namespace time = std::chrono;
    const auto instant =
        time::sys_seconds{time::seconds{static_cast<time::seconds::rep>(minedUnixSeconds + lag)}};
    const time::year_month_day date{time::floor<time::days>(instant)};
    auto candidate = std::format(
        "{:04}-{:02}-{:02}",
        static_cast<int>(date.year()),
        static_cast<unsigned>(date.month()),
        static_cast<unsigned>(date.day()));
    const auto comparison = !estimatedDate                ? ValueComparison::Unavailable
                            : *estimatedDate == candidate ? ValueComparison::Equal
                                                          : ValueComparison::Different;
    return ClaimDateProjection{std::move(candidate), comparison};
}

auto decodeRedemption(std::uint16_t status, std::string_view body, const RedemptionPolicy& policy)
    -> std::expected<Redemption, Failure>
{
    const auto validDate = [](std::string_view date) {
        return date.size() == 10 && utcSecond(std::string{date} + "T00:00:00Z");
    };
    if (!validPolicy(policy.wallet, policy.vault) || policy.vault.provider != Provider::Upshift ||
        !validDate(policy.claimDate)) {
        return std::unexpected{Failure{Error::InvalidPolicy}};
    }
    const auto root = response(status, body);
    if (!root) {
        return std::unexpected{root.error()};
    }
    if (const auto checked = identity(*root, policy.wallet, policy.vault.id); !checked) {
        return std::unexpected{Failure{checked.error()}};
    }
    const auto* date = fieldOf(*root, "claimDate", json::Kind::String);
    if (!date || !validDate(date->text)) {
        return std::unexpected{Failure{Error::InvalidSchema}};
    }
    if (date->text != policy.claimDate) {
        return std::unexpected{Failure{Error::ClaimDateMismatch}};
    }
    std::optional<core::UInt256> shares, assets, net, difference;
    std::optional<bool> claimable;
    if (!optionalAmount(*root, "shares", shares) || !shares ||
        !optionalAmount(*root, "assets", assets) || !assets ||
        !optionalAmount(*root, "assetsAfterFee", net) ||
        !optionalFlag(*root, "claimable", claimable) || !claimable) {
        return std::unexpected{Failure{Error::InvalidSchema}};
    }
    if (net) {
        const auto checked = assets->checkedSubtract(*net);
        if (!checked) {
            return std::unexpected{Failure{Error::InconsistentVault}};
        }
        difference = *checked;
    }
    std::optional<std::string> problem;
    if (const auto* value = json::field(*root, "problem")) {
        if (*claimable || value->kind != json::Kind::String || !printable(value->text, 512)) {
            return std::unexpected{Failure{Error::InvalidSchema}};
        }
        problem = value->text;
    }
    if (!*claimable && !problem) {
        return std::unexpected{Failure{Error::InvalidSchema}};
    }
    return Redemption{
        std::string{policy.vault.id},
        policy.wallet,
        date->text,
        *shares,
        *assets,
        net,
        difference,
        *claimable,
        std::move(problem)};
}

namespace {

/** @brief Shared bounded discovery projection, with one parse per response. */
template <typename Page, typename Project>
auto catalogOf(std::uint16_t status, std::string_view body, Project project)
    -> std::expected<Page, Failure>
{
    const auto root = response(status, body);
    if (!root) {
        return std::unexpected{root.error()};
    }
    const auto* vaults = fieldOf(*root, "vaults", json::Kind::Array);
    if (!vaults) {
        return std::unexpected{Failure{Error::InvalidSchema}};
    }
    if (vaults->children.size() > 128) {
        return std::unexpected{Failure{Error::SizeLimit}};
    }
    Page result{};
    if (const auto* next = json::field(*root, "nextPageToken")) {
        if (next->kind != json::Kind::String ||
            (!next->text.empty() && !printable(next->text, 1024))) {
            return std::unexpected{Failure{Error::InvalidSchema}};
        }
        result.nextPageToken = next->text;
    }
    for (const auto& node : vaults->children) {
        auto vault = vaultOf(node);
        if (!vault) {
            return std::unexpected{Failure{vault.error()}};
        }
        if (std::ranges::any_of(result.vaults, [&](const auto& prior) {
                if constexpr (std::is_same_v<Page, Catalog>) {
                    return prior.id == vault->id;
                } else {
                    return prior.vault.id == vault->id;
                }
            })) {
            return std::unexpected{Failure{Error::DuplicateVault}};
        }
        auto entry = project(node, std::move(*vault));
        if (!entry) {
            return std::unexpected{Failure{entry.error()}};
        }
        result.vaults.push_back(std::move(*entry));
    }
    return result;
}

}

auto decodeCatalog(std::uint16_t status, std::string_view body) -> std::expected<Catalog, Failure>
{
    return catalogOf<Catalog>(
        status, body, [](const json::Node&, Vault vault) -> std::expected<Vault, Error> {
            return vault;
        });
}

auto decodeCatalogObservation(std::uint16_t status, std::string_view body)
    -> std::expected<CatalogObservation, Failure>
{
    return catalogOf<CatalogObservation>(
        status,
        body,
        [](const json::Node& node, Vault vault) -> std::expected<CatalogEntry, Error> {
            CatalogEntry entry{std::move(vault), {}, {}};
            if (!optionalMetrics(node, entry.metrics)) {
                return std::unexpected{Error::InvalidSchema};
            }
            const auto incentives = incentiveStatusOf(node, entry.vault.provider);
            if (!incentives) {
                return std::unexpected{incentives.error()};
            }
            entry.incentives = *incentives;
            return entry;
        });
}

namespace {

constexpr std::size_t maximumBatchCalls{16};

constexpr std::size_t maximumCallDataSize{16 * 1024};

auto hexNibble(char c) noexcept -> int
{
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'a' && c <= 'f') {
        return c - 'a' + 10;
    }
    if (c >= 'A' && c <= 'F') {
        return c - 'A' + 10;
    }
    return -1;
}

bool validCallData(std::string_view data)
{
    return data.starts_with("0x") && data.size() >= 10 &&
           data.size() <= 2 + 2 * maximumCallDataSize && data.size() % 2 == 0 &&
           std::ranges::all_of(data.substr(2), [](char c) {
               return hexNibble(c) >= 0;
           });
}

bool equalCallData(std::string_view a, std::string_view b)
{
    return a.size() == b.size() &&
           std::ranges::equal(a.substr(2), b.substr(2), [](char left, char right) {
               return hexNibble(left) == hexNibble(right);
           });
}

bool onlyKeys(const json::Node& node, std::span<const std::string_view> keys)
{
    return node.kind == json::Kind::Object &&
           std::ranges::all_of(node.children, [&](const json::Node& child) {
               return std::ranges::find(keys, child.key) != keys.end();
           });
}

bool validBatchPolicy(const BatchPolicy& policy)
{
    if (!validPolicy(policy.wallet, policy.vault) || policy.calls.empty() ||
        policy.calls.size() > maximumBatchCalls) {
        return false;
    }
    switch (policy.action) {
    case LendAction::Deposit:
        if (policy.calls.size() > 3) {
            return false;
        }
        break;
    case LendAction::Withdraw:
        if (policy.vault.provider != Provider::Morpho) {
            return false;
        }
        break;
    case LendAction::RequestWithdraw:
    case LendAction::Claim:
        if (policy.vault.provider != Provider::Upshift) {
            return false;
        }
        break;
    default:
        return false;
    }
    return std::ranges::all_of(policy.calls, [](const ExpectedCall& call) {
        return call.target != core::Address{core::Address::Bytes{}} && validCallData(call.data);
    });
}

}

auto inspectUnsignedBatch(std::uint16_t status, std::string_view body, const BatchPolicy& policy)
    -> std::expected<BatchObservation, Failure>
{
    if (!validBatchPolicy(policy)) {
        return std::unexpected{Failure{Error::InvalidPolicy}};
    }
    const auto root = response(status, body);
    if (!root) {
        return std::unexpected{root.error()};
    }
    constexpr std::array<std::string_view, 7> batchKeys{
        "version",
        "from",
        "chainId",
        "calls",
        "atomicRequired",
        "capabilities",
        "estimatedClaimDate"};
    if (!onlyKeys(*root, batchKeys)) {
        return std::unexpected{Failure{Error::InvalidSchema}};
    }
    const auto* version = fieldOf(*root, "version", json::Kind::String);
    const auto from = addressOf(*root, "from");
    const auto* chain = fieldOf(*root, "chainId", json::Kind::String);
    const auto* calls = fieldOf(*root, "calls", json::Kind::Array);
    if (!version || version->text != "2.0.0" || !from || !chain || !calls) {
        return std::unexpected{Failure{Error::InvalidSchema}};
    }
    if (*from != policy.wallet) {
        return std::unexpected{Failure{Error::WalletMismatch}};
    }
    if (chain->text != "0x2105") {
        return std::unexpected{Failure{Error::InvalidNetwork}};
    }
    if (calls->children.size() > maximumBatchCalls) {
        return std::unexpected{Failure{Error::SizeLimit}};
    }
    if (calls->children.size() != policy.calls.size()) {
        return std::unexpected{Failure{Error::CallMismatch}};
    }
    BatchObservation result{calls->children.size(), {}, {}};
    if (!optionalFlag(*root, "atomicRequired", result.atomicRequired)) {
        return std::unexpected{Failure{Error::InvalidSchema}};
    }
    if (const auto* capabilities = json::field(*root, "capabilities")) {
        if (capabilities->kind != json::Kind::Object) {
            return std::unexpected{Failure{Error::InvalidSchema}};
        }
        if (!capabilities->children.empty()) {
            return std::unexpected{Failure{Error::UnsupportedCapability}};
        }
    }
    if (result.atomicRequired.value_or(false) != policy.atomicRequired) {
        return std::unexpected{Failure{Error::CallMismatch}};
    }
    const auto* date = json::field(*root, "estimatedClaimDate");
    if (policy.action == LendAction::RequestWithdraw) {
        if (!date || date->kind != json::Kind::String || date->text.size() != 10 ||
            !utcSecond(date->text + "T00:00:00Z")) {
            return std::unexpected{Failure{Error::InvalidSchema}};
        }
        result.estimatedClaimDate = date->text;
    } else if (date) {
        return std::unexpected{Failure{Error::InvalidSchema}};
    }
    constexpr std::array<std::string_view, 3> callKeys{"to", "value", "data"};
    for (std::size_t i{}; i < policy.calls.size(); ++i) {
        const auto& call = calls->children[i];
        const auto to = addressOf(call, "to");
        const auto* value = fieldOf(call, "value", json::Kind::String);
        const auto* data = fieldOf(call, "data", json::Kind::String);
        if (!onlyKeys(call, callKeys) || !to || !value || !data || !validCallData(data->text)) {
            return std::unexpected{Failure{Error::InvalidSchema}};
        }
        if (value->text != "0" || *to != policy.calls[i].target ||
            !equalCallData(data->text, policy.calls[i].data)) {
            return std::unexpected{Failure{Error::CallMismatch}};
        }
    }
    return result;
}

auto CatalogReadRequest::correlate(std::uint16_t status, std::string_view body) const
    -> std::expected<CatalogObservation, Failure>
{
    return decodeCatalogObservation(status, body);
}

namespace {

constexpr std::string_view lendTarget{"/earn/v1/lend"};

auto vaultTarget(std::string_view id) -> std::string
{
    return std::string{lendTarget} + "/vaults/" + std::string{id};
}

/** @brief Encode the colon separators of an already validated UTC timestamp. */
auto timestampQuery(std::string_view value) -> std::string
{
    std::string result;
    for (const auto c : value) {
        if (c == ':') {
            result += "%3A";
        } else {
            result += c;
        }
    }
    return result;
}

template <typename T>
auto readResult(std::expected<T, Failure> decoded) -> std::expected<ReadResult, Failure>
{
    if (!decoded) {
        return std::unexpected{decoded.error()};
    }
    return ReadResult{std::move(*decoded)};
}

}

ReadRequest::OwnedVault::OwnedVault(const VaultPolicy& policy)
    : id{policy.id}, provider{policy.provider}, vault{policy.vault}, asset{policy.asset},
      share{policy.share}, assetDecimals{policy.assetDecimals}, shareDecimals(policy.shareDecimals)
{
}

auto ReadRequest::OwnedVault::view() const -> VaultPolicy
{
    return {id, provider, vault, asset, share, assetDecimals, shareDecimals};
}

ReadRequest::ReadRequest(Kind kind, std::string target) : m_kind{kind}, m_target(std::move(target))
{
}

auto ReadRequest::catalog() -> ReadRequest
{
    return ReadRequest{Kind::Catalog, std::string{lendTarget} + "/vaults?network=base"};
}

auto ReadRequest::vault(const VaultPolicy& policy) -> std::expected<ReadRequest, Failure>
{
    if (!validVaultPolicy(policy)) {
        return std::unexpected{Failure{Error::InvalidPolicy}};
    }
    ReadRequest result{Kind::Vault, vaultTarget(policy.id)};
    result.m_vaults.emplace_back(policy);
    return result;
}

auto ReadRequest::positions(const core::Address& wallet, std::span<const VaultPolicy> vaults)
    -> std::expected<ReadRequest, Failure>
{
    if (wallet == core::Address{core::Address::Bytes{}} || vaults.size() > 128) {
        return std::unexpected{Failure{Error::InvalidPolicy}};
    }
    ReadRequest result{
        Kind::Positions, std::string{lendTarget} + "/positions?address=" + wallet.toHex()};
    result.m_wallet = wallet;
    for (const auto& vault : vaults) {
        if (!validVaultPolicy(vault) ||
            std::ranges::any_of(result.m_vaults, [&](const OwnedVault& prior) {
                return prior.id == vault.id;
            })) {
            return std::unexpected{Failure{Error::InvalidPolicy}};
        }
        result.m_vaults.emplace_back(vault);
    }
    return result;
}

auto ReadRequest::position(const core::Address& wallet, const VaultPolicy& vault)
    -> std::expected<ReadRequest, Failure>
{
    if (!validPolicy(wallet, vault)) {
        return std::unexpected{Failure{Error::InvalidPolicy}};
    }
    ReadRequest result{Kind::Position, vaultTarget(vault.id) + "/positions/" + wallet.toHex()};
    result.m_wallet = wallet;
    result.m_vaults.emplace_back(vault);
    return result;
}

auto ReadRequest::earnings(const EarningsPolicy& policy) -> std::expected<ReadRequest, Failure>
{
    const auto period = periodName(policy.period);
    if (!validPolicy(policy.wallet, policy.vault) || period.empty() ||
        (policy.period == Period::Custom
             ? (!policy.start || !utcSecond(*policy.start) ||
                (policy.end && (!utcSecond(*policy.end) || *policy.end <= *policy.start)))
             : (policy.start.has_value() || policy.end.has_value()))) {
        return std::unexpected{Failure{Error::InvalidPolicy}};
    }
    auto target = vaultTarget(policy.vault.id) + "/earnings/" + policy.wallet.toHex() +
                  "?period=" + std::string{period};
    if (policy.start) {
        target += "&start=" + timestampQuery(*policy.start);
    }
    if (policy.end) {
        target += "&end=" + timestampQuery(*policy.end);
    }
    ReadRequest result{Kind::Earnings, std::move(target)};
    result.m_wallet = policy.wallet;
    result.m_vaults.emplace_back(policy.vault);
    result.m_period = policy.period;
    if (policy.start) {
        result.m_start.emplace(*policy.start);
    }
    if (policy.end) {
        result.m_end.emplace(*policy.end);
    }
    return result;
}

auto ReadRequest::redemption(const RedemptionPolicy& policy) -> std::expected<ReadRequest, Failure>
{
    if (!validPolicy(policy.wallet, policy.vault) || policy.vault.provider != Provider::Upshift ||
        policy.claimDate.size() != 10 || !utcSecond(std::string{policy.claimDate} + "T00:00:00Z")) {
        return std::unexpected{Failure{Error::InvalidPolicy}};
    }
    ReadRequest result{
        Kind::Redemption,
        std::string{lendTarget} + "/redemptions?address=" + policy.wallet.toHex() + "&vaultId=" +
            std::string{policy.vault.id} + "&claimDate=" + std::string{policy.claimDate}};
    result.m_wallet = policy.wallet;
    result.m_vaults.emplace_back(policy.vault);
    result.m_claimDate = policy.claimDate;
    return result;
}

auto ReadRequest::target() const& noexcept -> std::string_view
{
    return m_target;
}

auto ReadRequest::correlate(std::uint16_t status, std::string_view body) const
    -> std::expected<ReadResult, Failure>
{
    switch (m_kind) {
    case Kind::Catalog:
        return readResult(decodeCatalog(status, body));
    case Kind::Vault:
        return readResult(decodeVaultObservation(status, body, m_vaults.front().view()));
    case Kind::Positions: {
        std::vector<VaultPolicy> views;
        views.reserve(m_vaults.size());
        for (const auto& vault : m_vaults) {
            views.push_back(vault.view());
        }
        return readResult(decodePositions(status, body, *m_wallet, views));
    }
    case Kind::Position:
        return readResult(decodePosition(status, body, *m_wallet, m_vaults.front().view()));
    case Kind::Earnings:
        return readResult(decodeEarnings(
            status,
            body,
            EarningsPolicy{
                *m_wallet,
                m_vaults.front().view(),
                m_period,
                m_start ? std::optional<std::string_view>{*m_start} : std::nullopt,
                m_end ? std::optional<std::string_view>{*m_end} : std::nullopt}));
    case Kind::Redemption:
        return readResult(decodeRedemption(
            status, body, RedemptionPolicy{*m_wallet, m_vaults.front().view(), m_claimDate}));
    }
    return std::unexpected{Failure{Error::InvalidPolicy}};
}

PositionReadRequest::PositionReadRequest(ReadRequest request) : m_request(std::move(request))
{
}

auto PositionReadRequest::position(const core::Address& wallet, const VaultPolicy& vault)
    -> std::expected<PositionReadRequest, Failure>
{
    auto request = ReadRequest::position(wallet, vault);
    if (!request) {
        return std::unexpected{request.error()};
    }
    return PositionReadRequest{std::move(*request)};
}

auto PositionReadRequest::positions(
    const core::Address& wallet,
    std::span<const VaultPolicy> vaults) -> std::expected<PositionReadRequest, Failure>
{
    auto request = ReadRequest::positions(wallet, vaults);
    if (!request) {
        return std::unexpected{request.error()};
    }
    return PositionReadRequest{std::move(*request)};
}

auto PositionReadRequest::target() const& noexcept -> std::string_view
{
    return m_request.target();
}

auto PositionReadRequest::correlate(std::uint16_t status, std::string_view body) const
    -> std::expected<PositionReadResult, Failure>
{
    if (m_request.m_kind == ReadRequest::Kind::Position) {
        auto decoded = decodePositionObservation(
            status, body, *m_request.m_wallet, m_request.m_vaults.front().view());
        if (!decoded) {
            return std::unexpected{decoded.error()};
        }
        return PositionReadResult{std::move(*decoded)};
    }
    std::vector<VaultPolicy> views;
    views.reserve(m_request.m_vaults.size());
    for (const auto& vault : m_request.m_vaults) {
        views.push_back(vault.view());
    }
    auto decoded = decodePositionsObservation(status, body, *m_request.m_wallet, views);
    if (!decoded) {
        return std::unexpected{decoded.error()};
    }
    return PositionReadResult{std::move(*decoded)};
}

}
