module;

#include <algorithm>
#include <array>
#include <charconv>
#include <chrono>
#include <optional>
#include <span>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <string>
#include <string_view>
#include <variant>
#include <utility>

module onchain.identity.verify;

import onchain.core;
import onchain.crypto;
import onchain.identity.siwe;
import onchain.identity.siwe.challenge;
import onchain.identity.siwe.account;
import onchain.base.finality;
import onchain.encoding.json;
import onchain.encoding.abi;
import onchain.evm.contract;

namespace onchain::identity::verify {

namespace {

namespace json = encoding::json;

constexpr std::size_t maximumActionSize{128};

constexpr std::size_t maximumTokenSize{4096};

bool validAction(std::string_view action)
{
    return !action.empty() && action.size() <= maximumActionSize &&
           std::ranges::all_of(action, [](char value) {
               return (value >= 'a' && value <= 'z') || (value >= '0' && value <= '9') ||
                      value == '_';
           });
}

constexpr std::size_t maximumTraits{8};

auto providerName(Provider provider) -> std::string_view
{
    switch (provider) {
    case Provider::X:
        return "x";
    case Provider::Coinbase:
        return "coinbase";
    case Provider::Instagram:
        return "instagram";
    case Provider::TikTok:
        return "tiktok";
    }
    return {};
}

auto operationName(Operation operation) -> std::string_view
{
    switch (operation) {
    case Operation::Equal:
        return "eq";
    case Operation::Greater:
        return "gt";
    case Operation::GreaterEqual:
        return "gte";
    case Operation::Less:
        return "lt";
    case Operation::LessEqual:
        return "lte";
    case Operation::In:
        return "in";
    }
    return {};
}

bool validTextTrait(std::string_view value)
{
    constexpr std::size_t maximumTextSize{128};
    return !value.empty() && value.size() <= maximumTextSize &&
           std::ranges::all_of(value, [](char c) {
               return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
                      c == '-' || c == '.' || c == '_' || c == '~';
           });
}

bool validVerificationType(const Trait& trait)
{
    constexpr std::array<std::string_view, 4> types{"blue", "government", "business", "none"};
    if (trait.operation == Operation::Equal) {
        return std::ranges::find(types, trait.value) != types.end();
    }
    if (trait.operation != Operation::In || trait.value.empty() || trait.value.size() > 29) {
        return false;
    }
    std::array<bool, types.size()> seen{};
    auto remaining = trait.value;
    while (true) {
        const auto comma = remaining.find(',');
        const auto value = remaining.substr(0, comma);
        const auto found = std::ranges::find(types, value);
        if (found == types.end()) {
            return false;
        }
        const auto index = static_cast<std::size_t>(found - types.begin());
        if (seen[index]) {
            return false;
        }
        seen[index] = true;
        if (comma == std::string_view::npos) {
            return true;
        }
        remaining.remove_prefix(comma + 1);
    }
}

bool validTrait(Provider provider, const Trait& trait)
{
    const bool boolean = (provider == Provider::X && trait.name == "verified") ||
                         (provider == Provider::Coinbase && (trait.name == "coinbase_one_active" ||
                                                             trait.name == "coinbase_one_billed"));
    if (boolean) {
        return trait.operation == Operation::Equal &&
               (trait.value == "true" || trait.value == "false");
    }
    if (provider == Provider::X && trait.name == "verified_type") {
        return validVerificationType(trait);
    }
    const bool text =
        (provider == Provider::Instagram &&
         (trait.name == "username" || trait.name == "instagram_id")) ||
        (provider == Provider::TikTok &&
         (trait.name == "open_id" || trait.name == "union_id" || trait.name == "display_name"));
    if (text) {
        return trait.operation == Operation::Equal && validTextTrait(trait.value);
    }
    const bool integer = (provider == Provider::X && trait.name == "followers") ||
                         (provider == Provider::Instagram && trait.name == "followers_count") ||
                         (provider == Provider::TikTok &&
                          (trait.name == "follower_count" || trait.name == "following_count" ||
                           trait.name == "likes_count" || trait.name == "video_count"));
    return integer && trait.operation != Operation::In && !operationName(trait.operation).empty() &&
           trait.value.size() <= 20 && core::UInt256::fromDecimal(trait.value).has_value();
}

bool validToken(std::string_view token)
{
    return !token.empty() && token.size() <= maximumTokenSize &&
           std::ranges::all_of(token, [](char value) {
               return value >= '!' && value <= '~';
           });
}

auto stringField(const json::Node& object, std::string_view key) -> const json::Node*
{
    const auto* value = json::field(object, key);
    return value && value->kind == json::Kind::String ? value : nullptr;
}

void appendJsonString(std::string& output, std::string_view value)
{
    constexpr std::string_view hex{"0123456789abcdef"};
    output += '"';
    for (const auto character : value) {
        const auto byte = static_cast<unsigned char>(character);
        if (character == '"' || character == '\\') {
            output += '\\';
            output += character;
        } else if (byte < 0x20) {
            output += "\\u00";
            output += hex[byte >> 4];
            output += hex[byte & 15];
        } else {
            output += character;
        }
    }
    output += '"';
}

auto signatureHex(const crypto::Signature& signature) -> std::string
{
    constexpr std::string_view hex{"0123456789abcdef"};
    std::string result{"0x"};
    result.reserve(132);
    const auto append = [&](std::uint8_t value) {
        result += hex[value >> 4];
        result += hex[value & 15];
    };
    for (const auto byte : signature.bytes()) {
        append(byte);
    }
    append(static_cast<std::uint8_t>(27 + signature.parity()));
    return result;
}

}

namespace {

struct ParsedOnchain final {
    OnchainObservation observation;
    core::Hash256 identityHash;
    std::array<std::uint8_t, 65> signature;
};

auto parseOnchain(
    std::uint16_t status,
    std::string_view body,
    const OnchainInspectionPolicy& policy) -> std::expected<ParsedOnchain, OnchainInspectionFailure>
{
    using E = OnchainInspectionError;
    constexpr std::uint64_t maximumExpiration{(std::uint64_t{1} << 40) - 1};
    if (policy.chainId != 84532 || policy.nowUnixSeconds == 0 ||
        policy.nowUnixSeconds > maximumExpiration || policy.maximumRemainingSeconds == 0 ||
        policy.maximumRemainingSeconds > 3600) {
        return std::unexpected{OnchainInspectionFailure{E::InvalidPolicy}};
    }
    if (body.size() > maximumResponseSize) {
        return std::unexpected{OnchainInspectionFailure{E::SizeLimit}};
    }
    if (status != 200) {
        return std::unexpected{OnchainInspectionFailure{E::UnsupportedStatus}};
    }
    const auto object = json::parse(body, 4, 16);
    if (!object) {
        return std::unexpected{OnchainInspectionFailure{object.error()}};
    }
    const auto* identity = stringField(*object, "identityHash");
    const auto* signature = stringField(*object, "signature");
    const auto* expiration = json::field(*object, "expiration");
    const auto hex = [](std::string_view value, std::size_t bytes) {
        return value.size() == 2 + bytes * 2 && value.starts_with("0x") &&
               std::ranges::all_of(value.substr(2), [](char c) {
                   return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') ||
                          (c >= 'A' && c <= 'F');
               });
    };
    if (object->kind != json::Kind::Object || object->children.size() != 3 || !identity ||
        !hex(identity->text, 32) ||
        std::ranges::all_of(
            std::string_view{identity->text}.substr(2),
            [](char c) {
                return c == '0';
            }) ||
        !signature || !hex(signature->text, 65) || !expiration ||
        expiration->kind != json::Kind::Number) {
        return std::unexpected{OnchainInspectionFailure{E::InvalidSchema}};
    }
    std::uint64_t seconds{};
    const auto* end = expiration->text.data() + expiration->text.size();
    const auto parsed = std::from_chars(expiration->text.data(), end, seconds);
    if (parsed.ec != std::errc{} || parsed.ptr != end || seconds > maximumExpiration) {
        return std::unexpected{OnchainInspectionFailure{E::InvalidSchema}};
    }
    if (seconds <= policy.nowUnixSeconds) {
        return std::unexpected{OnchainInspectionFailure{E::Expired}};
    }
    const auto remaining = seconds - policy.nowUnixSeconds;
    if (remaining > policy.maximumRemainingSeconds) {
        return std::unexpected{OnchainInspectionFailure{E::LifetimeExceeded}};
    }
    const auto nibble = [](char c) {
        if (c >= '0' && c <= '9') {
            return c - '0';
        }
        return c >= 'a' ? c - 'a' + 10 : c - 'A' + 10;
    };
    std::array<std::uint8_t, 65> bytes{};
    for (std::size_t i{}; i < bytes.size(); ++i) {
        bytes[i] = static_cast<std::uint8_t>(
            nibble(signature->text[2 + i * 2]) * 16 + nibble(signature->text[3 + i * 2]));
    }
    return ParsedOnchain{
        {seconds, remaining}, core::Hash256::fromHex(identity->text).value(), bytes};
}

struct CheckedRegistry final {
    ParsedOnchain attestation;
    RegistryRead read;
    base::finality::Status finality;
};

auto checkedRegistry(
    std::uint16_t status,
    std::string_view body,
    const RegistryPolicy& policy,
    const base::finality::Heads& heads) -> std::expected<CheckedRegistry, RegistryFailure>
{
    namespace abi = encoding::abi;
    namespace contract = evm::contract;
    constexpr core::Address zero{core::Address::Bytes{}};
    const auto chain = *core::UInt256::fromDecimal("84532");
    if (policy.registry.chainId != chain || policy.block.chainId != chain ||
        policy.registry.address == zero || policy.consumer == zero || policy.wallet == zero ||
        policy.maximumBlockAgeSeconds == 0 || policy.maximumBlockAgeSeconds > 3600) {
        return std::unexpected{RegistryFailure{RegistryError::InvalidPolicy}};
    }
    const auto attestation = parseOnchain(status, body, policy.response);
    if (!attestation) {
        return std::unexpected{RegistryFailure{attestation.error()}};
    }
    if (policy.blockUnixSeconds == 0 || policy.blockUnixSeconds > policy.response.nowUnixSeconds ||
        policy.response.nowUnixSeconds - policy.blockUnixSeconds > policy.maximumBlockAgeSeconds) {
        return std::unexpected{RegistryFailure{RegistryError::InvalidBlockTime}};
    }
    const auto finality = base::finality::classify(heads, policy.block);
    if (!finality) {
        return std::unexpected{RegistryFailure{finality.error()}};
    }
    if (policy.block != heads.unsafe) {
        return std::unexpected{RegistryFailure{RegistryError::NotCurrentHead}};
    }
    const auto v = attestation->signature.back();
    if (v != 27 && v != 28) {
        return std::unexpected{RegistryFailure{crypto::Error::InvalidParity}};
    }
    const auto canonical = crypto::Signature::fromCompact(
        std::span{attestation->signature}.first<64>(), static_cast<std::uint8_t>(v - 27));
    if (!canonical) {
        return std::unexpected{RegistryFailure{canonical.error()}};
    }
    constexpr crypto::Selector selector{0x8a, 0xa4, 0xa4, 0xbc};
    const std::array<abi::Value, 5> values{
        policy.consumer,
        policy.wallet,
        attestation->identityHash.bytes(),
        *core::UInt256::fromDecimal(std::to_string(attestation->observation.expiration)),
        abi::Bytes{attestation->signature.begin(), attestation->signature.end()}};
    const auto parameters = abi::encode(values);
    if (!parameters) {
        return std::unexpected{RegistryFailure{parameters.error()}};
    }
    auto call = contract::bindCall(policy.registry, selector, *parameters);
    if (!call) {
        return std::unexpected{RegistryFailure{call.error()}};
    }
    return CheckedRegistry{*attestation, {std::move(*call), policy.block}, *finality};
}

}

auto inspectOnchainResponse(
    std::uint16_t status,
    std::string_view body,
    const OnchainInspectionPolicy& policy)
    -> std::expected<OnchainObservation, OnchainInspectionFailure>
{
    const auto parsed = parseOnchain(status, body, policy);
    if (!parsed) {
        return std::unexpected{parsed.error()};
    }
    return parsed->observation;
}

auto prepareRegistryRead(
    std::uint16_t status,
    std::string_view body,
    const RegistryPolicy& policy,
    const base::finality::Heads& heads) -> std::expected<RegistryRead, RegistryFailure>
{
    auto checked = checkedRegistry(status, body, policy, heads);
    if (!checked) {
        return std::unexpected{checked.error()};
    }
    return std::move(checked->read);
}

auto confirmRegistryRead(
    std::uint16_t status,
    std::string_view body,
    const RegistryPolicy& policy,
    const base::finality::Heads& heads,
    const RegistryReply& reply) -> std::expected<RegistryObservation, RegistryFailure>
{
    namespace abi = encoding::abi;
    const auto checked = checkedRegistry(status, body, policy, heads);
    if (!checked) {
        return std::unexpected{checked.error()};
    }
    const auto& expected = checked->read;
    if (reply.read.block != expected.block ||
        reply.read.call.target.chainId != expected.call.target.chainId ||
        reply.read.call.target.address != expected.call.target.address ||
        reply.read.call.calldata != expected.call.calldata) {
        return std::unexpected{RegistryFailure{RegistryError::ObservationMismatch}};
    }
    const std::array schema{abi::Type::Bool};
    const auto decoded = abi::decode(schema, reply.data);
    if (!decoded) {
        return std::unexpected{RegistryFailure{decoded.error()}};
    }
    if (!std::get<bool>(decoded->front())) {
        return std::unexpected{RegistryFailure{RegistryError::Rejected}};
    }
    return RegistryObservation{
        policy.registry,
        policy.consumer,
        policy.wallet,
        checked->attestation.identityHash,
        policy.block,
        checked->finality,
        checked->attestation.observation.expiration};
}

auto validateRequest(std::string_view input, const RequestPolicy& policy)
    -> std::expected<siwe::Message, RequestFailure>
{
    if (input.size() > siwe::maximumMessageSize) {
        return std::unexpected{RequestFailure{RequestError::SizeLimit}};
    }
    const auto provider = providerName(policy.provider);
    if (provider.empty() || !validAction(policy.action) || policy.action == "base_verify_token" ||
        policy.traits.size() > maximumTraits) {
        return std::unexpected{RequestFailure{RequestError::InvalidPolicy}};
    }
    std::array<std::string, maximumTraits + 2> expected{};
    expected[0] = "urn:verify:provider:";
    expected[0] += provider;
    expected[1] = "urn:verify:action:";
    expected[1] += policy.action;
    for (std::size_t i{}; i < policy.traits.size(); ++i) {
        const auto& trait = policy.traits[i];
        if (!validTrait(policy.provider, trait) ||
            std::ranges::any_of(policy.traits.first(i), [&](const Trait& prior) {
                return prior.name == trait.name;
            })) {
            return std::unexpected{RequestFailure{RequestError::InvalidPolicy}};
        }
        auto& resource = expected[i + 2];
        resource = expected[0];
        resource += ':';
        resource += trait.name;
        resource += ':';
        resource += operationName(trait.operation);
        resource += ':';
        resource += trait.value;
    }
    constexpr std::string_view marker{"\nResources:\n"};
    const auto start = input.find(marker);
    if (start == std::string_view::npos) {
        return std::unexpected{RequestFailure{RequestError::InvalidResources}};
    }
    auto message = siwe::validateExtended(
        input.substr(0, start), siwe::ExtendedPolicy{policy.identity, policy.statement});
    if (!message) {
        return std::unexpected{RequestFailure{message.error()}};
    }
    auto remaining = input.substr(start + marker.size());
    std::array<bool, maximumTraits + 2> seen{};
    const auto count = policy.traits.size() + 2;
    while (true) {
        const auto end = remaining.find('\n');
        const auto line = remaining.substr(0, end);
        if (!line.starts_with("- ")) {
            return std::unexpected{RequestFailure{RequestError::InvalidResources}};
        }
        const auto resource = line.substr(2);
        bool matched{};
        for (std::size_t i{}; i < count; ++i) {
            if (resource == expected[i] && !seen[i]) {
                seen[i] = true;
                matched = true;
                break;
            }
        }
        if (!matched) {
            return std::unexpected{RequestFailure{RequestError::ResourceMismatch}};
        }
        if (end == std::string_view::npos) {
            break;
        }
        remaining.remove_prefix(end + 1);
    }
    if (!std::ranges::all_of(std::span{seen}.first(count), [](bool value) {
            return value;
        })) {
        return std::unexpected{RequestFailure{RequestError::ResourceMismatch}};
    }
    message->text = input;
    return std::move(*message);
}

namespace {

auto verifyOriginal(
    const siwe::Message& message,
    const crypto::Signature& signature,
    const crypto::KeccakProvider& keccak,
    const crypto::RecoveryProvider& recovery) -> std::expected<core::Hash256, SignatureFailure>
{
    auto canonical = message.account.toHex();
    const auto lowercase = std::string_view{canonical}.substr(2);
    const auto checksum = keccak.digest(std::as_bytes(std::span{lowercase}));
    if (!checksum) {
        return std::unexpected{SignatureFailure{checksum.error()}};
    }
    const auto bytes = checksum->bytes();
    for (std::size_t i{}; i < lowercase.size(); ++i) {
        const auto nibble = i % 2 == 0 ? bytes[i / 2] >> 4 : bytes[i / 2] & 15;
        auto& digit = canonical[i + 2];
        if (digit >= 'a' && digit <= 'f' && nibble >= 8) {
            digit = static_cast<char>(digit - 'a' + 'A');
        }
    }
    const auto start = message.text.find('\n') + 1;
    if (std::string_view{message.text}.substr(start, canonical.size()) != canonical) {
        return std::unexpected{SignatureFailure{SignatureError::ChecksumMismatch}};
    }
    auto preimage = std::string{"\x19"
                                "Ethereum Signed Message:\n"};
    preimage += std::to_string(message.text.size());
    preimage += message.text;
    const auto digest = keccak.digest(std::as_bytes(std::span{preimage}));
    if (!digest) {
        return std::unexpected{SignatureFailure{digest.error()}};
    }
    const auto recovered = crypto::recoverAddress(recovery, keccak, *digest, signature);
    if (!recovered) {
        return std::unexpected{SignatureFailure{recovered.error()}};
    }
    if (*recovered != message.account) {
        return std::unexpected{SignatureFailure{SignatureError::AccountMismatch}};
    }
    return *digest;
}

}

VerifiedRequest::VerifiedRequest(
    siwe::Message message,
    crypto::Signature signature,
    core::Hash256 digest,
    Provider provider,
    std::string action)
    : m_message{std::move(message)}, m_signature{signature}, m_digest{digest}, m_provider{provider},
      m_action(std::move(action))
{
}

auto VerifiedRequest::verify(
    std::string_view input,
    const RequestPolicy& policy,
    const crypto::Signature& signature,
    const crypto::KeccakProvider& keccak,
    const crypto::RecoveryProvider& recovery) -> std::expected<VerifiedRequest, SignatureFailure>
{
    auto message = validateRequest(input, policy);
    if (!message) {
        return std::unexpected{SignatureFailure{message.error()}};
    }
    const auto digest = verifyOriginal(*message, signature, keccak, recovery);
    if (!digest) {
        return std::unexpected{digest.error()};
    }
    return VerifiedRequest{
        std::move(*message), signature, *digest, policy.provider, std::string{policy.action}};
}

auto VerifiedRequest::message() const -> siwe::Message
{
    return m_message;
}

auto VerifiedRequest::signature() const noexcept -> crypto::Signature
{
    return m_signature;
}

auto VerifiedRequest::digest() const noexcept -> core::Hash256
{
    return m_digest;
}

auto VerifiedRequest::provider() const noexcept -> Provider
{
    return m_provider;
}

auto VerifiedRequest::action() const -> std::string
{
    return m_action;
}

namespace {

auto consumeOriginal(
    const siwe::Message& message,
    const siwe::Policy& identity,
    const core::Hash256& digest,
    const siwe::challenge::Scope& scope,
    siwe::challenge::Store& store) -> std::expected<void, siwe::challenge::Error>
{
    namespace challenge = siwe::challenge;
    constexpr core::Hash256 zero{core::Hash256::Bytes{}};
    if (scope.relyingParty == zero || scope.session == zero) {
        return std::unexpected{challenge::Error::InvalidScope};
    }
    const challenge::Request request{
        scope,
        message.account,
        message.chainId,
        identity.domain,
        identity.uri,
        identity.nonce,
        message.text,
        digest,
        message.issuedAt,
        message.expiresAt,
        identity.now};
    switch (store.compareAndConsume(request)) {
    case challenge::Outcome::Consumed:
        return {};
    case challenge::Outcome::AlreadyConsumed:
        return std::unexpected{challenge::Error::AlreadyConsumed};
    case challenge::Outcome::MissingOrMismatch:
        return std::unexpected{challenge::Error::MissingOrMismatch};
    case challenge::Outcome::Expired:
        return std::unexpected{challenge::Error::Expired};
    case challenge::Outcome::Unavailable:
        return std::unexpected{challenge::Error::Unavailable};
    case challenge::Outcome::Indeterminate:
        return std::unexpected{challenge::Error::Indeterminate};
    }
    return std::unexpected{challenge::Error::Indeterminate};
}

}

auto consumeRequest(
    const VerifiedRequest& verified,
    const RequestPolicy& current,
    const siwe::challenge::Scope& scope,
    siwe::challenge::Store& store) -> std::expected<void, ConsumptionFailure>
{
    namespace challenge = siwe::challenge;

    constexpr core::Hash256 zero{core::Hash256::Bytes{}};
    if (scope.relyingParty == zero || scope.session == zero) {
        return std::unexpected{ConsumptionFailure{challenge::Error::InvalidScope}};
    }
    const auto original = verified.message();
    const auto checked = validateRequest(original.text, current);
    if (!checked) {
        return std::unexpected{ConsumptionFailure{checked.error()}};
    }
    const auto consumed =
        consumeOriginal(*checked, current.identity, verified.digest(), scope, store);
    if (!consumed) {
        return std::unexpected{ConsumptionFailure{consumed.error()}};
    }
    return {};
}

auto validateOnchainRequest(std::string_view input, const OnchainRequestPolicy& policy)
    -> std::expected<siwe::Message, RequestFailure>
{
    if (input.size() > siwe::maximumMessageSize) {
        return std::unexpected{RequestFailure{RequestError::SizeLimit}};
    }
    constexpr core::Address zero{core::Address::Bytes{}};
    if (policy.identity.chainId != *core::UInt256::fromDecimal("84532") ||
        policy.identity.account == zero || policy.consumer == zero) {
        return std::unexpected{RequestFailure{RequestError::InvalidPolicy}};
    }
    auto suffix = std::string{"\nResources:\n- eip155:84532:"};
    suffix += policy.consumer.toHex();
    if (!input.ends_with(suffix)) {
        return std::unexpected{RequestFailure{RequestError::ResourceMismatch}};
    }
    constexpr std::string_view statement{"Claim eligibility for a Base Verify onchain benefit."};
    const siwe::ExtendedPolicy prefixPolicy{
        policy.identity, statement, std::nullopt, std::nullopt, {}};
    auto message =
        siwe::validateExtended(input.substr(0, input.size() - suffix.size()), prefixPolicy);
    if (!message) {
        return std::unexpected{RequestFailure{message.error()}};
    }
    message->text = input;
    return std::move(*message);
}

auto prepareOnchainRequest(
    std::string_view input,
    const OnchainRequestPolicy& policy,
    const crypto::Signature& signature,
    const crypto::KeccakProvider& keccak,
    const crypto::RecoveryProvider& recovery,
    const siwe::account::Observation& observation,
    const base::finality::Heads& heads,
    std::chrono::seconds maximumAge,
    const siwe::challenge::Scope& scope,
    siwe::challenge::Store& store)
    -> std::expected<PreparedOnchainRequest, OnchainPreparationFailure>
{
    const auto message = validateOnchainRequest(input, policy);
    if (!message) {
        return std::unexpected{OnchainPreparationFailure{SignatureFailure{message.error()}}};
    }
    const auto digest = verifyOriginal(*message, signature, keccak, recovery);
    if (!digest) {
        return std::unexpected{OnchainPreparationFailure{digest.error()}};
    }
    const auto account = siwe::account::inspectCurrentObservation(
        *message, policy.identity.now, observation, heads, maximumAge);
    if (!account) {
        return std::unexpected{OnchainPreparationFailure{account.error()}};
    }
    auto body = std::string{R"({"signature":)"};
    appendJsonString(body, signatureHex(signature));
    body += R"(,"message":)";
    appendJsonString(body, message->text);
    body += '}';
    PreparedOnchainRequest prepared{std::move(body), policy.consumer, *account};
    const auto consumed = consumeOriginal(*message, policy.identity, *digest, scope, store);
    if (!consumed) {
        return std::unexpected{OnchainPreparationFailure{consumed.error()}};
    }
    return prepared;
}

auto decodeResponse(std::uint16_t status, std::string_view body, const Policy& policy)
    -> std::expected<Report, Failure>
{
    if (!validAction(policy.action) || policy.wallet == core::Address{core::Address::Bytes{}}) {
        return std::unexpected{Failure{Error::InvalidPolicy}};
    }
    if (body.size() > maximumResponseSize) {
        return std::unexpected{Failure{Error::SizeLimit}};
    }
    if (status != 200 && status != 400 && status != 401 && status != 404) {
        return std::unexpected{Failure{Error::UnsupportedStatus}};
    }
    const auto object = json::parse(body, 4, 32);
    if (!object) {
        return std::unexpected{Failure{object.error()}};
    }
    if (object->kind != json::Kind::Object) {
        return std::unexpected{Failure{Error::InvalidSchema}};
    }
    if (status == 200) {
        const auto* wallet = stringField(*object, "wallet");
        const auto* action = stringField(*object, "action");
        const auto* token = stringField(*object, "token");
        if (object->children.size() != 3 || !wallet || !action || !token ||
            !validAction(action->text) || !validToken(token->text)) {
            return std::unexpected{Failure{Error::InvalidSchema}};
        }
        const auto address = core::Address::fromHex(wallet->text);
        if (!address) {
            return std::unexpected{Failure{Error::InvalidSchema}};
        }
        if (*address != policy.wallet) {
            return std::unexpected{Failure{Error::WalletMismatch}};
        }
        if (action->text != policy.action) {
            return std::unexpected{Failure{Error::ActionMismatch}};
        }
        return Report{TokenReport{*address, action->text, token->text}};
    }
    if (status == 400) {
        const auto* code = json::field(*object, "code");
        const auto* message = stringField(*object, "message");
        const auto* details = json::field(*object, "details");
        if (object->children.size() == 3 && code && code->kind == json::Kind::Number &&
            code->text == "9" && message && message->text == "verification_traits_not_satisfied" &&
            details && details->kind == json::Kind::Array && details->children.empty()) {
            return Report{Rejection::TraitsNotSatisfied};
        }
    } else {
        const auto* error = stringField(*object, "error");
        if (object->children.size() == 1 && error) {
            if (status == 404 && error->text == "verification_not_found") {
                return Report{Rejection::VerificationNotFound};
            }
            if (status == 401 && error->text == "unauthorized") {
                return Report{Rejection::Unauthorized};
            }
        }
    }
    return std::unexpected{Failure{Error::InvalidSchema}};
}

PreparedRequest::PreparedRequest(
    std::string body,
    core::Address wallet,
    std::string action) noexcept
    : m_body{std::move(body)}, m_wallet{wallet}, m_action(std::move(action))
{
}

auto PreparedRequest::prepare(
    const VerifiedRequest& verified,
    const RequestPolicy& current,
    const siwe::challenge::Scope& scope,
    siwe::challenge::Store& store) -> std::expected<PreparedRequest, ConsumptionFailure>
{
    const auto message = verified.message();
    auto body = std::string{R"({"signature":)"};
    appendJsonString(body, signatureHex(verified.signature()));
    body += R"(,"message":)";
    appendJsonString(body, message.text);
    body += '}';
    PreparedRequest prepared{std::move(body), message.account, verified.action()};
    if (const auto consumed = consumeRequest(verified, current, scope, store); !consumed) {
        return std::unexpected{consumed.error()};
    }
    return prepared;
}

auto prepareCheckedRequest(
    const VerifiedRequest& verified,
    const RequestPolicy& current,
    const siwe::account::Observation& observation,
    const base::finality::Heads& heads,
    std::chrono::seconds maximumAge,
    const siwe::challenge::Scope& scope,
    siwe::challenge::Store& store)
    -> std::expected<CheckedPreparedRequest, CheckedPreparationFailure>
{
    const auto original = verified.message();
    const auto checked = validateRequest(original.text, current);
    if (!checked) {
        return std::unexpected{CheckedPreparationFailure{ConsumptionFailure{checked.error()}}};
    }
    const auto account = siwe::account::inspectCurrentObservation(
        *checked, current.identity.now, observation, heads, maximumAge);
    if (!account) {
        return std::unexpected{CheckedPreparationFailure{account.error()}};
    }
    auto prepared = PreparedRequest::prepare(verified, current, scope, store);
    if (!prepared) {
        return std::unexpected{CheckedPreparationFailure{prepared.error()}};
    }
    return CheckedPreparedRequest{std::move(*prepared), *account};
}

auto PreparedRequest::body() const noexcept -> std::string_view
{
    return m_body;
}

auto PreparedRequest::correlate(std::uint16_t status, std::string_view response) const
    -> std::expected<Report, Failure>
{
    return decodeResponse(status, response, Policy{m_wallet, m_action});
}

auto PreparedRequest::consumeToken(
    std::uint16_t status,
    std::string_view response,
    const core::Hash256& application,
    TokenStore& store) const -> std::expected<void, TokenFailure>
{
    if (application == core::Hash256{core::Hash256::Bytes{}}) {
        return std::unexpected{TokenFailure{TokenError::InvalidApplication}};
    }
    const auto report = correlate(status, response);
    if (!report) {
        return std::unexpected{TokenFailure{report.error()}};
    }
    if (const auto* rejected = std::get_if<Rejection>(&*report)) {
        return std::unexpected{TokenFailure{*rejected}};
    }
    const auto& token = std::get<TokenReport>(*report);
    const TokenClaim claim{application, token.wallet, token.action, token.token};
    switch (store.compareAndConsume(claim)) {
    case TokenOutcome::Consumed:
        return {};
    case TokenOutcome::AlreadyConsumed:
        return std::unexpected{TokenFailure{TokenError::AlreadyConsumed}};
    case TokenOutcome::Rejected:
        return std::unexpected{TokenFailure{TokenError::Rejected}};
    case TokenOutcome::Unavailable:
        return std::unexpected{TokenFailure{TokenError::Unavailable}};
    case TokenOutcome::Indeterminate:
        return std::unexpected{TokenFailure{TokenError::Indeterminate}};
    }
    return std::unexpected{TokenFailure{TokenError::Indeterminate}};
}

}
