module;

#include <algorithm>
#include <charconv>
#include <chrono>
#include <utility>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

module onchain.base.earn;

import onchain.core;
import onchain.encoding.json;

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

bool utcSecond(std::string_view text)
{
    if (text.size() != 20 || text[4] != '-' || text[7] != '-' || text[10] != 'T' ||
        text[13] != ':' || text[16] != ':' || text[19] != 'Z') {
        return false;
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
        return false;
    }
    namespace time = std::chrono;
    return time::year_month_day{
        time::year{year},
        time::month{static_cast<unsigned>(month)},
        time::day{static_cast<unsigned>(day)}}
        .ok();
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
    auto vault = vaultOf(*node);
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
    if (!optionalMetrics(*node, result.metrics) ||
        !optionalAmount(*node, "sharePrice", result.sharePrice) ||
        !optionalAmount(*node, "totalAssets", result.totalAssets) ||
        !optionalAmount(*node, "totalSupply", result.totalSupply)) {
        return std::unexpected{Failure{Error::InvalidSchema}};
    }
    if (result.vault.provider == Provider::Upshift && (result.totalAssets || result.totalSupply)) {
        return std::unexpected{Failure{Error::InconsistentVault}};
    }
    return result;
}

auto decodeCatalog(std::uint16_t status, std::string_view body) -> std::expected<Catalog, Failure>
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
    const auto* vaults = fieldOf(*root, "vaults", json::Kind::Array);
    if (!vaults) {
        return std::unexpected{Failure{Error::InvalidSchema}};
    }
    if (vaults->children.size() > 128) {
        return std::unexpected{Failure{Error::SizeLimit}};
    }
    Catalog result;
    if (const auto* next = json::field(*root, "nextPageToken")) {
        if (next->kind != json::Kind::String ||
            (!next->text.empty() && !printable(next->text, 1024))) {
            return std::unexpected{Failure{Error::InvalidSchema}};
        }
        result.nextPageToken = next->text;
    }
    for (const auto& node : vaults->children) {
        const auto vault = vaultOf(node);
        if (!vault) {
            return std::unexpected{Failure{vault.error()}};
        }
        if (std::ranges::any_of(result.vaults, [&](const Vault& prior) {
                return prior.id == vault->id;
            })) {
            return std::unexpected{Failure{Error::DuplicateVault}};
        }
        result.vaults.push_back(*vault);
    }
    return result;
}

}
