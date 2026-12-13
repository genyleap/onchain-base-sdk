module;

#include <algorithm>
#include <charconv>
#include <cstdint>
#include <expected>
#include <initializer_list>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <variant>
#include <vector>

module onchain.payment.x402.json;

import onchain.encoding.json;
import onchain.payment.x402;

namespace onchain::payment::x402::json {

namespace {

namespace tree = encoding::json;

using tree::Kind;

using tree::Node;

using tree::field;

bool hasOnly(const Node& object, std::initializer_list<std::string_view> keys)
{
    return object.kind == Kind::Object &&
           std::ranges::all_of(object.children, [keys](const Node& child) {
               return std::ranges::find(keys, child.key) != keys.end();
           });
}

auto text(const Node& object, std::string_view key) -> std::optional<std::string_view>
{
    const auto* member = field(object, key);
    if (!member || member->kind != Kind::String) {
        return std::nullopt;
    }
    return std::string_view{member->text};
}

bool optionalText(const Node& object, std::string_view key)
{
    return !field(object, key) || text(object, key).has_value();
}

auto integer(const Node& object, std::string_view key) -> std::optional<std::uint64_t>
{
    const auto* member = field(object, key);
    if (!member || member->kind != Kind::Number || member->text.empty() ||
        member->text.front() == '-') {
        return std::nullopt;
    }
    std::uint64_t value{};
    const auto* end = member->text.data() + member->text.size();
    const auto [last, error] = std::from_chars(member->text.data(), end, value);
    if (error != std::errc{} || last != end) {
        return std::nullopt;
    }
    return value;
}

}

auto decode(std::string_view input, const Policy& policy)
    -> std::expected<Requirement, Failure>
{
    if (input.size() > maximumMessageSize) {
        return std::unexpected{Failure{Error::SizeLimit}};
    }
    const auto root = tree::parse(input, 8, 128);
    if (!root) {
        return std::unexpected{Failure{root.error()}};
    }
    if (root->kind != Kind::Object) {
        return std::unexpected{Failure{Error::InvalidSchema}};
    }
    if (!hasOnly(*root, {"x402Version", "error", "resource", "accepts", "extensions"})) {
        return std::unexpected{Failure{Error::UnsupportedField}};
    }
    const auto version = integer(*root, "x402Version");
    const auto* resource = field(*root, "resource");
    const auto* options = field(*root, "accepts");
    if (!version || *version > std::numeric_limits<std::uint32_t>::max() ||
        !resource || resource->kind != Kind::Object || !options ||
        options->kind != Kind::Array || !optionalText(*root, "error")) {
        return std::unexpected{Failure{Error::InvalidSchema}};
    }
    if (const auto* extensions = field(*root, "extensions")) {
        if (extensions->kind != Kind::Object) {
            return std::unexpected{Failure{Error::InvalidSchema}};
        }
        if (!extensions->children.empty()) {
            return std::unexpected{Failure{Error::UnsupportedExtensions}};
        }
    }
    if (options->children.size() != 1) {
        return std::unexpected{Failure{Error::UnsupportedOptions}};
    }
    const auto& option = options->children.front();
    if (option.kind != Kind::Object) {
        return std::unexpected{Failure{Error::InvalidSchema}};
    }
    if (!hasOnly(*resource, {"url", "description", "mimeType"}) ||
        !hasOnly(option, {"scheme", "network", "amount", "asset", "payTo",
                          "maxTimeoutSeconds", "extra"})) {
        return std::unexpected{Failure{Error::UnsupportedField}};
    }
    const auto url = text(*resource, "url");
    const auto scheme = text(option, "scheme");
    const auto network = text(option, "network");
    const auto amount = text(option, "amount");
    const auto asset = text(option, "asset");
    const auto recipient = text(option, "payTo");
    const auto timeout = integer(option, "maxTimeoutSeconds");
    const auto* extra = field(option, "extra");
    if (!url || !scheme || !network || !amount || !asset || !recipient || !timeout ||
        !extra || extra->kind != Kind::Object || !optionalText(*resource, "description") ||
        !optionalText(*resource, "mimeType")) {
        return std::unexpected{Failure{Error::InvalidSchema}};
    }
    if (!hasOnly(*extra, {"name", "version", "assetTransferMethod", "paymentFlow"})) {
        return std::unexpected{Failure{Error::UnsupportedField}};
    }
    const auto name = text(*extra, "name");
    const auto domainVersion = text(*extra, "version");
    if (!name || !domainVersion || !optionalText(*extra, "assetTransferMethod") ||
        !optionalText(*extra, "paymentFlow")) {
        return std::unexpected{Failure{Error::InvalidSchema}};
    }
    const auto result = x402::validate(
        {.version = static_cast<std::uint32_t>(*version),
         .resource = *url,
         .scheme = *scheme,
         .network = *network,
         .amount = *amount,
         .asset = *asset,
         .payTo = *recipient,
         .maxTimeoutSeconds = *timeout,
         .assetTransferMethod = text(*extra, "assetTransferMethod"),
         .paymentFlow = text(*extra, "paymentFlow"),
         .domainName = *name,
         .domainVersion = *domainVersion},
        policy);
    if (!result) {
        return std::unexpected{Failure{result.error()}};
    }
    return *result;
}

}
