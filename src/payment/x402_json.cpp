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

import onchain.core;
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

auto decodeSettlement(std::string_view input, const SettlementPolicy& policy)
    -> std::expected<SettlementReport, SettlementFailure>
{
    constexpr core::Address zeroAddress{core::Address::Bytes{}};
    constexpr core::Hash256 zeroHash{core::Hash256::Bytes{}};
    const auto mainnet = *core::UInt256::fromDecimal("8453");
    const auto sepolia = *core::UInt256::fromDecimal("84532");
    if ((policy.chainId != mainnet && policy.chainId != sepolia) ||
        policy.payer == zeroAddress || policy.amount == core::UInt256{}) {
        return std::unexpected{SettlementFailure{SettlementError::InvalidPolicy}};
    }
    if (input.size() > maximumMessageSize) {
        return std::unexpected{SettlementFailure{Error::SizeLimit}};
    }
    const auto root = tree::parse(input, 8, 128);
    if (!root) {
        return std::unexpected{SettlementFailure{root.error()}};
    }
    if (root->kind != Kind::Object) {
        return std::unexpected{SettlementFailure{Error::InvalidSchema}};
    }
    if (!hasOnly(*root, {"success", "network", "transaction", "payer", "amount",
                         "errorReason", "errorMessage", "extensions"})) {
        return std::unexpected{SettlementFailure{Error::UnsupportedField}};
    }
    const auto* success = field(*root, "success");
    const auto network = text(*root, "network");
    const auto transaction = text(*root, "transaction");
    if (!success || success->kind != Kind::Bool || !network || !transaction ||
        !optionalText(*root, "payer") || !optionalText(*root, "amount") ||
        !optionalText(*root, "errorReason") || !optionalText(*root, "errorMessage")) {
        return std::unexpected{SettlementFailure{Error::InvalidSchema}};
    }
    if (const auto* extensions = field(*root, "extensions")) {
        if (extensions->kind != Kind::Object) {
            return std::unexpected{SettlementFailure{Error::InvalidSchema}};
        }
        if (!extensions->children.empty()) {
            return std::unexpected{SettlementFailure{Error::UnsupportedExtensions}};
        }
    }
    if (*network != (policy.chainId == mainnet ? "eip155:8453" : "eip155:84532")) {
        return std::unexpected{SettlementFailure{SettlementError::NetworkMismatch}};
    }
    const auto reason = text(*root, "errorReason");
    const auto message = text(*root, "errorMessage");
    const auto boundedText = [](std::string_view value, std::size_t limit) {
        return !value.empty() && value.size() <= limit &&
               std::ranges::all_of(value, [](unsigned char byte) {
                   return byte >= 0x20 && byte != 0x7f;
               });
    };
    if ((reason && !boundedText(*reason, 128)) ||
        (message && !boundedText(*message, 1024))) {
        return std::unexpected{SettlementFailure{Error::InvalidSchema}};
    }
    const auto succeeded = success->text == "true";
    const auto pending = reason == "settlement_pending";
    if ((succeeded && (reason || message)) ||
        ((succeeded || pending) && transaction->empty())) {
        return std::unexpected{SettlementFailure{SettlementError::InconsistentStatus}};
    }
    SettlementReport report{
        .status = succeeded ? SettlementStatus::ReportedSuccess
                            : pending ? SettlementStatus::Pending
                                      : SettlementStatus::ReportedFailure,
        .chainId = policy.chainId};
    if (!transaction->empty()) {
        const auto hash = core::Hash256::fromHex(*transaction);
        if (!hash || *hash == zeroHash) {
            return std::unexpected{SettlementFailure{SettlementError::InvalidTransaction}};
        }
        report.transaction = *hash;
    }
    if (const auto payer = text(*root, "payer")) {
        const auto address = core::Address::fromHex(*payer);
        if (!address || *address == zeroAddress) {
            return std::unexpected{SettlementFailure{SettlementError::InvalidPayer}};
        }
        if (*address != policy.payer) {
            return std::unexpected{SettlementFailure{SettlementError::PayerMismatch}};
        }
        report.payer = *address;
    }
    if (const auto amount = text(*root, "amount")) {
        const auto exact = core::UInt256::fromDecimal(*amount);
        if (!exact) {
            return std::unexpected{SettlementFailure{SettlementError::InvalidAmount}};
        }
        if (*exact != policy.amount) {
            return std::unexpected{SettlementFailure{SettlementError::AmountMismatch}};
        }
        report.amount = *exact;
    }
    if (reason) {
        report.errorReason.emplace(*reason);
    }
    if (message) {
        report.errorMessage.emplace(*message);
    }
    return report;
}

}
