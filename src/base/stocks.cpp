module;

#include <algorithm>
#include <array>
#include <charconv>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

module onchain.base.stocks;

import onchain.core;
import onchain.encoding.json;
import onchain.encoding.abi;
import onchain.evm.contract;
import onchain.evm.contract.erc20;
import onchain.base.finality;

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

/** @brief JSON-validated UTF-8 descriptive text, not trusted display markup. */
bool descriptionText(std::string_view text)
{
    return !text.empty() && text.size() <= 4096 && std::ranges::all_of(text, [](unsigned char c) {
        return c == '\n' || (c >= 0x20 && c != 0x7f);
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

char upperAscii(char c)
{
    return c >= 'a' && c <= 'z' ? static_cast<char>(c - 'a' + 'A') : c;
}

bool validTicker(std::string_view ticker)
{
    const auto alnum = [](char c) {
        return (c >= '0' && c <= '9') || (upperAscii(c) >= 'A' && upperAscii(c) <= 'Z');
    };
    return !ticker.empty() && ticker.size() <= 32 && alnum(ticker.front()) &&
           alnum(ticker.back()) && ticker.find("..") == std::string_view::npos &&
           std::ranges::all_of(ticker, [&](char c) {
               return alnum(c) || c == '.' || c == '-';
           });
}

bool equalTicker(std::string_view left, std::string_view right)
{
    return std::ranges::equal(left, right, [](char a, char b) {
        return upperAscii(a) == upperAscii(b);
    });
}

bool stableLink(
    std::string_view url,
    std::string_view route,
    std::string_view ticker,
    std::string_view suffix)
{
    if (!url.starts_with(catalogUrl)) {
        return false;
    }
    url.remove_prefix(catalogUrl.size());
    if (!url.starts_with(route)) {
        return false;
    }
    url.remove_prefix(route.size());
    return equalTicker(url, ticker) ||
           (url.ends_with(suffix) &&
            equalTicker(url.substr(0, url.size() - suffix.size()), ticker));
}

bool documentPath(std::string_view url)
{
    constexpr std::string_view prefix{
        "https://www.adgm.com/globalassets/market-disclosure/content/prospectus/"};
    if (url.size() > 2048 || !url.starts_with(prefix) || !url.ends_with(".pdf")) {
        return false;
    }
    url.remove_prefix(prefix.size());
    while (!url.empty()) {
        const auto slash = url.find('/');
        const auto segment = url.substr(0, slash);
        if (segment.empty() || segment == "." || segment == ".." ||
            !std::ranges::all_of(segment, [](char c) {
                return (c >= '0' && c <= '9') || (upperAscii(c) >= 'A' && upperAscii(c) <= 'Z') ||
                       c == '-' || c == '_' || c == '.';
            })) {
            return false;
        }
        if (slash == std::string_view::npos) {
            return segment.size() > 4;
        }
        url.remove_prefix(slash + 1);
    }
    return false;
}

bool approvalDate(std::string_view date)
{
    return date.size() == 10 && timestamp(std::string{date} + "T00:00:00Z");
}

bool uuid(std::string_view value)
{
    if (value.size() != 36) {
        return false;
    }
    for (std::size_t i{}; i < value.size(); ++i) {
        const auto c = value[i];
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

/** @brief Compare already validated UTC timestamps, padding fractional seconds with zeros. */
int compareTime(std::string_view a, std::string_view b)
{
    if (const auto seconds = a.substr(0, 19).compare(b.substr(0, 19)); seconds != 0) {
        return seconds;
    }
    for (std::size_t i{20}; i < 29; ++i) {
        const auto left = i < a.size() - 1 ? a[i] : '0';
        const auto right = i < b.size() - 1 ? b[i] : '0';
        if (left != right) {
            return left < right ? -1 : 1;
        }
    }
    return 0;
}

bool matches(const CorporateAction& action, const MetadataPolicy& policy)
{
    return action.contract == policy.token.contract && equalTicker(action.symbol, policy.ticker);
}

bool validMetadataPolicy(const MetadataPolicy& policy)
{
    return validTokenPolicy(policy.token) && validTicker(policy.ticker);
}

auto actionOf(const json::Node& node) -> std::expected<CorporateAction, Error>
{
    const auto* id = fieldOf(node, "id", json::Kind::String);
    const auto* uri = fieldOf(node, "uri", json::Kind::String);
    const auto contract = addressOf(node, "contract_address");
    const auto* symbol = fieldOf(node, "symbol", json::Kind::String);
    const auto* description = fieldOf(node, "description", json::Kind::String);
    const auto* status = fieldOf(node, "status", json::Kind::String);
    const auto* announced = fieldOf(node, "announced_at", json::Kind::String);
    if (!id || !uuid(id->text) || !uri || !contract || !symbol || !validTicker(symbol->text) ||
        !description || !printable(description->text, 4096) || !status || !announced ||
        !timestamp(announced->text) ||
        uri->text != std::string{catalogUrl} + "/corporate-actions/" + id->text) {
        return std::unexpected{Error::InvalidSchema};
    }
    const bool applied = status->text == "CORPORATE_ACTION_STATUS_APPLIED";
    if (!applied && status->text != "CORPORATE_ACTION_STATUS_ANNOUNCED") {
        return std::unexpected{Error::InvalidSchema};
    }
    CorporateAction result{
        id->text,
        uri->text,
        *contract,
        symbol->text,
        description->text,
        applied ? ActionStatus::Applied : ActionStatus::Announced,
        announced->text,
        {}};
    if (!optionalString(node, "applied_at", result.appliedAt, timestamp)) {
        return std::unexpected{Error::InvalidSchema};
    }
    if (applied != result.appliedAt.has_value() ||
        (result.appliedAt && compareTime(*result.appliedAt, result.announcedAt) < 0)) {
        return std::unexpected{Error::InconsistentAction};
    }
    return result;
}

auto hashOf(const json::Node& node) -> std::optional<core::Hash256>
{
    if (node.kind != json::Kind::String) {
        return {};
    }
    const auto value = core::Hash256::fromHex(node.text);
    if (!value || *value == core::Hash256{core::Hash256::Bytes{}}) {
        return {};
    }
    return *value;
}

auto blockOf(const json::Node& node) -> std::optional<std::uint64_t>
{
    if (node.kind != json::Kind::String || node.text.empty() ||
        (node.text.size() > 1 && node.text.front() == '0') || node.text.front() < '0' ||
        node.text.front() > '9') {
        return {};
    }
    std::uint64_t value{};
    const auto* end = node.text.data() + node.text.size();
    const auto parsed = std::from_chars(node.text.data(), end, value);
    if (parsed.ec != std::errc{} || parsed.ptr != end) {
        return {};
    }
    return value;
}

template <typename T, typename Parser>
bool optionalParsed(
    const json::Node& node,
    std::string_view key,
    std::optional<T>& result,
    Parser parse)
{
    const auto* value = json::field(node, key);
    if (!value) {
        return true;
    }
    result = parse(*value);
    return result.has_value();
}

auto announcementOf(const json::Node& node) -> std::optional<Announcement>
{
    const auto* id = fieldOf(node, "announcement_id", json::Kind::String);
    const auto* description = fieldOf(node, "description", json::Kind::String);
    const auto* hash = json::field(node, "tx_hash");
    const auto* block = json::field(node, "block_number");
    const auto* time = fieldOf(node, "block_time", json::Kind::String);
    if (!id || !printable(id->text, 256) || !description || !printable(description->text, 4096) ||
        !hash || !block || !time || !timestamp(time->text)) {
        return {};
    }
    const auto transaction = hashOf(*hash);
    const auto number = blockOf(*block);
    if (!transaction || !number) {
        return {};
    }
    return Announcement{id->text, description->text, *transaction, *number, time->text};
}

}

auto decodeCorporateActions(
    std::uint16_t status,
    std::string_view body,
    const std::optional<MetadataPolicy>& policy) -> std::expected<CorporateActions, Failure>
{
    if (policy && !validMetadataPolicy(*policy)) {
        return std::unexpected{Failure{Error::InvalidPolicy}};
    }
    const auto root = response(status, body);
    if (!root) {
        return std::unexpected{root.error()};
    }
    const auto* rows = fieldOf(*root, "corporate_actions", json::Kind::Array);
    CorporateActions result{};
    if (!rows) {
        if (root->kind == json::Kind::Object && root->children.empty()) {
            return result;
        }
        return std::unexpected{Failure{Error::InvalidSchema}};
    }
    if (rows->children.size() > maximumCatalogRecords) {
        return std::unexpected{Failure{Error::SizeLimit}};
    }
    if (!optionalString(*root, "next_page_token", result.nextPageToken, [](std::string_view value) {
            return value.empty() || printable(value, 1024);
        })) {
        return std::unexpected{Failure{Error::InvalidSchema}};
    }
    for (const auto& row : rows->children) {
        auto action = actionOf(row);
        if (!action) {
            return std::unexpected{Failure{action.error()}};
        }
        if (policy && !matches(*action, *policy)) {
            return std::unexpected{Failure{Error::TokenMismatch}};
        }
        if (std::ranges::any_of(result.actions, [&](const CorporateAction& prior) {
                return prior.id == action->id;
            })) {
            return std::unexpected{Failure{Error::DuplicateAction}};
        }
        result.actions.push_back(std::move(*action));
    }
    return result;
}

auto decodeCorporateAction(std::uint16_t status, std::string_view body, const ActionPolicy& policy)
    -> std::expected<CorporateActionDetails, Failure>
{
    if (!validMetadataPolicy(policy.token) || !uuid(policy.id)) {
        return std::unexpected{Failure{Error::InvalidPolicy}};
    }
    const auto root = response(status, body);
    if (!root) {
        return std::unexpected{root.error()};
    }
    auto action = actionOf(*root);
    if (!action) {
        return std::unexpected{Failure{action.error()}};
    }
    if (action->id != policy.id) {
        return std::unexpected{Failure{Error::ActionMismatch}};
    }
    if (!matches(*action, policy.token)) {
        return std::unexpected{Failure{Error::TokenMismatch}};
    }
    CorporateActionDetails result{std::move(*action), {}, {}, {}, {}, {}, {}};
    if (!optionalNumber(*root, "multiplier_before", result.multiplierBefore) ||
        !optionalNumber(*root, "multiplier_after", result.multiplierAfter) ||
        !optionalParsed(*root, "announcement_tx_hash", result.announcementTransaction, hashOf) ||
        !optionalParsed(*root, "execution_tx_hash", result.executionTransaction, hashOf) ||
        !optionalParsed(*root, "execution_block_number", result.executionBlockNumber, blockOf)) {
        return std::unexpected{Failure{Error::InvalidSchema}};
    }
    if (result.action.status == ActionStatus::Announced &&
        (result.multiplierBefore || result.multiplierAfter || result.executionTransaction ||
         result.executionBlockNumber)) {
        return std::unexpected{Failure{Error::InconsistentAction}};
    }
    if (result.executionTransaction.has_value() != result.executionBlockNumber.has_value()) {
        return std::unexpected{Failure{Error::InconsistentAction}};
    }
    const auto* rows = fieldOf(*root, "announcements", json::Kind::Array);
    if (!rows || rows->children.empty()) {
        return std::unexpected{Failure{Error::InvalidSchema}};
    }
    if (rows->children.size() > 64) {
        return std::unexpected{Failure{Error::SizeLimit}};
    }
    for (const auto& row : rows->children) {
        auto entry = announcementOf(row);
        if (!entry) {
            return std::unexpected{Failure{Error::InvalidSchema}};
        }
        if (result.announcements.empty()) {
            if (compareTime(entry->blockTime, result.action.announcedAt) != 0 ||
                (result.announcementTransaction &&
                 entry->transaction != *result.announcementTransaction)) {
                return std::unexpected{Failure{Error::InconsistentAction}};
            }
        } else {
            const auto& prior = result.announcements.back();
            if (compareTime(entry->blockTime, prior.blockTime) < 0 ||
                entry->blockNumber < prior.blockNumber) {
                return std::unexpected{Failure{Error::InconsistentAction}};
            }
        }
        result.announcements.push_back(std::move(*entry));
    }
    return result;
}

auto decodeMetadata(std::uint16_t status, std::string_view body, const MetadataPolicy& policy)
    -> std::expected<Metadata, Failure>
{
    if (!validTokenPolicy(policy.token) || !validTicker(policy.ticker)) {
        return std::unexpected{Failure{Error::InvalidPolicy}};
    }
    const auto root = response(status, body);
    if (!root) {
        return std::unexpected{root.error()};
    }
    const auto contract = addressOf(*root, "contract_address");
    const auto* symbol = fieldOf(*root, "symbol", json::Kind::String);
    const auto* name = fieldOf(*root, "name", json::Kind::String);
    if (!contract || !symbol || !validTicker(symbol->text) || !name ||
        !printable(name->text, 160)) {
        return std::unexpected{Failure{Error::InvalidSchema}};
    }
    if (*contract != policy.token.contract || !equalTicker(symbol->text, policy.ticker)) {
        return std::unexpected{Failure{Error::TokenMismatch}};
    }
    Metadata result{policy.token, symbol->text, name->text, {}, {}, {}, {}};
    if (!optionalString(
            *root,
            "description",
            result.description,
            [](std::string_view value) {
                return descriptionText(value);
            }) ||
        !optionalString(*root, "adgm_isin", result.adgmIsin, isinSyntax) ||
        !optionalString(
            *root,
            "image",
            result.image,
            [&](std::string_view value) {
                return stableLink(value, "/images/", policy.ticker, ".png");
            }) ||
        !optionalString(*root, "prospectus_url", result.prospectusUrl, [&](std::string_view value) {
            return stableLink(value, "/prospectus/", policy.ticker, ".pdf");
        })) {
        return std::unexpected{Failure{Error::InvalidSchema}};
    }
    return result;
}

auto decodeProspectuses(std::uint16_t status, std::string_view body)
    -> std::expected<Prospectuses, Failure>
{
    const auto root = response(status, body);
    if (!root) {
        return std::unexpected{root.error()};
    }
    const auto* rows = fieldOf(*root, "prospectuses", json::Kind::Array);
    Prospectuses result{};
    if (!rows) {
        if (root->kind == json::Kind::Object && root->children.empty()) {
            return result;
        }
        return std::unexpected{Failure{Error::InvalidSchema}};
    }
    if (rows->children.size() > 512) {
        return std::unexpected{Failure{Error::SizeLimit}};
    }
    for (const auto& row : rows->children) {
        const auto* ticker = fieldOf(row, "ticker", json::Kind::String);
        const auto* documents = fieldOf(row, "documents", json::Kind::Array);
        if (!ticker || !validTicker(ticker->text) ||
            !std::ranges::all_of(
                ticker->text,
                [](char c) {
                    return c == upperAscii(c);
                }) ||
            !documents || documents->children.empty()) {
            return std::unexpected{Failure{Error::InvalidSchema}};
        }
        if (documents->children.size() > 32) {
            return std::unexpected{Failure{Error::SizeLimit}};
        }
        if (std::ranges::any_of(result.entries, [&](const ProspectusEntry& entry) {
                return entry.ticker == ticker->text;
            })) {
            return std::unexpected{Failure{Error::DuplicateTicker}};
        }
        ProspectusEntry entry{ticker->text, {}, {}};
        if (!optionalString(row, "isin", entry.isin, isinSyntax)) {
            return std::unexpected{Failure{Error::InvalidSchema}};
        }
        for (const auto& document : documents->children) {
            const auto* type = fieldOf(document, "type", json::Kind::String);
            const auto* date = fieldOf(document, "approval_date", json::Kind::String);
            const auto* url = fieldOf(document, "url", json::Kind::String);
            if (!type || (type->text != "primary" && type->text != "supplementary") || !date ||
                !approvalDate(date->text) || !url || !documentPath(url->text)) {
                return std::unexpected{Failure{Error::InvalidSchema}};
            }
            const auto documentType =
                type->text == "primary" ? DocumentType::Primary : DocumentType::Supplementary;
            const auto prior =
                std::ranges::find_if(entry.documents, [&](const ProspectusDocument& item) {
                    return item.url == url->text;
                });
            if (prior != entry.documents.end()) {
                if (prior->type != documentType || prior->approvalDate != date->text) {
                    return std::unexpected{Failure{Error::DuplicateDocument}};
                }
                continue;
            }
            entry.documents.push_back({documentType, date->text, url->text});
        }
        result.entries.push_back(std::move(entry));
    }
    return result;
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

auto toAtomicSupply(const TotalSupply& supply, std::uint8_t decimals)
    -> std::expected<core::UInt256, SupplyConversionError>
{
    if (!validTokenPolicy(supply.token)) {
        return std::unexpected{SupplyConversionError::InvalidPolicy};
    }
    const std::string_view number{supply.normalized};
    if (number.size() > 512) {
        return std::unexpected{SupplyConversionError::SizeLimit};
    }
    const auto digit = [](char c) {
        return c >= '0' && c <= '9';
    };
    if (number.empty() || !digit(number.front())) {
        return std::unexpected{SupplyConversionError::InvalidNumber};
    }
    std::size_t cursor{};
    std::string digits;
    while (cursor < number.size() && digit(number[cursor])) {
        digits += number[cursor++];
    }
    if (digits.size() > 1 && digits.front() == '0') {
        return std::unexpected{SupplyConversionError::InvalidNumber};
    }
    int fraction{};
    if (cursor < number.size() && number[cursor] == '.') {
        ++cursor;
        while (cursor < number.size() && digit(number[cursor])) {
            digits += number[cursor++];
            ++fraction;
        }
        if (fraction == 0) {
            return std::unexpected{SupplyConversionError::InvalidNumber};
        }
    }
    int exponent{};
    if (cursor < number.size() && (number[cursor] == 'e' || number[cursor] == 'E')) {
        ++cursor;
        bool negative{};
        if (cursor < number.size() && (number[cursor] == '+' || number[cursor] == '-')) {
            negative = number[cursor++] == '-';
        }
        const auto start = cursor;
        while (cursor < number.size() && digit(number[cursor])) {
            // Beyond 1024, the result is necessarily overflow or sub-atomic
            // for any nonzero mantissa under the stated input/precision bounds.
            exponent = std::min(1024, exponent * 10 + number[cursor++] - '0');
        }
        if (cursor == start) {
            return std::unexpected{SupplyConversionError::InvalidNumber};
        }
        if (negative) {
            exponent = -exponent;
        }
    }
    if (cursor != number.size()) {
        return std::unexpected{SupplyConversionError::InvalidNumber};
    }
    const auto first = digits.find_first_not_of('0');
    if (first == std::string::npos) {
        return core::UInt256{};
    }
    digits.erase(0, first);
    const int shift = exponent + static_cast<int>(decimals) - fraction;
    if (shift < 0) {
        const auto remove = static_cast<std::size_t>(-shift);
        if (remove >= digits.size() ||
            !std::ranges::all_of(
                std::string_view{digits}.substr(digits.size() - remove), [](char c) {
                    return c == '0';
                })) {
            return std::unexpected{SupplyConversionError::FractionalAtomicUnit};
        }
        digits.resize(digits.size() - remove);
    } else {
        const auto append = static_cast<std::size_t>(shift);
        if (digits.size() > 78 || append > 78 - digits.size()) {
            return std::unexpected{SupplyConversionError::Overflow};
        }
        digits.append(append, '0');
    }
    const auto value = core::UInt256::fromDecimal(digits);
    if (!value) {
        return std::unexpected{SupplyConversionError::Overflow};
    }
    return *value;
}

auto prepareSupplyRead(const SupplyReadPolicy& policy, const base::finality::BlockPosition& block)
    -> std::expected<SupplyReadPlan, SupplyReadFailure>
{
    namespace contract = evm::contract;
    namespace erc20 = contract::erc20;
    if (!validTokenPolicy(policy.token)) {
        return std::unexpected{SupplyReadFailure{SupplyReadError::InvalidPolicy}};
    }
    if (block.chainId != policy.token.chainId ||
        block.hash == core::Hash256{core::Hash256::Bytes{}}) {
        return std::unexpected{SupplyReadFailure{SupplyReadError::InvalidBlock}};
    }
    const contract::Target target{policy.token.chainId, policy.token.contract};
    auto decimals = erc20::decimals(target);
    if (!decimals) {
        return std::unexpected{SupplyReadFailure{decimals.error()}};
    }
    auto supply = erc20::totalSupply(target);
    if (!supply) {
        return std::unexpected{SupplyReadFailure{supply.error()}};
    }
    return SupplyReadPlan{
        {{SupplyReadMethod::Decimals, std::move(*decimals), block},
         {SupplyReadMethod::TotalSupply, std::move(*supply), block}}};
}

auto confirmSupplyRead(
    const SupplyReadPolicy& policy,
    const base::finality::BlockPosition& block,
    std::span<const SupplyReadReply> replies)
    -> std::expected<SupplyChainObservation, SupplyReadFailure>
{
    namespace erc20 = evm::contract::erc20;
    const auto plan = prepareSupplyRead(policy, block);
    if (!plan) {
        return std::unexpected{plan.error()};
    }
    if (replies.size() != plan->size()) {
        return std::unexpected{SupplyReadFailure{SupplyReadError::ObservationMismatch}};
    }
    for (std::size_t i{}; i < plan->size(); ++i) {
        const auto& expected = (*plan)[i];
        const auto& observed = replies[i].read;
        if (observed.method != expected.method || observed.block != expected.block ||
            observed.call.target.chainId != expected.call.target.chainId ||
            observed.call.target.address != expected.call.target.address ||
            observed.call.calldata != expected.call.calldata) {
            return std::unexpected{SupplyReadFailure{SupplyReadError::ObservationMismatch}};
        }
    }
    const auto decimals = erc20::decodeDecimals(replies[0].data);
    if (!decimals) {
        return std::unexpected{SupplyReadFailure{decimals.error()}};
    }
    if (*decimals != policy.decimals) {
        return std::unexpected{SupplyReadFailure{SupplyReadError::DecimalsMismatch}};
    }
    const auto supply = erc20::decodeAmount(replies[1].data);
    if (!supply) {
        return std::unexpected{SupplyReadFailure{supply.error()}};
    }
    return SupplyChainObservation{policy.token, block, *decimals, *supply};
}

auto compareSupplyRead(
    std::uint16_t status,
    std::string_view body,
    const SupplyReadPolicy& policy,
    const base::finality::BlockPosition& block,
    std::span<const SupplyReadReply> replies) -> std::expected<SupplyComparison, SupplyReadFailure>
{
    const auto observed = confirmSupplyRead(policy, block, replies);
    if (!observed) {
        return std::unexpected{observed.error()};
    }
    auto reported = decodeTotalSupply(status, body, policy.token);
    if (!reported) {
        return std::unexpected{SupplyReadFailure{reported.error()}};
    }
    const auto atomic = toAtomicSupply(*reported, observed->decimals);
    if (!atomic) {
        return std::unexpected{SupplyReadFailure{atomic.error()}};
    }
    return SupplyComparison{
        std::move(*reported), *atomic, *observed, *atomic == observed->totalSupply};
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

namespace {

template <
    typename Sequence,
    typename SequenceError,
    typename Input,
    typename Decode,
    typename SequenceRows,
    typename PageRows,
    typename Identity>
auto decodeSequence(
    std::span<const Input> pages,
    std::size_t pageLimit,
    Decode decode,
    SequenceRows sequenceRows,
    PageRows pageRows,
    Identity identity,
    SequenceError duplicate) -> std::expected<Sequence, std::variant<Failure, SequenceError>>
{
    using SequenceFailure = std::variant<Failure, SequenceError>;
    if (pages.empty() || pages.size() > pageLimit) {
        return std::unexpected{SequenceFailure{SequenceError::PageLimit}};
    }
    Sequence result{{}, {}, 0};
    std::vector<std::string> cursors;
    for (const auto& page : pages) {
        if (result.pageCount == 0 ? !page.requestCursor.empty()
                                  : (!result.nextPageToken || result.nextPageToken->empty() ||
                                     page.requestCursor != *result.nextPageToken)) {
            return std::unexpected{SequenceFailure{SequenceError::CursorMismatch}};
        }
        auto decoded = decode(page.status, page.body);
        if (!decoded) {
            return std::unexpected{SequenceFailure{decoded.error()}};
        }
        if (decoded->nextPageToken && !decoded->nextPageToken->empty()) {
            if (std::ranges::find(cursors, *decoded->nextPageToken) != cursors.end()) {
                return std::unexpected{SequenceFailure{SequenceError::RepeatedCursor}};
            }
            cursors.push_back(*decoded->nextPageToken);
        }
        auto& records = result.*sequenceRows;
        for (auto& record : (*decoded).*pageRows) {
            if (std::ranges::any_of(records, [&](const auto& prior) {
                    return prior.*identity == record.*identity;
                })) {
                return std::unexpected{SequenceFailure{duplicate}};
            }
            records.push_back(std::move(record));
        }
        result.nextPageToken = std::move(decoded->nextPageToken);
        ++result.pageCount;
    }
    return result;
}

}

auto decodeCatalogSequence(std::span<const CatalogPageInput> pages)
    -> std::expected<CatalogSequence, CatalogSequenceFailure>
{
    return decodeSequence<CatalogSequence>(
        pages,
        maximumCatalogPages,
        decodeCatalog,
        &CatalogSequence::tokens,
        &Catalog::tokens,
        &Stock::contract,
        CatalogSequenceError::DuplicateContract);
}

auto decodeCorporateActionSequence(
    std::span<const CorporateActionPageInput> pages,
    const std::optional<MetadataPolicy>& policy)
    -> std::expected<CorporateActionSequence, CorporateActionSequenceFailure>
{
    return decodeSequence<CorporateActionSequence>(
        pages,
        maximumCorporateActionPages,
        [&](std::uint16_t status, std::string_view body) {
            return decodeCorporateActions(status, body, policy);
        },
        &CorporateActionSequence::actions,
        &CorporateActions::actions,
        &CorporateAction::id,
        CorporateActionSequenceError::DuplicateAction);
}

namespace {

constexpr std::string_view baseTarget{"/v1/tokenized-stocks"};

constexpr std::size_t maximumReadTarget{2048};

auto escapedCursor(std::string_view cursor) -> std::string
{
    constexpr std::string_view hex{"0123456789ABCDEF"};
    std::string result;
    result.reserve(cursor.size());
    for (const auto c : cursor) {
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
            c == '-' || c == '.' || c == '_' || c == '~') {
            result += c;
        } else {
            const auto byte = static_cast<unsigned char>(c);
            result += '%';
            result += hex[byte >> 4];
            result += hex[byte & 15];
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

AssetReadRequest::AssetReadRequest(AssetKind kind, const MetadataPolicy& policy, std::string target)
    : m_kind{kind}, m_token{policy.token}, m_ticker{policy.ticker}, m_target(std::move(target))
{
}

auto AssetReadRequest::create(AssetKind kind, const MetadataPolicy& policy)
    -> std::expected<AssetReadRequest, AssetError>
{
    if (!validMetadataPolicy(policy)) {
        return std::unexpected{AssetError::InvalidPolicy};
    }
    switch (kind) {
    case AssetKind::Icon:
        return AssetReadRequest{
            kind, policy, std::string{baseTarget} + "/images/" + std::string{policy.ticker}};
    case AssetKind::Prospectus:
        return AssetReadRequest{
            kind, policy, std::string{baseTarget} + "/prospectus/" + std::string{policy.ticker}};
    }
    return std::unexpected{AssetError::InvalidPolicy};
}

auto AssetReadRequest::target() const& noexcept -> std::string_view
{
    return m_target;
}

auto AssetReadRequest::correlate(std::uint16_t status, std::span<const std::string_view> locations)
    const -> std::expected<AssetObservation, AssetError>
{
    if (status == 302) {
        if (locations.size() != 1) {
            return std::unexpected{AssetError::InvalidLocation};
        }
        const auto location = locations.front();
        const bool valid = m_kind == AssetKind::Prospectus
                               ? documentPath(location)
                               : location.starts_with("https://") && location.size() > 8 &&
                                     printable(location, 2048) &&
                                     location.find(' ') == std::string_view::npos;
        if (!valid) {
            return std::unexpected{AssetError::InvalidLocation};
        }
        return AssetObservation{AssetRedirect{m_token, m_ticker, m_kind, std::string{location}}};
    }
    if (!locations.empty()) {
        return std::unexpected{AssetError::UnexpectedLocation};
    }
    if (status == 404) {
        return AssetObservation{AssetUnavailable::NotFound};
    }
    if (status == 400 && m_kind == AssetKind::Prospectus) {
        return AssetObservation{AssetUnavailable::InvalidTicker};
    }
    if (status == 503 && m_kind == AssetKind::Icon) {
        return AssetObservation{AssetUnavailable::TemporarilyUnavailable};
    }
    return std::unexpected{AssetError::UnsupportedStatus};
}

ReadRequest::ReadRequest(Kind kind, std::string target)
    : m_kind{kind}, m_baseTarget{target}, m_target(std::move(target))
{
}

auto ReadRequest::catalog(std::uint16_t pageSize, bool includeZeroSupply)
    -> std::expected<ReadRequest, Failure>
{
    if (pageSize == 0 || pageSize > maximumCatalogRecords) {
        return std::unexpected{Failure{Error::InvalidPolicy}};
    }
    return ReadRequest{
        Kind::Catalog,
        std::string{baseTarget} + "?page_size=" + std::to_string(pageSize) +
            "&include_zero_supply=" + (includeZeroSupply ? "true" : "false")};
}

auto ReadRequest::protocol(const core::UInt256& chainId) -> std::expected<ReadRequest, Failure>
{
    if (chainId == core::UInt256{}) {
        return std::unexpected{Failure{Error::InvalidPolicy}};
    }
    ReadRequest result{Kind::Protocol, std::string{baseTarget} + "/chains"};
    result.m_chain = chainId;
    return result;
}

auto ReadRequest::navFeed(const TokenPolicy& policy) -> std::expected<ReadRequest, Failure>
{
    if (!validTokenPolicy(policy)) {
        return std::unexpected{Failure{Error::InvalidPolicy}};
    }
    ReadRequest result{Kind::NavFeed, std::string{baseTarget} + "/nav-feeds"};
    result.m_token = policy;
    return result;
}

auto ReadRequest::supply(const TokenPolicy& policy) -> std::expected<ReadRequest, Failure>
{
    if (!validTokenPolicy(policy)) {
        return std::unexpected{Failure{Error::InvalidPolicy}};
    }
    ReadRequest result{
        Kind::Supply, std::string{baseTarget} + "/total-supply/" + policy.contract.toHex()};
    result.m_token = policy;
    return result;
}

auto ReadRequest::metadata(const MetadataPolicy& policy) -> std::expected<ReadRequest, Failure>
{
    if (!validMetadataPolicy(policy)) {
        return std::unexpected{Failure{Error::InvalidPolicy}};
    }
    ReadRequest result{
        Kind::Metadata, std::string{baseTarget} + "/metadata/" + std::string{policy.ticker}};
    result.m_token = policy.token;
    result.m_ticker = policy.ticker;
    return result;
}

auto ReadRequest::prospectuses() -> ReadRequest
{
    return ReadRequest{Kind::Prospectuses, std::string{baseTarget} + "/prospectuses"};
}

auto ReadRequest::actions(std::uint16_t pageSize, const std::optional<MetadataPolicy>& policy)
    -> std::expected<ReadRequest, Failure>
{
    if (pageSize == 0 || pageSize > maximumCatalogRecords ||
        (policy && !validMetadataPolicy(*policy))) {
        return std::unexpected{Failure{Error::InvalidPolicy}};
    }
    auto target =
        std::string{baseTarget} + "/corporate-actions?page_size=" + std::to_string(pageSize);
    if (policy) {
        target += "&ticker=";
        target += policy->ticker;
    }
    ReadRequest result{Kind::Actions, std::move(target)};
    if (policy) {
        result.m_token = policy->token;
        result.m_ticker = policy->ticker;
    }
    return result;
}

auto ReadRequest::action(const ActionPolicy& policy) -> std::expected<ReadRequest, Failure>
{
    if (!validMetadataPolicy(policy.token) || !uuid(policy.id)) {
        return std::unexpected{Failure{Error::InvalidPolicy}};
    }
    ReadRequest result{
        Kind::Action, std::string{baseTarget} + "/corporate-actions/" + std::string{policy.id}};
    result.m_token = policy.token.token;
    result.m_ticker = policy.token.ticker;
    result.m_id = policy.id;
    return result;
}

auto ReadRequest::target() const& noexcept -> std::string_view
{
    return m_target;
}

auto ReadRequest::nextPage(std::string_view cursor) const -> std::expected<ReadRequest, Failure>
{
    if ((m_kind != Kind::Catalog && m_kind != Kind::Actions) || !printable(cursor, 1024)) {
        return std::unexpected{Failure{Error::InvalidPolicy}};
    }
    auto target = m_baseTarget + "&page_token=" + escapedCursor(cursor);
    if (target.size() > maximumReadTarget) {
        return std::unexpected{Failure{Error::SizeLimit}};
    }
    auto result = *this;
    result.m_target = std::move(target);
    return result;
}

auto ReadRequest::correlate(std::uint16_t status, std::string_view body) const
    -> std::expected<ReadResult, Failure>
{
    switch (m_kind) {
    case Kind::Catalog:
        return readResult(decodeCatalog(status, body));
    case Kind::Protocol:
        return readResult(decodeProtocolContracts(status, body, *m_chain));
    case Kind::NavFeed:
        return readResult(decodeNavFeed(status, body, *m_token));
    case Kind::Supply:
        return readResult(decodeTotalSupply(status, body, *m_token));
    case Kind::Metadata:
        return readResult(decodeMetadata(status, body, MetadataPolicy{*m_token, m_ticker}));
    case Kind::Prospectuses:
        return readResult(decodeProspectuses(status, body));
    case Kind::Actions:
        return readResult(decodeCorporateActions(
            status,
            body,
            m_token ? std::optional{MetadataPolicy{*m_token, m_ticker}} : std::nullopt));
    case Kind::Action:
        return readResult(decodeCorporateAction(
            status, body, ActionPolicy{MetadataPolicy{*m_token, m_ticker}, m_id}));
    }
    return std::unexpected{Failure{Error::InvalidPolicy}};
}

}
