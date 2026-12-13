module;

#include <algorithm>
#include <charconv>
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
