#include <algorithm>
#include <array>
#include <cstddef>
#include <span>
#include <vector>
#include <chrono>
#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <utility>

import onchain.core;
import onchain.crypto;
import onchain.identity.siwe;
import onchain.identity.siwe.challenge;
import onchain.identity.siwe.account;
import onchain.base.finality;
import onchain.identity.verify;
import onchain.encoding.json;
import onchain.encoding.abi;
import onchain.evm.contract;

namespace {

namespace verify = onchain::identity::verify;

namespace core = onchain::core;

auto policy() -> verify::Policy
{
    return {
        core::Address::fromHex("0x0000000000000000000000000000000000000033").value(),
        "fixture_action"};
}

constexpr std::string_view success{
    R"({"token":"synthetic-token","action":"fixture_action","wallet":"0x0000000000000000000000000000000000000033"})"};

bool fails(std::uint16_t status, std::string_view body, verify::Error error)
{
    const auto result = verify::decodeResponse(status, body, policy());
    return !result && result.error() == verify::Failure{error};
}

namespace siwe = onchain::identity::siwe;

constexpr std::string_view prefix{
    "example.invalid wants you to sign in with your Ethereum account:\n"
    "0x0000000000000000000000000000000000000033\n\n\n"
    "URI: https://example.invalid/login\n"
    "Version: 1\n"
    "Chain ID: 84532\n"
    "Nonce: Fixture123\n"
    "Issued At: 2024-02-29T00:00:00Z\n"
    "Expiration Time: 2024-02-29T00:05:00Z"};

constexpr std::string_view resources{"\nResources:\n- urn:verify:provider:x"
                                     "\n- urn:verify:provider:x:verified:eq:true"
                                     "\n- urn:verify:provider:x:followers:gte:100"
                                     "\n- urn:verify:action:fixture_action"};

constexpr std::array traits{
    verify::Trait{"verified", verify::Operation::Equal, "true"},
    verify::Trait{"followers", verify::Operation::GreaterEqual, "100"}};

auto requestPolicy() -> verify::RequestPolicy
{
    namespace time = std::chrono;
    return {
        {policy().wallet,
         core::UInt256::fromDecimal("84532").value(),
         "example.invalid",
         "https://example.invalid/login",
         "Fixture123",
         time::sys_days{time::year{2024} / 2 / 29} + time::minutes{1},
         time::minutes{5}},
        verify::Provider::X,
        "fixture_action",
        traits};
}

int resourceChecks()
{
    const auto expected = requestPolicy();
    const auto input = std::string{prefix} + std::string{resources};
    const auto result = verify::validateRequest(input, expected);
    if (!result || result->text != input || result->account != expected.identity.account ||
        siwe::validate(input, expected.identity)) {
        return 11;
    }
    auto millisecondInput = input;
    millisecondInput.replace(millisecondInput.find("00:00:00Z"), 9, "00:00:00.456Z");
    millisecondInput.replace(millisecondInput.find("00:05:00Z"), 9, "00:05:00.456Z");
    const auto millisecondResult = verify::validateRequest(millisecondInput, expected);
    if (!millisecondResult || millisecondResult->text != millisecondInput ||
        millisecondResult->issuedAt != result->issuedAt + std::chrono::seconds{1} ||
        millisecondResult->expiresAt != result->expiresAt) {
        return 29;
    }
    auto expired = expected;
    expired.identity.now = result->expiresAt;
    const auto rejectedFraction = verify::validateRequest(millisecondInput, expired);
    if (rejectedFraction ||
        rejectedFraction.error() != verify::RequestFailure{siwe::Error::OutsideWindow}) {
        return 30;
    }
    const auto reordered = std::string{prefix} + "\nResources:\n- urn:verify:action:fixture_action"
                                                 "\n- urn:verify:provider:x:followers:gte:100"
                                                 "\n- urn:verify:provider:x:verified:eq:true"
                                                 "\n- urn:verify:provider:x";
    if (!verify::validateRequest(reordered, expected)) {
        return 12;
    }
    for (const auto& extra :
         {"\n- urn:verify:provider:x",
          "\n- urn:verify:action:other",
          "\n- urn:verify:provider:coinbase",
          "\n- urn:unknown:resource",
          "\n- urn:verify:provider:x:followers:gte:1",
          "\n",
          "\r"}) {
        if (verify::validateRequest(input + extra, expected)) {
            return 13;
        }
    }
    for (const auto& replacement :
         {"followers:gte:1",
          "followers:gt:100",
          "followers:gte:0100",
          "followers:gte:1000",
          "followers:gte:100%20"}) {
        auto modified = input;
        const auto offset = modified.find("followers:gte:100");
        modified.replace(offset, std::string_view{"followers:gte:100"}.size(), replacement);
        if (verify::validateRequest(modified, expected)) {
            return 14;
        }
    }
    const auto missing = input.substr(0, input.rfind('\n'));
    if (verify::validateRequest(missing, expected) || verify::validateRequest(prefix, expected)) {
        return 15;
    }
    auto altered = input;
    altered.replace(altered.find("Fixture123"), 10, "Fixture124");
    const auto rejected = verify::validateRequest(altered, expected);
    return !rejected && rejected.error() == verify::RequestFailure{siwe::Error::NonceMismatch} ? 0
                                                                                               : 16;
}

int resourcePolicyChecks()
{
    auto expected = requestPolicy();
    const auto input = std::string{prefix} + std::string{resources};
    const auto invalid = [&] {
        const auto result = verify::validateRequest(input, expected);
        return !result &&
               result.error() == verify::RequestFailure{verify::RequestError::InvalidPolicy};
    };
    for (const auto trait :
         {verify::Trait{"verified", verify::Operation::Greater, "true"},
          verify::Trait{"followers", verify::Operation::Equal, "01"},
          verify::Trait{"followers", verify::Operation::Equal, "-1"},
          verify::Trait{"followers", verify::Operation::Equal, "1:2"},
          verify::Trait{"unknown", verify::Operation::Equal, "1"},
          verify::Trait{"verified_type", verify::Operation::Equal, "unsupported"}}) {
        const std::array list{trait};
        expected.traits = list;
        if (!invalid()) {
            return 17;
        }
    }
    const std::array duplicates{traits[0], traits[0]};
    expected.traits = duplicates;
    if (!invalid()) {
        return 18;
    }
    expected = requestPolicy();
    expected.action = "base_verify_token";
    if (!invalid()) {
        return 19;
    }
    expected = requestPolicy();
    expected.traits = {};
    const auto minimal =
        std::string{prefix} +
        "\nResources:\n- urn:verify:provider:x\n- urn:verify:action:fixture_action";
    if (!verify::validateRequest(minimal, expected) || verify::validateRequest(input, expected)) {
        return 20;
    }
    const auto oversized =
        verify::validateRequest(std::string(siwe::maximumMessageSize + 1, 'x'), expected);
    return !oversized &&
                   oversized.error() == verify::RequestFailure{verify::RequestError::SizeLimit}
               ? 0
               : 21;
}

int documentedTraitChecks()
{
    using verify::Operation;
    using verify::Provider;
    using verify::Trait;
    auto expected = requestPolicy();
    const auto makeInput = [&](std::string_view provider, std::string_view resource) {
        auto input = std::string{prefix};
        input += "\nResources:\n- urn:verify:provider:";
        input += provider;
        input += "\n- urn:verify:provider:";
        input += provider;
        input += ':';
        input += resource;
        input += "\n- urn:verify:action:fixture_action";
        return input;
    };

    struct Case final {
        Provider provider;
        std::string_view name;
        Trait trait;
        std::string_view resource;
    };

    constexpr std::array cases{
        Case{
            Provider::X, "x", {"verified_type", Operation::Equal, "blue"}, "verified_type:eq:blue"},
        Case{
            Provider::X,
            "x",
            {"verified_type", Operation::In, "blue,government,business,none"},
            "verified_type:in:blue,government,business,none"},
        Case{
            Provider::Instagram,
            "instagram",
            {"username", Operation::Equal, "Fixture.User_1"},
            "username:eq:Fixture.User_1"},
        Case{
            Provider::Instagram,
            "instagram",
            {"instagram_id", Operation::Equal, "1234567890"},
            "instagram_id:eq:1234567890"},
        Case{
            Provider::TikTok,
            "tiktok",
            {"open_id", Operation::Equal, "fixture-id"},
            "open_id:eq:fixture-id"},
        Case{
            Provider::TikTok,
            "tiktok",
            {"union_id", Operation::Equal, "fixture_id"},
            "union_id:eq:fixture_id"},
        Case{
            Provider::TikTok,
            "tiktok",
            {"display_name", Operation::Equal, "Fixture"},
            "display_name:eq:Fixture"}};
    for (const auto& item : cases) {
        const std::array list{item.trait};
        expected.provider = item.provider;
        expected.traits = list;
        const auto input = makeInput(item.name, item.resource);
        const auto accepted = verify::validateRequest(input, expected);
        if (!accepted || accepted->text != input ||
            verify::validateRequest(input + "\n- urn:verify:provider:x", expected)) {
            return 22;
        }
        auto changed = input;
        changed.replace(changed.find(item.resource), item.resource.size(), "unrelated:eq:test");
        if (verify::validateRequest(changed, expected)) {
            return 23;
        }
    }
    expected.provider = Provider::X;
    for (const auto& trait :
         {Trait{"verified_type", Operation::In, "blue,blue"},
          Trait{"verified_type", Operation::In, "blue,"},
          Trait{"verified_type", Operation::In, ",blue"},
          Trait{"verified_type", Operation::In, "blue,unknown"},
          Trait{"verified_type", Operation::Equal, "blue,government"},
          Trait{"verified_type", Operation::Greater, "blue"},
          Trait{"followers", Operation::In, "100"},
          Trait{"verified", Operation::In, "true"}}) {
        const std::array list{trait};
        expected.traits = list;
        const auto result = verify::validateRequest(prefix, expected);
        if (result ||
            result.error() != verify::RequestFailure{verify::RequestError::InvalidPolicy}) {
            return 24;
        }
    }
    expected.provider = Provider::Instagram;
    const std::string tooLong(129, 'a');
    for (const auto value :
         {std::string_view{},
          std::string_view{"a:b"},
          std::string_view{"a,b"},
          std::string_view{"a%20b"},
          std::string_view{"a b"},
          std::string_view{"a\nb"},
          std::string_view{tooLong}}) {
        const std::array list{Trait{"username", Operation::Equal, value}};
        expected.traits = list;
        const auto result = verify::validateRequest(prefix, expected);
        if (result ||
            result.error() != verify::RequestFailure{verify::RequestError::InvalidPolicy}) {
            return 25;
        }
    }
    const std::array list{Trait{"verified_type", Operation::In, "blue,government"}};
    expected.provider = Provider::X;
    expected.traits = list;
    const auto unsignedText = makeInput("x", "verified_type:in:blue,government");
    if (verify::validateRequest(makeInput("x", "verified_type:in:government,blue"), expected)) {
        return 26;
    }
    expected.statement = "Verify your X account";
    auto withStatement = unsignedText;
    withStatement.insert(
        withStatement.find("\n\n\nURI:") + 2, std::string{expected.statement} + '\n');
    const auto accepted = verify::validateRequest(withStatement, expected);
    if (!accepted || accepted->text != withStatement ||
        verify::validateRequest(unsignedText, expected)) {
        return 27;
    }
    expected.statement = {};
    return verify::validateRequest(withStatement, expected) ? 28 : 0;
}

namespace signature_fixture {

namespace crypto = onchain::crypto;

namespace time = std::chrono;

#include "support/siwe_fixture.hpp"

class Keccak final : public crypto::KeccakProvider {
public:
    auto digest(std::span<const std::byte> bytes) const
        -> std::expected<core::Hash256, crypto::Error> override
    {
        inputs.emplace_back(bytes.begin(), bytes.end());
        if (inputs.size() == failAt || inputs.size() > 3) {
            return std::unexpected{crypto::Error::ProviderFailure};
        }
        if (inputs.size() == 1) {
            return core::Hash256::fromHex(fixtureChecksum).value();
        }
        if (inputs.size() == 2) {
            return core::Hash256::fromHex(fixtureDigest).value();
        }
        return wrongAccount ? core::Hash256{core::Hash256::Bytes{}}
                            : core::Hash256::fromHex(fixturePublicHash).value();
    }

    mutable std::vector<std::vector<std::byte>> inputs;
    std::size_t failAt{};
    bool wrongAccount{};
};

class Recovery final : public crypto::RecoveryProvider {
public:
    auto recover(const core::Hash256& digest, const crypto::Signature& signature) const
        -> std::expected<crypto::PublicKey, crypto::Error> override
    {
        ++calls;
        if (fail || digest.toHex() != fixtureDigest ||
            signature.bytes() != fixtureBytes<64>(fixtureCompact) ||
            signature.parity() != fixtureParity) {
            return std::unexpected{crypto::Error::InvalidSignature};
        }
        return crypto::PublicKey::fromUncompressed(fixtureBytes<65>(fixturePublicKey));
    }

    mutable std::size_t calls{};
    bool fail{};
};

namespace challenge = siwe::challenge;

/** @brief Synchronous test double; not a durable store or concurrent implementation. */
class Store final : public challenge::Store {
public:
    Store(
        challenge::Scope expectedScope,
        core::Address expectedAccount,
        core::UInt256 expectedChain,
        std::string expectedMessage,
        core::Hash256 expectedDigest,
        time::sys_seconds expectedIssued,
        time::sys_seconds expectedExpires,
        time::sys_seconds expectedChecked)
        : scope(expectedScope), account(expectedAccount), chain(expectedChain),
          original(std::move(expectedMessage)), digest(expectedDigest), issued(expectedIssued),
          expires(expectedExpires), checkedAt(expectedChecked)
    {
    }

    auto compareAndConsume(const challenge::Request& request) noexcept
        -> challenge::Outcome override
    {
        ++calls;
        matched = request.scope == scope && request.account == account &&
                  request.chainId == chain && request.domain == "example.invalid" &&
                  request.uri == "https://example.invalid/login" && request.nonce == "Fixture123" &&
                  request.message == original && request.digest == digest &&
                  request.issuedAt == issued && request.expiresAt == expires &&
                  request.checkedAt == checkedAt;
        if (!matched) {
            return challenge::Outcome::MissingOrMismatch;
        }
        if (consumed) {
            return challenge::Outcome::AlreadyConsumed;
        }
        if (outcome == challenge::Outcome::Consumed) {
            consumed = true;
        }
        return outcome;
    }

    challenge::Scope scope;
    core::Address account;
    core::UInt256 chain;
    std::string original;
    core::Hash256 digest;
    time::sys_seconds issued;
    time::sys_seconds expires;
    time::sys_seconds checkedAt;
    challenge::Outcome outcome{challenge::Outcome::Consumed};
    std::size_t calls{};
    bool matched{};
    bool consumed{};
};

int consumption()
{
    const auto signature =
        crypto::Signature::fromCompact(fixtureBytes<64>(fixtureCompact), fixtureParity).value();
    const auto original = std::string{fixture} + std::string{resources};
    const verify::RequestPolicy expected{policy(), verify::Provider::X, "fixture_action", traits};
    Keccak keccak;
    Recovery recovery;
    const auto verified =
        verify::VerifiedRequest::verify(original, expected, signature, keccak, recovery);
    if (!verified) {
        return 29;
    }
    const auto message = verified->message();
    const auto one =
        core::Hash256::fromHex("0x0000000000000000000000000000000000000000000000000000000000000001")
            .value();
    const auto two =
        core::Hash256::fromHex("0x0000000000000000000000000000000000000000000000000000000000000002")
            .value();
    const challenge::Scope scope{one, two};
    Store store{
        scope,
        message.account,
        message.chainId,
        original,
        verified->digest(),
        message.issuedAt,
        message.expiresAt,
        expected.identity.now};
    auto current = expected;
    current.identity.now = message.expiresAt;
    const auto stale = verify::consumeRequest(*verified, current, scope, store);
    current = expected;
    current.action = "different_action";
    const auto changedPolicy = verify::consumeRequest(*verified, current, scope, store);
    const auto invalidScope = verify::consumeRequest(
        *verified, expected, {core::Hash256{core::Hash256::Bytes{}}, two}, store);
    if (stale ||
        stale.error() !=
            verify::ConsumptionFailure{verify::RequestFailure{siwe::Error::OutsideWindow}} ||
        changedPolicy ||
        changedPolicy.error() != verify::ConsumptionFailure{verify::RequestFailure{
                                     verify::RequestError::ResourceMismatch}} ||
        invalidScope ||
        invalidScope.error() != verify::ConsumptionFailure{challenge::Error::InvalidScope} ||
        store.calls != 0) {
        return 30;
    }
    for (const auto [outcome, error] : std::array{
             std::pair{challenge::Outcome::MissingOrMismatch, challenge::Error::MissingOrMismatch},
             std::pair{challenge::Outcome::Expired, challenge::Error::Expired},
             std::pair{challenge::Outcome::Unavailable, challenge::Error::Unavailable},
             std::pair{challenge::Outcome::Indeterminate, challenge::Error::Indeterminate},
             std::pair{static_cast<challenge::Outcome>(99), challenge::Error::Indeterminate}}) {
        store.outcome = outcome;
        const auto before = store.calls;
        const auto rejected = verify::consumeRequest(*verified, expected, scope, store);
        if (rejected || rejected.error() != verify::ConsumptionFailure{error} ||
            store.calls != before + 1 || !store.matched || store.consumed) {
            return 31;
        }
    }
    store.outcome = challenge::Outcome::Consumed;
    const auto wrongScope = verify::consumeRequest(*verified, expected, {two, one}, store);
    if (wrongScope ||
        wrongScope.error() != verify::ConsumptionFailure{challenge::Error::MissingOrMismatch} ||
        store.consumed) {
        return 32;
    }
    const auto accepted = verify::consumeRequest(*verified, expected, scope, store);
    const auto repeated = verify::consumeRequest(*verified, expected, scope, store);
    return accepted && store.matched && store.consumed && !repeated &&
                   repeated.error() ==
                       verify::ConsumptionFailure{challenge::Error::AlreadyConsumed} &&
                   store.calls == 8
               ? 0
               : 33;
}

/** @brief Test-only token store; never used as a production persistence adapter. */
class TokenStore final : public verify::TokenStore {
public:
    auto compareAndConsume(const verify::TokenClaim& claim) noexcept
        -> verify::TokenOutcome override
    {
        ++calls;
        matched = claim.application == application && claim.wallet == wallet &&
                  claim.action == "fixture_action" && claim.token == "synthetic-token";
        if (!matched) {
            return verify::TokenOutcome::Rejected;
        }
        if (consumed) {
            return verify::TokenOutcome::AlreadyConsumed;
        }
        consumed = outcome == verify::TokenOutcome::Consumed;
        return outcome;
    }

    core::Hash256 application{core::Hash256::Bytes{}};
    core::Address wallet{core::Address::Bytes{}};
    verify::TokenOutcome outcome{verify::TokenOutcome::Consumed};
    std::size_t calls{};
    bool matched{};
    bool consumed{};
};

int tokenChecks(
    const verify::PreparedRequest& prepared,
    std::string_view reply,
    std::string_view wrongAction,
    const core::Hash256& application,
    const core::Address& wallet)
{
    TokenStore store;
    store.application = application;
    store.wallet = wallet;
    const auto zero =
        prepared.consumeToken(200, reply, core::Hash256{core::Hash256::Bytes{}}, store);
    const auto wrong = prepared.consumeToken(200, success, application, store);
    const auto action = prepared.consumeToken(200, wrongAction, application, store);
    const auto malformed = prepared.consumeToken(200, "{}", application, store);
    const auto rejected =
        prepared.consumeToken(401, R"({"error":"unauthorized"})", application, store);
    if (zero || zero.error() != verify::TokenFailure{verify::TokenError::InvalidApplication} ||
        wrong ||
        wrong.error() != verify::TokenFailure{verify::Failure{verify::Error::WalletMismatch}} ||
        action ||
        action.error() != verify::TokenFailure{verify::Failure{verify::Error::ActionMismatch}} ||
        malformed ||
        malformed.error() != verify::TokenFailure{verify::Failure{verify::Error::InvalidSchema}} ||
        rejected || rejected.error() != verify::TokenFailure{verify::Rejection::Unauthorized} ||
        store.calls != 0) {
        return 42;
    }
    for (const auto [outcome, error] : std::array{
             std::pair{verify::TokenOutcome::AlreadyConsumed, verify::TokenError::AlreadyConsumed},
             std::pair{verify::TokenOutcome::Rejected, verify::TokenError::Rejected},
             std::pair{verify::TokenOutcome::Unavailable, verify::TokenError::Unavailable},
             std::pair{verify::TokenOutcome::Indeterminate, verify::TokenError::Indeterminate},
             std::pair{static_cast<verify::TokenOutcome>(99), verify::TokenError::Indeterminate}}) {
        TokenStore failing;
        failing.application = application;
        failing.wallet = wallet;
        failing.outcome = outcome;
        const auto result = prepared.consumeToken(200, reply, application, failing);
        if (result || result.error() != verify::TokenFailure{error} || failing.calls != 1 ||
            !failing.matched || failing.consumed) {
            return 43;
        }
    }
    const auto accepted = prepared.consumeToken(200, reply, application, store);
    const auto duplicate = prepared.consumeToken(200, reply, application, store);
    return accepted && !duplicate &&
                   duplicate.error() == verify::TokenFailure{verify::TokenError::AlreadyConsumed} &&
                   store.calls == 2 && store.consumed && store.matched
               ? 0
               : 44;
}

int backend(bool testToken = false)
{
    const auto signature =
        crypto::Signature::fromCompact(fixtureBytes<64>(fixtureCompact), fixtureParity).value();
    const auto original = std::string{fixture} + std::string{resources};
    const verify::RequestPolicy expected{policy(), verify::Provider::X, "fixture_action", traits};
    Keccak keccak;
    Recovery recovery;
    const auto verified =
        verify::VerifiedRequest::verify(original, expected, signature, keccak, recovery);
    if (!verified) {
        return 34;
    }
    const auto message = verified->message();
    const auto one =
        core::Hash256::fromHex("0x0000000000000000000000000000000000000000000000000000000000000001")
            .value();
    const auto two =
        core::Hash256::fromHex("0x0000000000000000000000000000000000000000000000000000000000000002")
            .value();
    const challenge::Scope scope{one, two};
    Store store{
        scope,
        message.account,
        message.chainId,
        original,
        verified->digest(),
        message.issuedAt,
        message.expiresAt,
        expected.identity.now};
    store.outcome = challenge::Outcome::Indeterminate;
    const auto uncertain = verify::PreparedRequest::prepare(*verified, expected, scope, store);
    if (uncertain ||
        uncertain.error() != verify::ConsumptionFailure{challenge::Error::Indeterminate} ||
        store.calls != 1 || store.consumed) {
        return 35;
    }
    store.outcome = challenge::Outcome::Consumed;
    auto changedPolicy = expected;
    changedPolicy.action = "different_action";
    if (verify::PreparedRequest::prepare(*verified, changedPolicy, scope, store) ||
        store.calls != 1) {
        return 36;
    }
    auto prepared = verify::PreparedRequest::prepare(*verified, expected, scope, store);
    if (!prepared || !store.consumed || !store.matched || store.calls != 2) {
        return 37;
    }
    namespace json = onchain::encoding::json;
    const auto parsed = json::parse(prepared->body());
    if (!parsed || parsed->kind != json::Kind::Object || parsed->children.size() != 2) {
        return 38;
    }
    const auto* wireMessage = json::field(*parsed, "message");
    const auto* wireSignature = json::field(*parsed, "signature");
    const auto expectedSignature = "0x" + std::string{fixtureCompact} + "1c";
    if (!wireMessage || wireMessage->kind != json::Kind::String || wireMessage->text != original ||
        !wireSignature || wireSignature->kind != json::Kind::String ||
        wireSignature->text != expectedSignature) {
        return 39;
    }
    const auto reply = R"({"token":"synthetic-token","action":"fixture_action","wallet":")" +
                       std::string{fixtureAddress} + R"("})";
    const auto report = prepared->correlate(200, reply);
    if (!report || !std::holds_alternative<verify::TokenReport>(*report) ||
        std::get<verify::TokenReport>(*report).wallet != message.account) {
        return 40;
    }
    const auto wrong = prepared->correlate(200, success);
    auto wrongAction = reply;
    wrongAction.replace(
        wrongAction.find("fixture_action"), std::string_view{"fixture_action"}.size(), "other");
    if (testToken) {
        return tokenChecks(*prepared, reply, wrongAction, one, message.account);
    }
    const auto mismatched = prepared->correlate(200, wrongAction);
    const auto rejected = prepared->correlate(401, R"({"error":"unauthorized"})");
    const auto replay = verify::PreparedRequest::prepare(*verified, expected, scope, store);
    return !wrong && wrong.error() == verify::Failure{verify::Error::WalletMismatch} &&
                   !mismatched &&
                   mismatched.error() == verify::Failure{verify::Error::ActionMismatch} &&
                   rejected &&
                   std::get<verify::Rejection>(*rejected) == verify::Rejection::Unauthorized &&
                   !replay &&
                   replay.error() ==
                       verify::ConsumptionFailure{challenge::Error::AlreadyConsumed} &&
                   store.calls == 3
               ? 0
               : 41;
}

int onchainPreparation()
{
    namespace account = siwe::account;
    namespace finality = onchain::base::finality;
    namespace json = onchain::encoding::json;
    const auto signature =
        crypto::Signature::fromCompact(fixtureBytes<64>(fixtureCompact), fixtureParity).value();
    const auto consumer =
        core::Address::fromHex("0x0000000000000000000000000000000000000033").value();
    const verify::OnchainRequestPolicy expected{policy(), consumer};
    auto original =
        changed("\n\n\nURI", "\n\nClaim eligibility for a Base Verify onchain benefit.\n\nURI");
    original += "\nResources:\n- eip155:84532:";
    original += consumer.toHex();
    const auto message = verify::validateOnchainRequest(original, expected);
    if (!message || message->text != original || message->account != expected.identity.account) {
        return 120;
    }
    auto current = expected;
    current.consumer = core::Address{core::Address::Bytes{}};
    if (verify::validateOnchainRequest(original, current)) {
        return 121;
    }
    current = expected;
    current.identity.chainId = core::UInt256::fromDecimal("8453").value();
    if (verify::validateOnchainRequest(original, current)) {
        return 122;
    }
    current = expected;
    current.consumer = core::Address::fromHex("0x0000000000000000000000000000000000000044").value();
    if (verify::validateOnchainRequest(original, current)) {
        return 123;
    }
    for (const auto& text : std::array{
             std::string{fixture},
             original + "\n- eip155:84532:" + consumer.toHex(),
             original + "\n",
             original + "\nResources:\n- eip155:84532:" + consumer.toHex(),
             std::string(siwe::maximumMessageSize + 1, 'x')}) {
        if (verify::validateOnchainRequest(text, expected)) {
            return 124;
        }
    }
    const auto alter = [&](std::string_view before, std::string_view after) {
        auto text = original;
        text.replace(text.find(before), before.size(), after);
        return text;
    };
    const auto badStatement = alter("Claim eligibility", "Claim reward");
    const auto badChain = alter("Chain ID: 84532", "Chain ID: 8453");
    const auto noExpiration = alter("\nExpiration Time: 2024-02-29T00:05:00Z", "");
    const auto extraResource = alter("\nResources:", "\nResources:\n- https://example.invalid");
    for (const auto& text : {badStatement, badChain, noExpiration, extraResource}) {
        if (verify::validateOnchainRequest(text, expected)) {
            return 125;
        }
    }
    const auto one =
        core::Hash256::fromHex("0x0000000000000000000000000000000000000000000000000000000000000001")
            .value();
    const auto two =
        core::Hash256::fromHex("0x0000000000000000000000000000000000000000000000000000000000000002")
            .value();
    const auto three =
        core::Hash256::fromHex("0x0000000000000000000000000000000000000000000000000000000000000003")
            .value();
    auto scope = challenge::Scope{one, two};
    const finality::Heads heads{
        {message->chainId, 42, one}, {message->chainId, 40, two}, {message->chainId, 38, three}};
    const account::Observation initial{
        message->account, heads.unsafe, expected.identity.now - time::seconds{10}, "0x"};
    auto observation = initial;
    Store store{
        scope,
        message->account,
        message->chainId,
        original,
        core::Hash256::fromHex(fixtureDigest).value(),
        message->issuedAt,
        message->expiresAt,
        expected.identity.now};
    current = expected;
    const auto prepare = [&](std::string_view text, bool failRecovery = false) {
        Keccak keccak;
        Recovery recovery;
        recovery.fail = failRecovery;
        const auto result = verify::prepareOnchainRequest(
            text,
            current,
            signature,
            keccak,
            recovery,
            observation,
            heads,
            time::seconds{10},
            scope,
            store);
        if (result) {
            auto preimage = std::string{"\x19"
                                        "Ethereum Signed Message:\n"};
            preimage += std::to_string(text.size());
            preimage += text;
            const auto bytes = std::as_bytes(std::span{preimage});
            if (keccak.inputs.size() != 3 || recovery.calls != 1 ||
                !std::ranges::equal(keccak.inputs[1], bytes)) {
                return decltype(result){std::unexpected{verify::OnchainPreparationFailure{
                    verify::SignatureFailure{crypto::Error::ProviderFailure}}}};
            }
        }
        return result;
    };
    if (prepare(badStatement) || prepare(original, true) || store.calls != 0) {
        return 126;
    }
    current.identity.now = message->expiresAt;
    if (prepare(original) || store.calls != 0) {
        return 127;
    }
    current = expected;
    observation.code = "0x01";
    const auto code = prepare(original);
    if (code ||
        code.error() != verify::OnchainPreparationFailure{account::Failure{
                            account::Error::NonemptyOrInvalidCode}} ||
        store.calls != 0) {
        return 128;
    }
    observation = initial;
    scope.session = core::Hash256{core::Hash256::Bytes{}};
    const auto invalidScope = prepare(original);
    if (invalidScope ||
        invalidScope.error() != verify::OnchainPreparationFailure{challenge::Error::InvalidScope} ||
        store.calls != 0) {
        return 129;
    }
    scope.session = two;
    store.outcome = challenge::Outcome::Indeterminate;
    const auto uncertain = prepare(original);
    if (uncertain ||
        uncertain.error() != verify::OnchainPreparationFailure{challenge::Error::Indeterminate} ||
        store.calls != 1 || !store.matched || store.consumed) {
        return 130;
    }
    store.outcome = challenge::Outcome::Consumed;
    const auto prepared = prepare(original);
    if (!prepared || prepared->consumer != consumer ||
        prepared->account.account != message->account || prepared->account.block != heads.unsafe ||
        prepared->account.checkedAt != expected.identity.now || !store.consumed ||
        store.calls != 2) {
        return 131;
    }
    const auto parsed = json::parse(prepared->body);
    const auto* wireMessage = parsed ? json::field(*parsed, "message") : nullptr;
    const auto* wireSignature = parsed ? json::field(*parsed, "signature") : nullptr;
    if (!wireMessage || wireMessage->text != original || !wireSignature ||
        wireSignature->text != "0x" + std::string{fixtureCompact} + "1c") {
        return 132;
    }
    const auto replay = prepare(original);
    return !replay &&
                   replay.error() ==
                       verify::OnchainPreparationFailure{challenge::Error::AlreadyConsumed} &&
                   store.calls == 3
               ? 0
               : 133;
}

int checkedBackend()
{
    namespace account = siwe::account;
    namespace finality = onchain::base::finality;

    const auto signature =
        crypto::Signature::fromCompact(fixtureBytes<64>(fixtureCompact), fixtureParity).value();
    const auto original = std::string{fixture} + std::string{resources};
    const verify::RequestPolicy expected{policy(), verify::Provider::X, "fixture_action", traits};
    Keccak keccak;
    Recovery recovery;
    const auto verified =
        verify::VerifiedRequest::verify(original, expected, signature, keccak, recovery);
    if (!verified) {
        return 100;
    }
    const auto message = verified->message();
    const auto one =
        core::Hash256::fromHex("0x0000000000000000000000000000000000000000000000000000000000000001")
            .value();
    const auto two =
        core::Hash256::fromHex("0x0000000000000000000000000000000000000000000000000000000000000002")
            .value();
    const auto three =
        core::Hash256::fromHex("0x0000000000000000000000000000000000000000000000000000000000000003")
            .value();
    const challenge::Scope scope{one, two};
    const finality::Heads heads{
        {message.chainId, 42, one}, {message.chainId, 40, two}, {message.chainId, 38, three}};
    const account::Observation initial{
        message.account, heads.unsafe, expected.identity.now - time::seconds{10}, "0x"};
    Store store{
        scope,
        message.account,
        message.chainId,
        original,
        verified->digest(),
        message.issuedAt,
        message.expiresAt,
        expected.identity.now};
    auto current = expected;
    auto observation = initial;
    auto currentHeads = heads;
    const auto prepare = [&](time::seconds age = time::seconds{10},
                             std::optional<challenge::Scope> selectedScope = std::nullopt) {
        return verify::prepareCheckedRequest(
            *verified,
            current,
            observation,
            currentHeads,
            age,
            selectedScope.value_or(scope),
            store);
    };
    const auto rejects = [](const auto& result, account::Failure error) {
        return !result && result.error() == verify::CheckedPreparationFailure{error};
    };
    current.action = "different_action";
    const auto policyMismatch = prepare();
    if (policyMismatch ||
        policyMismatch.error() !=
            verify::CheckedPreparationFailure{verify::ConsumptionFailure{
                verify::RequestFailure{verify::RequestError::ResourceMismatch}}} ||
        store.calls != 0) {
        return 101;
    }
    current = expected;
    current.identity.now = message.expiresAt;
    const auto expired = prepare();
    if (expired ||
        expired.error() != verify::CheckedPreparationFailure{verify::ConsumptionFailure{
                               verify::RequestFailure{siwe::Error::OutsideWindow}}} ||
        store.calls != 0) {
        return 102;
    }
    current = expected;
    observation.account = core::Address{core::Address::Bytes{}};
    if (!rejects(prepare(), account::Error::AccountMismatch)) {
        return 103;
    }
    observation = initial;
    observation.block.chainId = core::UInt256::fromDecimal("8453").value();
    if (!rejects(prepare(), account::Error::ChainMismatch)) {
        return 104;
    }
    observation = initial;
    observation.block = heads.safe;
    if (!rejects(prepare(), account::Error::NotCurrentHead)) {
        return 105;
    }
    observation = initial;
    observation.blockTime = expected.identity.now + time::seconds{1};
    if (!rejects(prepare(), account::Error::InvalidBlockTime)) {
        return 106;
    }
    observation = initial;
    if (!rejects(prepare(time::seconds{9}), account::Error::StaleObservation) ||
        !rejects(prepare(time::seconds::zero()), account::Error::InvalidAgeLimit) ||
        !rejects(prepare(time::hours{25}), account::Error::InvalidAgeLimit)) {
        return 107;
    }
    observation.code.reset();
    if (!rejects(prepare(), account::Error::MissingCode)) {
        return 108;
    }
    observation.code = "0x00";
    if (!rejects(prepare(), account::Error::NonemptyOrInvalidCode) || store.calls != 0) {
        return 109;
    }
    observation = initial;
    currentHeads.safe.number = 43;
    if (!rejects(prepare(), finality::Error::InconsistentHeads) || store.calls != 0) {
        return 110;
    }
    currentHeads = heads;
    const auto wrongScope = prepare(time::seconds{10}, challenge::Scope{two, one});
    if (wrongScope ||
        wrongScope.error() != verify::CheckedPreparationFailure{verify::ConsumptionFailure{
                                  challenge::Error::MissingOrMismatch}} ||
        store.calls != 1 || store.consumed) {
        return 111;
    }
    for (const auto [outcome, error] : std::array{
             std::pair{challenge::Outcome::Expired, challenge::Error::Expired},
             std::pair{challenge::Outcome::Unavailable, challenge::Error::Unavailable},
             std::pair{challenge::Outcome::Indeterminate, challenge::Error::Indeterminate}}) {
        store.outcome = outcome;
        const auto before = store.calls;
        const auto result = prepare();
        if (result ||
            result.error() !=
                verify::CheckedPreparationFailure{verify::ConsumptionFailure{error}} ||
            store.calls != before + 1 || !store.matched || store.consumed) {
            return 112;
        }
    }
    store.outcome = challenge::Outcome::Consumed;
    auto prepared = prepare();
    if (!prepared || !store.consumed || store.calls != 5 ||
        prepared->account.account != message.account || prepared->account.block != heads.unsafe ||
        prepared->account.blockTime != initial.blockTime ||
        prepared->account.checkedAt != expected.identity.now ||
        prepared->account.finality != finality::Status::Unsafe) {
        return 113;
    }
    namespace json = onchain::encoding::json;
    const auto parsed = json::parse(prepared->request.body());
    const auto* wireMessage = parsed ? json::field(*parsed, "message") : nullptr;
    const auto* wireSignature = parsed ? json::field(*parsed, "signature") : nullptr;
    if (!wireMessage || wireMessage->text != original || !wireSignature ||
        wireSignature->text != "0x" + std::string{fixtureCompact} + "1c") {
        return 114;
    }
    const auto replay = prepare();
    if (replay ||
        replay.error() != verify::CheckedPreparationFailure{verify::ConsumptionFailure{
                              challenge::Error::AlreadyConsumed}} ||
        store.calls != 6) {
        return 115;
    }
    // Passive inspection must avoid signed time-point subtraction overflow.
    auto extreme = message;
    extreme.issuedAt = time::sys_seconds::min();
    extreme.expiresAt = time::sys_seconds::max();
    observation.blockTime = extreme.issuedAt;
    const auto extremeResult = account::inspectCurrentObservation(
        extreme, extreme.expiresAt - time::seconds{1}, observation, heads, time::hours{24});
    if (extremeResult ||
        extremeResult.error() != account::Failure{account::Error::StaleObservation}) {
        return 116;
    }
    return 0;
}

int check()
{
    const auto signature =
        crypto::Signature::fromCompact(fixtureBytes<64>(fixtureCompact), fixtureParity).value();
    const auto original = std::string{fixture} + std::string{resources};
    const verify::RequestPolicy expected{policy(), verify::Provider::X, "fixture_action", traits};
    Keccak keccak;
    Recovery recovery;
    auto input = original;
    auto action = std::string{expected.action};
    auto borrowed = expected;
    borrowed.action = action;
    const auto result =
        verify::VerifiedRequest::verify(input, borrowed, signature, keccak, recovery);
    input.clear();
    action.clear();
    if (!result || result->message().text != original ||
        result->message().account != expected.identity.account ||
        result->digest().toHex() != fixtureDigest || result->signature() != signature ||
        result->provider() != expected.provider || result->action() != expected.action ||
        keccak.inputs.size() != 3 || recovery.calls != 1) {
        return 22;
    }
    const auto preimage = std::string{"\x19"
                                      "Ethereum Signed Message:\n"} +
                          std::to_string(original.size()) + original;
    const auto key = fixtureBytes<65>(fixturePublicKey);
    const auto lowercase = fixtureLowerAddress.substr(2);
    if (!std::ranges::equal(keccak.inputs[0], std::as_bytes(std::span{lowercase})) ||
        !std::ranges::equal(keccak.inputs[1], std::as_bytes(std::span{preimage})) ||
        !std::ranges::equal(keccak.inputs[2], std::as_bytes(std::span{key}.subspan(1)))) {
        return 23;
    }
    for (std::size_t failAt{1}; failAt <= 3; ++failAt) {
        Keccak failing;
        Recovery recovering;
        failing.failAt = failAt;
        const auto failed =
            verify::VerifiedRequest::verify(original, expected, signature, failing, recovering);
        if (failed || failed.error() != verify::SignatureFailure{crypto::Error::ProviderFailure} ||
            failing.inputs.size() != failAt || recovering.calls != (failAt == 3 ? 1u : 0u)) {
            return 24;
        }
    }
    Keccak rejectedHash;
    Recovery rejectedRecovery;
    const auto invalid = verify::VerifiedRequest::verify(
        original + "\n- urn:verify:provider:x",
        expected,
        signature,
        rejectedHash,
        rejectedRecovery);
    if (invalid ||
        invalid.error() != verify::SignatureFailure{verify::RequestFailure{
                               verify::RequestError::ResourceMismatch}} ||
        !rejectedHash.inputs.empty() || rejectedRecovery.calls != 0) {
        return 25;
    }
    const auto wrongSpelling =
        changed(fixtureAddress, fixtureLowerAddress) + std::string{resources};
    const auto checksum = verify::VerifiedRequest::verify(
        wrongSpelling, expected, signature, rejectedHash, rejectedRecovery);
    if (checksum ||
        checksum.error() != verify::SignatureFailure{verify::SignatureError::ChecksumMismatch} ||
        rejectedHash.inputs.size() != 1 || rejectedRecovery.calls != 0) {
        return 26;
    }
    Keccak other;
    other.wrongAccount = true;
    const auto mismatch =
        verify::VerifiedRequest::verify(original, expected, signature, other, recovery);
    if (mismatch ||
        mismatch.error() != verify::SignatureFailure{verify::SignatureError::AccountMismatch}) {
        return 27;
    }
    Keccak failedHash;
    Recovery failedRecovery;
    failedRecovery.fail = true;
    const auto failure =
        verify::VerifiedRequest::verify(original, expected, signature, failedHash, failedRecovery);
    return !failure &&
                   failure.error() == verify::SignatureFailure{crypto::Error::InvalidSignature} &&
                   failedHash.inputs.size() == 2
               ? 0
               : 28;
}

}

int registryRead()
{
    namespace finality = onchain::base::finality;
    namespace abi = onchain::encoding::abi;
    using E = verify::RegistryError;
    const auto chain = core::UInt256::fromDecimal("84532").value();
    const auto registry =
        core::Address::fromHex("0x0000000000000000000000000000000000000011").value();
    const auto consumer =
        core::Address::fromHex("0x0000000000000000000000000000000000000022").value();
    const auto wallet =
        core::Address::fromHex("0x0000000000000000000000000000000000000033").value();
    const auto one = core::Hash256::fromHex("0x" + std::string(64, '1')).value();
    const auto two = core::Hash256::fromHex("0x" + std::string(64, '2')).value();
    const auto three = core::Hash256::fromHex("0x" + std::string(64, '3')).value();
    const finality::Heads heads{{chain, 42, one}, {chain, 40, two}, {chain, 38, three}};
    const verify::RegistryPolicy expected{
        {84532, 1723497000, 600},
        {chain, registry},
        consumer,
        wallet,
        heads.unsafe,
        1723496990,
        10};
    // Synthetic attestation envelope: signature structure only, no real signer claim.
    const auto wireSignature = "0x" + std::string{signature_fixture::fixtureCompact} + "1c";
    const auto make = [&](std::string_view signature, std::string_view hash) {
        return std::string{R"({"identityHash":")"} + std::string{hash} +
               R"(","expiration":1723497600,"signature":")" + std::string{signature} + "\"}";
    };
    const auto body = make(wireSignature, one.toHex());
    const auto read = verify::prepareRegistryRead(200, body, expected, heads);
    if (!read || read->block != heads.unsafe || read->call.target.address != registry ||
        read->call.target.chainId != chain || read->call.calldata.size() != 292) {
        return 140;
    }
    // Independent fixed Solidity ABI word offsets and selector from pinned Cast.
    const std::array<std::uint8_t, 4> selector{0x8a, 0xa4, 0xa4, 0xbc};
    const auto& data = read->call.calldata;
    const auto word = [&](std::size_t index) {
        return std::span{data}.subspan(4 + 32 * index, 32);
    };
    if (!std::ranges::equal(std::span{data}.first(4), selector) ||
        !std::ranges::equal(word(0).last(20), consumer.bytes()) ||
        !std::ranges::equal(word(1).last(20), wallet.bytes()) ||
        !std::ranges::equal(word(2), one.bytes()) ||
        !std::ranges::equal(word(3), core::UInt256::fromDecimal("1723497600").value().bytes()) ||
        !std::ranges::equal(word(4), core::UInt256::fromDecimal("160").value().bytes()) ||
        !std::ranges::equal(word(5), core::UInt256::fromDecimal("65").value().bytes()) ||
        !std::ranges::equal(
            std::span{data}.subspan(196, 64),
            signature_fixture::fixtureBytes<64>(signature_fixture::fixtureCompact)) ||
        data[260] != 28 || !std::ranges::all_of(std::span{data}.subspan(261), [](auto b) {
            return b == 0;
        })) {
        return 141;
    }
    std::array<std::uint8_t, 32> reply{};
    reply.back() = 1;
    const auto confirm = [&](const verify::RegistryRead& actual,
                             const verify::RegistryPolicy& policy,
                             const finality::Heads& currentHeads,
                             std::span<const std::uint8_t> bytes) {
        return verify::confirmRegistryRead(200, body, policy, currentHeads, {actual, bytes});
    };
    const auto rejects = [](const auto& result, verify::RegistryFailure error) {
        return !result && result.error() == error;
    };
    const auto result = confirm(*read, expected, heads, reply);
    if (!result || result->registry.address != registry || result->consumer != consumer ||
        result->wallet != wallet || result->identityHash != one || result->block != heads.unsafe ||
        result->finality != finality::Status::Unsafe || result->expiration != 1723497600) {
        return 142;
    }
    auto current = expected;
    current.consumer = wallet;
    if (!rejects(confirm(*read, current, heads, reply), E::ObservationMismatch)) {
        return 143;
    }
    current = expected;
    current.wallet = consumer;
    if (!rejects(confirm(*read, current, heads, reply), E::ObservationMismatch)) {
        return 144;
    }
    current = expected;
    current.registry.address = wallet;
    if (!rejects(confirm(*read, current, heads, reply), E::ObservationMismatch)) {
        return 145;
    }
    current = expected;
    current.block = heads.safe;
    if (!rejects(confirm(*read, current, heads, reply), E::NotCurrentHead)) {
        return 146;
    }
    current = expected;
    current.blockUnixSeconds -= 1;
    if (!rejects(confirm(*read, current, heads, reply), E::InvalidBlockTime)) {
        return 147;
    }
    current = expected;
    current.response.nowUnixSeconds = 1723497600;
    if (!rejects(
            confirm(*read, current, heads, reply),
            verify::OnchainInspectionFailure{verify::OnchainInspectionError::Expired})) {
        return 148;
    }
    current = expected;
    auto actual = *read;
    actual.call.calldata.back() = 1;
    if (!rejects(confirm(actual, current, heads, reply), E::ObservationMismatch)) {
        return 149;
    }
    actual = *read;
    actual.block.hash = two;
    if (!rejects(confirm(actual, current, heads, reply), E::ObservationMismatch)) {
        return 150;
    }
    auto changed = heads;
    changed.safe.number = 43;
    if (!rejects(confirm(*read, current, changed, reply), finality::Error::InconsistentHeads)) {
        return 151;
    }
    if (!rejects(
            verify::confirmRegistryRead(
                200, make(wireSignature, two.toHex()), current, heads, {*read, reply}),
            E::ObservationMismatch) ||
        !rejects(
            verify::prepareRegistryRead(
                200, make(wireSignature.substr(0, 130) + "00", one.toHex()), current, heads),
            onchain::crypto::Error::InvalidParity)) {
        return 152;
    }
    reply.back() = 0;
    if (!rejects(confirm(*read, current, heads, reply), E::Rejected)) {
        return 153;
    }
    reply.back() = 2;
    if (confirm(*read, current, heads, reply) ||
        confirm(*read, current, heads, std::span<const std::uint8_t>{}) ||
        confirm(*read, current, heads, std::span{reply}.first(31))) {
        return 154;
    }
    reply.back() = 1;
    reply.front() = 1;
    if (confirm(*read, current, heads, reply)) {
        return 155;
    }
    current = expected;
    current.registry.address = core::Address{core::Address::Bytes{}};
    return rejects(verify::prepareRegistryRead(200, body, current, heads), E::InvalidPolicy) ? 0
                                                                                             : 156;
}

int onchainInspection()
{
    using E = verify::OnchainInspectionError;
    const verify::OnchainInspectionPolicy expected{84532, 1723497000, 600};
    // Inert byte patterns for syntax only, not a cryptographic signature fixture.
    const auto make = [](std::string_view expiration,
                         std::string_view identity,
                         std::string_view signature) {
        return std::string{R"({"identityHash":")"} + std::string{identity} + R"(","expiration":)" +
               std::string{expiration} + R"(,"signature":")" + std::string{signature} + "\"}";
    };
    const auto hash = "0x" + std::string(64, '1');
    const auto inert = "0x" + std::string(130, '0');
    const auto body = make("1723497600", hash, inert);
    const auto result = verify::inspectOnchainResponse(200, body, expected);
    const auto bad = [&](std::string_view input, E error) {
        const auto observation = verify::inspectOnchainResponse(200, input, expected);
        return !observation && observation.error() == verify::OnchainInspectionFailure{error};
    };
    if (!result || result->expiration != 1723497600 || result->remainingSeconds != 600 ||
        !bad(make("1723497000", hash, inert), E::Expired) ||
        !bad(make("1723497601", hash, inert), E::LifetimeExceeded) ||
        !bad(make("1099511627776", hash, inert), E::InvalidSchema) ||
        !bad(make("1723497600.0", hash, inert), E::InvalidSchema) ||
        !bad(make("1e10", hash, inert), E::InvalidSchema) ||
        !bad(make("-1", hash, inert), E::InvalidSchema) ||
        !bad(make("1723497600", "0x" + std::string(64, '0'), inert), E::InvalidSchema) ||
        !bad(make("1723497600", hash, "0x..."), E::InvalidSchema) || !bad("{}", E::InvalidSchema) ||
        !bad(std::string(verify::maximumResponseSize + 1, ' '), E::SizeLimit)) {
        return 41;
    }
    const auto extra = body.substr(0, body.size() - 1) + R"(,"wallet":"untrusted"})";
    const auto duplicate = body.substr(0, body.size() - 1) + R"(,"expiration":1723497600})";
    const auto repeated = verify::inspectOnchainResponse(200, duplicate, expected);
    const auto status = verify::inspectOnchainResponse(404, body, expected);
    const auto mainnet =
        verify::inspectOnchainResponse(200, body, {8453, expected.nowUnixSeconds, 600});
    return bad(extra, E::InvalidSchema) && !repeated &&
                   repeated.error() ==
                       verify::OnchainInspectionFailure{
                           onchain::encoding::json::Error::DuplicateKey} &&
                   !status &&
                   status.error() == verify::OnchainInspectionFailure{E::UnsupportedStatus} &&
                   !mainnet && mainnet.error() == verify::OnchainInspectionFailure{E::InvalidPolicy}
               ? 0
               : 42;
}

int run(std::string_view scenario)
{
    if (scenario == "onchain-registry") {
        return registryRead();
    }
    if (scenario == "onchain-preparation") {
        return signature_fixture::onchainPreparation();
    }
    if (scenario == "onchain-inspection") {
        return onchainInspection();
    }
    if (scenario == "token-consumption") {
        return signature_fixture::backend(true);
    }
    if (scenario == "checked-backend") {
        return signature_fixture::checkedBackend();
    }
    if (scenario == "backend") {
        return signature_fixture::backend();
    }
    if (scenario == "consumption") {
        return signature_fixture::consumption();
    }
    if (scenario == "signature") {
        return signature_fixture::check();
    }
    if (scenario == "resources") {
        return resourceChecks();
    }
    if (scenario == "resource-policy") {
        return resourcePolicyChecks();
    }
    if (scenario == "documented-traits") {
        return documentedTraitChecks();
    }
    if (scenario == "reports") {
        const auto result = verify::decodeResponse(200, success, policy());
        if (!result || !std::holds_alternative<verify::TokenReport>(*result)) {
            return 1;
        }
        const auto& record = std::get<verify::TokenReport>(*result);
        if (record.wallet != policy().wallet || record.action != policy().action ||
            record.token != "synthetic-token") {
            return 2;
        }
        const auto absent =
            verify::decodeResponse(404, R"({"error":"verification_not_found"})", policy());
        const auto traits = verify::decodeResponse(
            400,
            R"({"code":9,"message":"verification_traits_not_satisfied","details":[]})",
            policy());
        const auto unauthorized =
            verify::decodeResponse(401, R"({"error":"unauthorized"})", policy());
        return absent && traits && unauthorized &&
                       std::get<verify::Rejection>(*absent) ==
                           verify::Rejection::VerificationNotFound &&
                       std::get<verify::Rejection>(*traits) ==
                           verify::Rejection::TraitsNotSatisfied &&
                       std::get<verify::Rejection>(*unauthorized) == verify::Rejection::Unauthorized
                   ? 0
                   : 3;
    }
    if (scenario == "correlation") {
        auto expected = policy();
        expected.action = "other";
        const auto action = verify::decodeResponse(200, success, expected);
        expected = policy();
        expected.wallet =
            core::Address::fromHex("0x0000000000000000000000000000000000000044").value();
        const auto wallet = verify::decodeResponse(200, success, expected);
        expected.action = "";
        const auto invalid = verify::decodeResponse(200, success, expected);
        return !action && action.error() == verify::Failure{verify::Error::ActionMismatch} &&
                       !wallet &&
                       wallet.error() == verify::Failure{verify::Error::WalletMismatch} &&
                       !invalid && invalid.error() == verify::Failure{verify::Error::InvalidPolicy}
                   ? 0
                   : 4;
    }
    if (scenario == "malformed") {
        for (
            const auto body :
            {"null",
             "[]",
             "{}",
             R"({"token":42})",
             R"({"token":"","action":"fixture_action","wallet":"0x0000000000000000000000000000000000000033"})",
             R"({"token":"a b","action":"fixture_action","wallet":"0x0000000000000000000000000000000000000033"})"}) {
            if (!fails(200, body, verify::Error::InvalidSchema)) {
                return 5;
            }
        }
        const auto duplicate =
            verify::decodeResponse(200, R"({"token":"a","token":"b"})", policy());
        if (duplicate ||
            duplicate.error() != verify::Failure{onchain::encoding::json::Error::DuplicateKey}) {
            return 6;
        }
        return fails(404, success, verify::Error::InvalidSchema) &&
                       fails(200, R"({"error":"unauthorized"})", verify::Error::InvalidSchema) &&
                       fails(
                           400,
                           R"({"code":9,"message":"verification_traits_not_satisfied","details":[1]})",
                           verify::Error::InvalidSchema) &&
                       fails(429, "{}", verify::Error::UnsupportedStatus) &&
                       fails(500, "{}", verify::Error::UnsupportedStatus)
                   ? 0
                   : 7;
    }
    if (scenario == "limits") {
        const auto body = std::string(verify::maximumResponseSize + 1, ' ');
        return fails(200, body, verify::Error::SizeLimit) ? 0 : 8;
    }
    return 9;
}

}

int main(int argc, char** argv)
{
    return argc == 2 ? run(argv[1]) : 10;
}
