module;

#include <algorithm>
#include <array>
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
    return object.kind == Kind::Object && std::ranges::all_of(object.children, [keys](const Node& child) {
        return std::ranges::find(keys, child.key) != keys.end();
    });
}

std::optional<std::string_view> text(const Node& object, std::string_view key)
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
    if (!member || member->kind != Kind::Number || member->text.empty() || member->text.front() == '-') {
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

auto decodeOption(const Node& resource, const Node& option, std::uint32_t version,
    const Policy& policy) -> std::expected<Requirement, Failure>
{
    if (!hasOnly(resource, {"url", "description", "mimeType"}) ||
        !hasOnly(option, {"scheme", "network", "amount", "asset", "payTo", "maxTimeoutSeconds", "extra"})) {
        return std::unexpected{Failure{Error::UnsupportedField}};
    }
    const auto url = text(resource, "url");
    const auto scheme = text(option, "scheme");
    const auto network = text(option, "network");
    const auto amount = text(option, "amount");
    const auto asset = text(option, "asset");
    const auto recipient = text(option, "payTo");
    const auto timeout = integer(option, "maxTimeoutSeconds");
    const auto* extra = field(option, "extra");
    if (!url || !scheme || !network || !amount || !asset || !recipient || !timeout || !extra ||
        extra->kind != Kind::Object || !optionalText(resource, "description") ||
        !optionalText(resource, "mimeType")) {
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
    const auto result = x402::validate({.version = version,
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

auto decode(std::string_view input, const Policy& policy) -> std::expected<Requirement, Failure>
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
    if (!version || *version > std::numeric_limits<std::uint32_t>::max() || !resource ||
        resource->kind != Kind::Object || !options || options->kind != Kind::Array ||
        !optionalText(*root, "error")) {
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
    return decodeOption(*resource, option, static_cast<std::uint32_t>(*version), policy);
}

auto decodeSettlement(std::string_view input,
    const SettlementPolicy& policy) -> std::expected<SettlementReport, SettlementFailure>
{
    constexpr core::Address zeroAddress{core::Address::Bytes{}};
    constexpr core::Hash256 zeroHash{core::Hash256::Bytes{}};
    const auto mainnet = *core::UInt256::fromDecimal("8453");
    const auto sepolia = *core::UInt256::fromDecimal("84532");
    if ((policy.chainId != mainnet && policy.chainId != sepolia) || policy.payer == zeroAddress ||
        policy.amount == core::UInt256{}) {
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
    if (!hasOnly(*root, {"success", "network", "transaction", "payer", "amount", "errorReason",
                            "errorMessage", "extensions"})) {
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
        return !value.empty() && value.size() <= limit && std::ranges::all_of(value, [](unsigned char byte) {
            return byte >= 0x20 && byte != 0x7f;
        });
    };
    if ((reason && !boundedText(*reason, 128)) || (message && !boundedText(*message, 1024))) {
        return std::unexpected{SettlementFailure{Error::InvalidSchema}};
    }
    const auto succeeded = success->text == "true";
    const auto pending = reason == "settlement_pending";
    if ((succeeded && (reason || message)) || ((succeeded || pending) && transaction->empty())) {
        return std::unexpected{SettlementFailure{SettlementError::InconsistentStatus}};
    }
    SettlementReport report{.status = succeeded ? SettlementStatus::ReportedSuccess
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

auto validatePayload(
    std::string_view input, const PayloadExpectation& expected) -> std::expected<void, PayloadFailure>
{
    if (input.size() > maximumMessageSize) {
        return std::unexpected{PayloadFailure{Failure{Error::SizeLimit}}};
    }
    constexpr core::Address zeroAddress{core::Address::Bytes{}};
    constexpr core::Hash256 zeroHash{core::Hash256::Bytes{}};
    if (expected.payer == zeroAddress || expected.nonce == zeroHash ||
        expected.validBefore <= expected.validAfter) {
        return std::unexpected{PayloadFailure{PayloadError::InvalidExpectation}};
    }
    // The independent signature expectation is a wire value, not a signer.
    // Compare decoded r/s bytes and the explicit 27/28 recovery byte.
    const auto signatureParts = [zeroHash](
                                    std::string_view value) -> std::optional<std::array<core::Hash256, 2>> {
        if (value.size() != 132 || !value.starts_with("0x") ||
            (value.substr(130) != "1b" && value.substr(130) != "1B" && value.substr(130) != "1c" &&
                value.substr(130) != "1C")) {
            return std::nullopt;
        }
        const auto r = core::Hash256::fromHex(value.substr(0, 66));
        const auto s = core::Hash256::fromHex(std::string{"0x"} + std::string{value.substr(66, 64)});
        if (!r || !s || *r == zeroHash || *s == zeroHash) {
            return std::nullopt;
        }
        return std::array{*r, *s};
    };
    const auto expectedSignature = signatureParts(expected.signature);
    if (!expectedSignature) {
        return std::unexpected{PayloadFailure{PayloadError::InvalidExpectation}};
    }
    const auto root = tree::parse(input, 8, 128);
    if (!root) {
        return std::unexpected{PayloadFailure{Failure{root.error()}}};
    }
    if (root->kind != Kind::Object) {
        return std::unexpected{PayloadFailure{Failure{Error::InvalidSchema}}};
    }
    if (!hasOnly(*root, {"x402Version", "resource", "accepted", "payload", "extensions"})) {
        return std::unexpected{PayloadFailure{Failure{Error::UnsupportedField}}};
    }
    const auto version = integer(*root, "x402Version");
    const auto* resource = field(*root, "resource");
    const auto* accepted = field(*root, "accepted");
    const auto* payload = field(*root, "payload");
    if (!version || *version > std::numeric_limits<std::uint32_t>::max() || !resource ||
        resource->kind != Kind::Object || !accepted || accepted->kind != Kind::Object || !payload ||
        payload->kind != Kind::Object) {
        return std::unexpected{PayloadFailure{Failure{Error::InvalidSchema}}};
    }
    if (const auto* extensions = field(*root, "extensions")) {
        if (extensions->kind != Kind::Object) {
            return std::unexpected{PayloadFailure{Failure{Error::InvalidSchema}}};
        }
        if (!extensions->children.empty()) {
            return std::unexpected{PayloadFailure{Failure{Error::UnsupportedExtensions}}};
        }
    }
    const auto requirement =
        decodeOption(*resource, *accepted, static_cast<std::uint32_t>(*version), expected.requirement);
    if (!requirement) {
        return std::unexpected{PayloadFailure{requirement.error()}};
    }
    if (requirement->amount != expected.requirement.maximumAmount ||
        requirement->maxTimeoutSeconds != expected.requirement.maximumTimeoutSeconds) {
        return std::unexpected{PayloadFailure{PayloadError::RequirementMismatch}};
    }
    if (!hasOnly(*payload, {"signature", "authorization"})) {
        return std::unexpected{PayloadFailure{Failure{Error::UnsupportedField}}};
    }
    const auto signature = text(*payload, "signature");
    const auto* authorization = field(*payload, "authorization");
    if (!signature || !authorization || authorization->kind != Kind::Object) {
        return std::unexpected{PayloadFailure{Failure{Error::InvalidSchema}}};
    }
    if (!hasOnly(*authorization, {"from", "to", "value", "validAfter", "validBefore", "nonce"})) {
        return std::unexpected{PayloadFailure{Failure{Error::UnsupportedField}}};
    }
    const auto from = text(*authorization, "from");
    const auto to = text(*authorization, "to");
    const auto value = text(*authorization, "value");
    const auto after = text(*authorization, "validAfter");
    const auto before = text(*authorization, "validBefore");
    const auto nonce = text(*authorization, "nonce");
    if (!from || !to || !value || !after || !before || !nonce) {
        return std::unexpected{PayloadFailure{Failure{Error::InvalidSchema}}};
    }
    const auto payer = core::Address::fromHex(*from);
    const auto recipient = core::Address::fromHex(*to);
    const auto amount = core::UInt256::fromDecimal(*value);
    const auto parsedNonce = core::Hash256::fromHex(*nonce);
    const auto validAfter = core::UInt256::fromDecimal(*after);
    const auto validBefore = core::UInt256::fromDecimal(*before);
    if (!payer || !recipient || !amount || !parsedNonce || !validAfter || !validBefore) {
        return std::unexpected{PayloadFailure{PayloadError::InvalidAuthorization}};
    }
    if (*payer != expected.payer || *recipient != requirement->recipient || *amount != requirement->amount ||
        *parsedNonce != expected.nonce || *after != std::to_string(expected.validAfter) ||
        *before != std::to_string(expected.validBefore)) {
        return std::unexpected{PayloadFailure{PayloadError::AuthorizationMismatch}};
    }
    const auto parts = signatureParts(*signature);
    if (!parts) {
        return std::unexpected{PayloadFailure{PayloadError::InvalidSignature}};
    }
    if (*parts != *expectedSignature ||
        ((*signature)[131] == 'b' || (*signature)[131] == 'B') !=
            (expected.signature[131] == 'b' || expected.signature[131] == 'B')) {
        return std::unexpected{PayloadFailure{PayloadError::SignatureMismatch}};
    }
    return {};
}

}
