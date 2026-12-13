module;

#include <algorithm>
#include <charconv>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

module onchain.base.stocks;

import onchain.core;
import onchain.encoding.json;

namespace onchain::base::stocks {

namespace {

namespace json = encoding::json;

auto fieldOf(const json::Node& object, std::string_view key, json::Kind kind) -> const json::Node*
{
    const auto* value = json::field(object, key);
    return value && value->kind == kind ? value : nullptr;
}

bool printable(std::string_view text, std::size_t maximum)
{
    return !text.empty() && text.size() <= maximum && std::ranges::all_of(text, [](char c) {
        return c >= ' ' && c <= '~';
    });
}

bool isinSyntax(std::string_view text)
{
    const auto upper = [](char c) {
        return c >= 'A' && c <= 'Z';
    };
    const auto digit = [](char c) {
        return c >= '0' && c <= '9';
    };
    return text.size() == 12 && upper(text[0]) && upper(text[1]) && digit(text[11]) &&
           std::ranges::all_of(text.substr(2, 9), [&](char c) {
               return upper(c) || digit(c);
           });
}

bool timestamp(std::string_view text)
{
    if (text.size() < 20 || text.size() > 30 || text[4] != '-' || text[7] != '-' ||
        text[10] != 'T' || text[13] != ':' || text[16] != ':' || text.back() != 'Z') {
        return false;
    }
    if (text.size() != 20 && (text.size() < 22 || text[19] != '.' ||
                              !std::ranges::all_of(text.substr(20, text.size() - 21), [](char c) {
                                  return c >= '0' && c <= '9';
                              }))) {
        return false;
    }
    const auto read = [&](std::size_t offset, std::size_t size) {
        int number{};
        for (const auto digit : text.substr(offset, size)) {
            if (digit < '0' || digit > '9') {
                return -1;
            }
            number = number * 10 + digit - '0';
        }
        return number;
    };
    const auto y = read(0, 4);
    const auto m = read(5, 2);
    const auto d = read(8, 2);
    const auto h = read(11, 2);
    const auto min = read(14, 2);
    const auto sec = read(17, 2);
    if (y < 1 || m < 1 || m > 12 || d < 1 || d > 31 || h < 0 || h > 23 || min < 0 || min > 59 ||
        sec < 0 || sec > 59) {
        return false;
    }
    namespace time = std::chrono;
    return time::year_month_day{
        time::year{y}, time::month{static_cast<unsigned>(m)}, time::day{static_cast<unsigned>(d)}}
        .ok();
}

template <typename Predicate>
bool optionalString(
    const json::Node& node,
    std::string_view key,
    std::optional<std::string>& result,
    Predicate valid)
{
    const auto* value = json::field(node, key);
    if (!value) {
        return true;
    }
    if (value->kind != json::Kind::String || !valid(value->text)) {
        return false;
    }
    result = value->text;
    return true;
}

/** @brief Preserve the validated number lexeme without numeric conversion. */
bool optionalNumber(
    const json::Node& node,
    std::string_view key,
    std::optional<std::string>& result)
{
    const auto* value = json::field(node, key);
    if (!value) {
        return true;
    }
    if (value->kind != json::Kind::Number || value->text.empty() || value->text.front() == '-') {
        return false;
    }
    result = value->text;
    return true;
}

auto unsignedInteger(const json::Node& node) -> std::optional<std::uint32_t>
{
    if (node.kind != json::Kind::Number || node.text.empty() || node.text.front() == '-') {
        return {};
    }
    std::uint32_t result{};
    const auto* end = node.text.data() + node.text.size();
    const auto parsed = std::from_chars(node.text.data(), end, result);
    if (parsed.ec != std::errc{} || parsed.ptr != end) {
        return {};
    }
    return result;
}

auto stockOf(const json::Node& node) -> std::expected<Stock, Error>
{
    const auto* address = fieldOf(node, "contract_address", json::Kind::String);
    const auto* symbol = fieldOf(node, "symbol", json::Kind::String);
    const auto* name = fieldOf(node, "name", json::Kind::String);
    if (!address || !symbol || !name || !printable(symbol->text, 32) ||
        !printable(name->text, 160)) {
        return std::unexpected{Error::InvalidSchema};
    }
    const auto contract = core::Address::fromHex(address->text);
    if (!contract || *contract == core::Address{core::Address::Bytes{}}) {
        return std::unexpected{Error::InvalidSchema};
    }
    Stock result{*contract, symbol->text, name->text, {}, {}, {}, {}, {}, {}, {}, {}, {}};
    if (const auto* decimals = json::field(node, "decimals")) {
        const auto count = unsignedInteger(*decimals);
        if (!count || *count > 255) {
            return std::unexpected{Error::InvalidSchema};
        }
        result.decimals = static_cast<std::uint8_t>(*count);
    }
    if (!optionalString(node, "isin", result.isin, isinSyntax) ||
        !optionalString(node, "adgm_isin", result.adgmIsin, isinSyntax) ||
        !optionalNumber(node, "total_supply", result.totalSupply) ||
        !optionalNumber(node, "multiplier", result.multiplier) ||
        !optionalNumber(node, "nav_price", result.navPrice) ||
        !optionalString(node, "nav_price_updated_at", result.navUpdatedAt, timestamp) ||
        !optionalString(node, "first_mint_date", result.firstMintDate, timestamp)) {
        return std::unexpected{Error::InvalidSchema};
    }
    if (const auto* features = json::field(node, "paused_features")) {
        if (features->kind != json::Kind::Array || features->children.size() > 64) {
            return std::unexpected{Error::InvalidSchema};
        }
        result.pausedFeatures.emplace();
        for (const auto& item : features->children) {
            const auto code = unsignedInteger(item);
            if (!code ||
                std::ranges::find(*result.pausedFeatures, *code) != result.pausedFeatures->end()) {
                return std::unexpected{Error::InvalidSchema};
            }
            result.pausedFeatures->push_back(*code);
        }
    }
    return result;
}

auto addressOf(const json::Node& node, std::string_view key) -> std::optional<core::Address>
{
    const auto* value = fieldOf(node, key, json::Kind::String);
    if (!value) {
        return {};
    }
    const auto address = core::Address::fromHex(value->text);
    if (!address || *address == core::Address{core::Address::Bytes{}}) {
        return {};
    }
    return *address;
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

bool validTokenPolicy(const TokenPolicy& policy)
{
    return policy.chainId == core::UInt256::fromDecimal("8453").value() &&
           policy.contract != core::Address{core::Address::Bytes{}};
}

}

auto decodeProtocolContracts(
    std::uint16_t status,
    std::string_view body,
    const core::UInt256& chainId) -> std::expected<ProtocolContracts, Failure>
{
    if (chainId == core::UInt256{}) {
        return std::unexpected{Failure{Error::InvalidPolicy}};
    }
    const auto root = response(status, body);
    if (!root) {
        return std::unexpected{root.error()};
    }
    const auto* rows = fieldOf(*root, "chains", json::Kind::Array);
    if (!rows) {
        if (root->kind == json::Kind::Object && root->children.empty()) {
            return std::unexpected{Failure{Error::ChainNotFound}};
        }
        return std::unexpected{Failure{Error::InvalidSchema}};
    }
    if (rows->children.size() > 64) {
        return std::unexpected{Failure{Error::SizeLimit}};
    }
    std::vector<core::UInt256> seen;
    std::optional<ProtocolContracts> selected;
    for (const auto& row : rows->children) {
        const auto* id = fieldOf(row, "chain_id", json::Kind::String);
        const auto* chain = fieldOf(row, "chain", json::Kind::String);
        const auto registry = addressOf(row, "policy_registry_address");
        const auto manager = addressOf(row, "token_supply_manager_address");
        const auto factory = addressOf(row, "token_factory_address");
        if (!id || !chain || !printable(chain->text, 128) || !registry || !manager || !factory) {
            return std::unexpected{Failure{Error::InvalidSchema}};
        }
        const auto number = core::UInt256::fromDecimal(id->text);
        if (!number || *number == core::UInt256{}) {
            return std::unexpected{Failure{Error::InvalidSchema}};
        }
        if (std::ranges::find(seen, *number) != seen.end()) {
            return std::unexpected{Failure{Error::DuplicateChain}};
        }
        seen.push_back(*number);
        if (*number == chainId) {
            selected = ProtocolContracts{*number, chain->text, *registry, *manager, *factory};
        }
    }
    if (!selected) {
        return std::unexpected{Failure{Error::ChainNotFound}};
    }
    return std::move(*selected);
}

auto decodeNavFeed(std::uint16_t status, std::string_view body, const TokenPolicy& policy)
    -> std::expected<NavFeed, Failure>
{
    if (!validTokenPolicy(policy)) {
        return std::unexpected{Failure{Error::InvalidPolicy}};
    }
    const auto root = response(status, body);
    if (!root) {
        return std::unexpected{root.error()};
    }
    const auto* rows = fieldOf(*root, "nav_feeds", json::Kind::Array);
    NavFeed result{policy, {}};
    if (!rows) {
        if (root->kind == json::Kind::Object && root->children.empty()) {
            return result;
        }
        return std::unexpected{Failure{Error::InvalidSchema}};
    }
    if (rows->children.size() > 256) {
        return std::unexpected{Failure{Error::SizeLimit}};
    }
    std::vector<core::Address> seen;
    for (const auto& row : rows->children) {
        const auto token = addressOf(row, "contract_address");
        const auto feed = addressOf(row, "nav_feed_address");
        if (!token || !feed) {
            return std::unexpected{Failure{Error::InvalidSchema}};
        }
        if (std::ranges::find(seen, *token) != seen.end()) {
            return std::unexpected{Failure{Error::DuplicateContract}};
        }
        seen.push_back(*token);
        if (*token == policy.contract) {
            result.feed = *feed;
        }
    }
    return result;
}

auto decodeTotalSupply(std::uint16_t status, std::string_view body, const TokenPolicy& policy)
    -> std::expected<TotalSupply, Failure>
{
    if (!validTokenPolicy(policy)) {
        return std::unexpected{Failure{Error::InvalidPolicy}};
    }
    const auto root = response(status, body);
    if (!root) {
        return std::unexpected{root.error()};
    }
    if (root->kind != json::Kind::Number || root->text.empty() || root->text.front() == '-') {
        return std::unexpected{Failure{Error::InvalidSchema}};
    }
    return TotalSupply{policy, root->text};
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
    if (root->kind != json::Kind::Object) {
        return std::unexpected{Failure{Error::InvalidSchema}};
    }
    Catalog result{};
    const auto* tokens = json::field(*root, "tokens");
    if (!tokens && !root->children.empty()) {
        return std::unexpected{Failure{Error::InvalidSchema}};
    }
    if (const auto* next = json::field(*root, "next_page_token")) {
        if (next->kind != json::Kind::String ||
            (!next->text.empty() && !printable(next->text, 1024))) {
            return std::unexpected{Failure{Error::InvalidSchema}};
        }
        result.nextPageToken = next->text;
    }
    if (!tokens) {
        return result;
    }
    if (tokens->kind != json::Kind::Array) {
        return std::unexpected{Failure{Error::InvalidSchema}};
    }
    if (tokens->children.size() > maximumCatalogRecords) {
        return std::unexpected{Failure{Error::SizeLimit}};
    }
    for (const auto& node : tokens->children) {
        auto stock = stockOf(node);
        if (!stock) {
            return std::unexpected{Failure{stock.error()}};
        }
        if (std::ranges::any_of(result.tokens, [&](const Stock& previous) {
                return previous.contract == stock->contract;
            })) {
            return std::unexpected{Failure{Error::DuplicateContract}};
        }
        result.tokens.push_back(std::move(*stock));
    }
    return result;
}

}
