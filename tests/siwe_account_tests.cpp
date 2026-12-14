#include <array>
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

import onchain.core;
import onchain.crypto;
import onchain.identity.siwe;
import onchain.identity.siwe.verification;
import onchain.identity.siwe.challenge;
import onchain.identity.siwe.account;
import onchain.base.finality;

namespace {

namespace core = onchain::core;

namespace crypto = onchain::crypto;

namespace siwe = onchain::identity::siwe;

namespace verification = siwe::verification;

namespace challenge = siwe::challenge;

namespace account = siwe::account;

namespace finality = onchain::base::finality;

namespace time = std::chrono;

#include "support/siwe_fixture.hpp"
#include "support/siwe_challenge_fixture.hpp"

/** @brief Test-only store; validates exact request and never retains borrowed data. */
class StoreProbe final : public challenge::Store {
public:
    explicit StoreProbe(const siwe::Policy& expected, std::string_view message = fixture)
        : m_expected{expected}, m_message{message}
    {
    }

    auto compareAndConsume(const challenge::Request& request) noexcept
        -> challenge::Outcome override
    {
        ++calls;
        matched = request.scope == expectedScope && request.account == m_expected.account &&
                  request.chainId == m_expected.chainId && request.domain == m_expected.domain &&
                  request.uri == m_expected.uri && request.nonce == m_expected.nonce &&
                  request.message == m_message &&
                  request.digest == *core::Hash256::fromHex(fixtureDigest) &&
                  request.issuedAt == m_expected.now - time::minutes{1} &&
                  request.expiresAt == m_expected.now + time::minutes{4} &&
                  request.checkedAt == m_expected.now;
        return matched ? outcome : challenge::Outcome::MissingOrMismatch;
    }

    unsigned calls{};
    bool matched{};
    challenge::Outcome outcome{challenge::Outcome::Consumed};

private:
    const siwe::Policy& m_expected;
    std::string_view m_message;
};

/** @brief Check atomic boundary request correlation without simulating persistence. */
class SessionProbe final : public account::SessionStore {
public:
    SessionProbe(
        const siwe::Policy& expected,
        account::SessionIntent intent,
        const account::Observation& observation,
        std::string_view text = fixture)
        : challengeProbe{expected, text}, m_expected{expected}, m_intent{intent},
          m_observation{observation}
    {
    }

    auto compareAndEstablish(const account::SessionCommitRequest& request) noexcept
        -> challenge::Outcome override
    {
        const auto& record = request.record;
        matched = record.relyingParty == expectedScope.relyingParty &&
                  record.intent.id == m_intent.id &&
                  record.intent.expiresAt == m_intent.expiresAt &&
                  record.account.account == m_expected.account &&
                  record.account.block == m_observation.block &&
                  record.account.blockTime == m_observation.blockTime &&
                  record.account.checkedAt == m_expected.now &&
                  record.account.finality == finality::Status::Unsafe;
        if (!matched) {
            return challenge::Outcome::MissingOrMismatch;
        }
        return challengeProbe.compareAndConsume(request.challengeRequest);
    }

    StoreProbe challengeProbe;
    bool matched{};

private:
    const siwe::Policy& m_expected;
    account::SessionIntent m_intent;
    account::Observation m_observation;
};

class LifecycleProbe final : public account::SessionLifecycleStore {
public:
    explicit LifecycleProbe(account::SessionState initial) : state{initial}
    {
    }

    auto read(const account::SessionLookup& lookup) noexcept
        -> std::expected<std::optional<account::SessionState>, account::SessionReadError> override
    {
        ++reads;
        matched = lookup.relyingParty == expectedScope.relyingParty && lookup.id == hash(4) &&
                  lookup.account == policy().account && lookup.chainId == policy().chainId &&
                  lookup.checkedAt == policy().now;
        return state;
    }

    auto compareAndRevoke(const account::SessionLookup& lookup) noexcept
        -> account::RevocationOutcome override
    {
        ++revocations;
        matched = lookup.relyingParty == expectedScope.relyingParty && lookup.id == hash(4) &&
                  lookup.account == policy().account && lookup.chainId == policy().chainId &&
                  lookup.checkedAt == policy().now;
        return outcome;
    }

    std::expected<std::optional<account::SessionState>, account::SessionReadError> state;
    account::RevocationOutcome outcome{account::RevocationOutcome::Revoked};
    unsigned reads{};
    unsigned revocations{};
    bool matched{};
};

int lifecycle()
{
    using account::RevocationOutcome;
    using account::SessionLifecycleError;
    const auto current = policy();
    const account::SessionLookup lookup{
        expectedScope.relyingParty, hash(4), current.account, current.chainId, current.now};
    const account::SessionState initial{
        {lookup.relyingParty,
         {lookup.id, current.now + time::minutes{3}},
         {lookup.account,
          {lookup.chainId, 42, hash(1)},
          current.now - time::seconds{10},
          current.now - time::seconds{5},
          finality::Status::Unsafe}},
        current.now,
        std::nullopt};
    LifecycleProbe store{initial};
    const auto rejects = [](const auto& result, SessionLifecycleError error) {
        return !result && result.error() == error;
    };
    auto invalid = lookup;
    invalid.id = hash(0);
    if (!rejects(account::inspectSession(invalid, store), SessionLifecycleError::InvalidIdentity) ||
        !rejects(account::revokeSession(invalid, store), SessionLifecycleError::InvalidIdentity) ||
        store.reads != 0 || store.revocations != 0) {
        return 60;
    }
    invalid = lookup;
    invalid.chainId = core::UInt256::fromDecimal("1").value();
    if (!rejects(account::inspectSession(invalid, store), SessionLifecycleError::InvalidIdentity) ||
        store.reads != 0) {
        return 61;
    }
    const auto active = account::inspectSession(lookup, store);
    if (!active || active->record.intent.id != lookup.id || active->observedAt != current.now ||
        store.reads != 1 || !store.matched) {
        return 62;
    }
    store.state = std::nullopt;
    if (!rejects(
            account::inspectSession(lookup, store), SessionLifecycleError::MissingOrMismatch)) {
        return 63;
    }
    store.state = std::unexpected{account::SessionReadError::Unavailable};
    if (!rejects(account::inspectSession(lookup, store), SessionLifecycleError::Unavailable)) {
        return 64;
    }
    store.state = std::unexpected{account::SessionReadError::InvalidRecord};
    if (!rejects(account::inspectSession(lookup, store), SessionLifecycleError::InvalidRecord)) {
        return 65;
    }
    for (int mutation{}; mutation < 11; ++mutation) {
        auto state = initial;
        auto expected = SessionLifecycleError::InvalidRecord;
        switch (mutation) {
        case 0:
            state.record.relyingParty = hash(9);
            expected = SessionLifecycleError::MissingOrMismatch;
            break;
        case 1:
            state.record.intent.id = hash(9);
            expected = SessionLifecycleError::MissingOrMismatch;
            break;
        case 2:
            state.record.account.account = core::Address{core::Address::Bytes{}};
            expected = SessionLifecycleError::MissingOrMismatch;
            break;
        case 3:
            state.record.account.block.chainId = core::UInt256::fromDecimal("8453").value();
            expected = SessionLifecycleError::MissingOrMismatch;
            break;
        case 4:
            state.record.account.block.hash = hash(0);
            break;
        case 5:
            state.record.account.finality = finality::Status::Unknown;
            break;
        case 6:
            state.record.account.blockTime = current.now + time::seconds{1};
            break;
        case 7:
            state.record.intent.expiresAt = state.record.account.checkedAt;
            break;
        case 8:
            state.observedAt -= time::seconds{1};
            break;
        case 9:
            state.revokedAt = state.observedAt + time::seconds{1};
            break;
        case 10:
            state.revokedAt = state.record.account.checkedAt - time::seconds{1};
            break;
        }
        store.state = state;
        if (!rejects(account::inspectSession(lookup, store), expected)) {
            return 66;
        }
    }
    auto state = initial;
    state.observedAt = state.record.intent.expiresAt;
    store.state = state;
    if (!rejects(account::inspectSession(lookup, store), SessionLifecycleError::Expired)) {
        return 67;
    }
    state.revokedAt = current.now;
    store.state = state;
    if (!rejects(account::inspectSession(lookup, store), SessionLifecycleError::Revoked)) {
        return 68;
    }
    const auto reads = store.reads;
    if (!account::revokeSession(lookup, store) || store.revocations != 1 || !store.matched) {
        return 69;
    }
    for (const auto [outcome, error] : std::array{
             std::pair{RevocationOutcome::AlreadyRevoked, SessionLifecycleError::AlreadyRevoked},
             std::pair{
                 RevocationOutcome::MissingOrMismatch, SessionLifecycleError::MissingOrMismatch},
             std::pair{RevocationOutcome::Unavailable, SessionLifecycleError::Unavailable},
             std::pair{RevocationOutcome::Indeterminate, SessionLifecycleError::Indeterminate},
             std::pair{static_cast<RevocationOutcome>(99), SessionLifecycleError::Indeterminate}}) {
        store.outcome = outcome;
        const auto before = store.revocations;
        if (!rejects(account::revokeSession(lookup, store), error) ||
            store.revocations != before + 1 || store.reads != reads || !store.matched) {
            return 70;
        }
    }
    return 0;
}

int run(std::string_view scenario)
{
    if (scenario == "session-lifecycle") {
        return lifecycle();
    }
    const auto signature =
        crypto::Signature::fromCompact(fixtureBytes<64>(fixtureCompact), fixtureParity);
    if (!signature) {
        return 1;
    }
    const Keccak keccak{};
    const Recovery recovery{};
    auto current = policy();
    const auto verified =
        verification::VerifiedMessage::verify(fixture, current, *signature, keccak, recovery);
    if (!verified) {
        return 2;
    }
    const auto original = finality::Heads{
        {current.chainId, 42, expectedScope.relyingParty},
        {current.chainId, 40, expectedScope.session},
        {current.chainId, 38, hash(3)}};
    auto heads = original;
    const auto initial =
        account::Observation{current.account, heads.unsafe, current.now - time::seconds{10}, "0x"};
    auto observation = initial;
    using account::Error;
    using account::Failure;
    const auto check = [&](time::seconds age = time::seconds{10}) {
        return account::check(*verified, current, observation, heads, age);
    };
    const auto rejects = [](const std::expected<account::Result, Failure>& result,
                            const Failure& error) {
        return !result && result.error() == error;
    };

    if (scenario == "extended-consumption") {
        const std::array<std::string_view, 1> resources{"https://example.invalid/terms"};
        siwe::ExtendedPolicy extended{
            current, "Accept terms", "2024-02-29T00:00:30Z", "request-1", resources};
        auto text = changed("\n\n\nURI", "\n\nAccept terms\n\nURI");
        text += "\nNot Before: 2024-02-29T00:00:30Z\nRequest ID: request-1"
                "\nResources:\n- https://example.invalid/terms";
        // Scripted providers exercise exact policy/store composition, not real signatures.
        const Keccak extendedKeccak{};
        const Recovery extendedRecovery{};
        const auto signedMessage = verification::VerifiedMessage::verifyExtended(
            text, extended, *signature, extendedKeccak, extendedRecovery);
        if (!signedMessage || signedMessage->message().text != text) {
            return 30;
        }
        StoreProbe store{current, text};
        const auto consume = [&] {
            return account::checkAndConsumeExtended(
                *signedMessage,
                extended,
                observation,
                heads,
                time::seconds{10},
                expectedScope,
                store);
        };
        extended.requestId = "other";
        if (consume() || store.calls != 0) {
            return 31;
        }
        extended.requestId = "request-1";
        observation.code = "0x01";
        if (consume() || store.calls != 0) {
            return 32;
        }
        observation = initial;
        if (account::checkAndConsume(
                *signedMessage,
                current,
                observation,
                heads,
                time::seconds{10},
                expectedScope,
                store) ||
            store.calls != 0) {
            return 33;
        }
        const auto accepted = consume();
        if (!accepted || accepted->block != initial.block || store.calls != 1 || !store.matched) {
            return 34;
        }
        store.outcome = challenge::Outcome::AlreadyConsumed;
        const auto repeated = consume();
        const auto* failure =
            repeated ? nullptr : std::get_if<challenge::Failure>(&repeated.error());
        return failure && *failure == challenge::Failure{challenge::Error::AlreadyConsumed} &&
                       store.calls == 2
                   ? 0
                   : 35;
    }
    if (scenario == "session-establishment") {
        const account::SessionIntent validIntent{hash(4), current.now + time::minutes{3}};
        auto intent = validIntent;
        auto scope = expectedScope;
        SessionProbe store{current, validIntent, initial};
        const auto establish = [&] {
            return account::establishSession(
                *verified, current, observation, heads, time::seconds{10}, scope, intent, store);
        };
        const auto rejected = [&](const auto& result, account::SessionFailure error) {
            return !result && result.error() == error && store.challengeProbe.calls == 0;
        };
        intent.id = hash(0);
        if (!rejected(establish(), account::SessionError::InvalidSessionId)) {
            return 40;
        }
        intent.id = scope.session;
        if (!rejected(establish(), account::SessionError::InvalidSessionId)) {
            return 41;
        }
        intent = validIntent;
        intent.expiresAt = current.now;
        if (!rejected(establish(), account::SessionError::InvalidExpiration)) {
            return 42;
        }
        intent.expiresAt = current.now + time::minutes{5};
        if (!rejected(establish(), account::SessionError::InvalidExpiration)) {
            return 43;
        }
        intent = validIntent;
        observation.code = "0x01";
        if (!rejected(establish(), account::Failure{Error::NonemptyOrInvalidCode})) {
            return 44;
        }
        observation = initial;
        scope.session = hash(0);
        if (!rejected(establish(), challenge::Failure{challenge::Error::InvalidScope})) {
            return 45;
        }
        scope = expectedScope;
        const auto committed = establish();
        if (!committed || committed->intent.id != validIntent.id ||
            committed->intent.expiresAt != validIntent.expiresAt ||
            committed->relyingParty != scope.relyingParty ||
            committed->account.block != initial.block || !store.matched ||
            !store.challengeProbe.matched || store.challengeProbe.calls != 1) {
            return 46;
        }
        const std::array outcomes{
            challenge::Outcome::AlreadyConsumed,
            challenge::Outcome::MissingOrMismatch,
            challenge::Outcome::Expired,
            challenge::Outcome::Unavailable,
            challenge::Outcome::Indeterminate,
            static_cast<challenge::Outcome>(99)};
        const std::array errors{
            challenge::Error::AlreadyConsumed,
            challenge::Error::MissingOrMismatch,
            challenge::Error::Expired,
            challenge::Error::Unavailable,
            challenge::Error::Indeterminate,
            challenge::Error::Indeterminate};
        for (std::size_t i{}; i < outcomes.size(); ++i) {
            store.challengeProbe.outcome = outcomes[i];
            const auto failed = establish();
            if (failed ||
                failed.error() != account::SessionFailure{challenge::Failure{errors[i]}} ||
                store.challengeProbe.calls != i + 2) {
                return 47;
            }
        }
        const std::array<std::string_view, 1> resources{"https://example.invalid/terms"};
        siwe::ExtendedPolicy extended{
            current, "Accept terms", "2024-02-29T00:00:30Z", "request-1", resources};
        auto text = changed("\n\n\nURI", "\n\nAccept terms\n\nURI");
        text += "\nNot Before: 2024-02-29T00:00:30Z\nRequest ID: request-1"
                "\nResources:\n- https://example.invalid/terms";
        const Keccak extendedKeccak{};
        const Recovery extendedRecovery{};
        const auto signedMessage = verification::VerifiedMessage::verifyExtended(
            text, extended, *signature, extendedKeccak, extendedRecovery);
        if (!signedMessage) {
            return 48;
        }
        SessionProbe extendedStore{current, validIntent, initial, text};
        const auto establishExtended = [&] {
            return account::establishSessionExtended(
                *signedMessage,
                extended,
                observation,
                heads,
                time::seconds{10},
                scope,
                validIntent,
                extendedStore);
        };
        extended.requestId = "other";
        const auto invalid = establishExtended();
        if (invalid || extendedStore.challengeProbe.calls != 0) {
            return 49;
        }
        extended.requestId = "request-1";
        return establishExtended() && extendedStore.challengeProbe.calls == 1 &&
                       extendedStore.challengeProbe.matched && extendedStore.matched
                   ? 0
                   : 50;
    }

    if (scenario == "checked-consumption") {
        StoreProbe store{current};
        auto scope = expectedScope;
        const auto consume = [&](time::seconds age = time::seconds{10}) {
            return account::checkAndConsume(
                *verified, current, observation, heads, age, scope, store);
        };
        const auto rejectAccount = [&](const auto& result, Failure error) {
            const auto* actual = result ? nullptr : std::get_if<Failure>(&result.error());
            return actual && *actual == error && store.calls == 0;
        };
        observation.code = "0x01";
        if (!rejectAccount(consume(), Error::NonemptyOrInvalidCode)) {
            return 23;
        }
        observation = initial;
        observation.block = heads.safe;
        if (!rejectAccount(consume(), Error::NotCurrentHead)) {
            return 24;
        }
        observation = initial;
        if (!rejectAccount(consume(time::seconds{9}), Error::StaleObservation)) {
            return 25;
        }
        current.nonce = "Fixture124";
        if (!rejectAccount(consume(), siwe::Error::NonceMismatch)) {
            return 26;
        }
        current = policy();
        scope.session = hash(0);
        const auto invalidScope = consume();
        const auto* scopeError =
            invalidScope ? nullptr : std::get_if<challenge::Failure>(&invalidScope.error());
        if (!scopeError || *scopeError != challenge::Failure{challenge::Error::InvalidScope} ||
            store.calls != 0) {
            return 27;
        }
        scope = expectedScope;
        const auto result = consume();
        if (!result || result->account != initial.account || result->block != initial.block ||
            result->blockTime != initial.blockTime || result->checkedAt != current.now ||
            result->finality != finality::Status::Unsafe || store.calls != 1 || !store.matched) {
            return 28;
        }
        const std::array outcomes{
            challenge::Outcome::AlreadyConsumed,
            challenge::Outcome::MissingOrMismatch,
            challenge::Outcome::Expired,
            challenge::Outcome::Unavailable,
            challenge::Outcome::Indeterminate,
            static_cast<challenge::Outcome>(99)};
        const std::array errors{
            challenge::Error::AlreadyConsumed,
            challenge::Error::MissingOrMismatch,
            challenge::Error::Expired,
            challenge::Error::Unavailable,
            challenge::Error::Indeterminate,
            challenge::Error::Indeterminate};
        for (std::size_t i{}; i < outcomes.size(); ++i) {
            store.outcome = outcomes[i];
            const auto rejected = consume();
            const auto* error =
                rejected ? nullptr : std::get_if<challenge::Failure>(&rejected.error());
            if (!error || *error != challenge::Failure{errors[i]} || store.calls != i + 2 ||
                !store.matched) {
                return 29;
            }
        }
        return 0;
    }

    if (scenario == "current") {
        const auto result = check();
        if (!result || result->account != current.account || result->block != initial.block ||
            result->blockTime != initial.blockTime || result->checkedAt != current.now ||
            result->finality != finality::Status::Unsafe) {
            return 3;
        }
        heads.safe = heads.unsafe;
        const auto safe = check();
        if (!safe || safe->finality != finality::Status::Safe) {
            return 4;
        }
        heads.finalized = heads.safe;
        const auto finalized = check();
        return finalized && finalized->finality == finality::Status::Finalized ? 0 : 5;
    }
    if (scenario == "identity") {
        observation.account = *core::Address::fromHex("0x0000000000000000000000000000000000000033");
        if (!rejects(check(), Failure{Error::AccountMismatch})) {
            return 6;
        }
        observation = initial;
        observation.block.chainId = *core::UInt256::fromDecimal("8453");
        if (!rejects(check(), Failure{Error::ChainMismatch})) {
            return 7;
        }
        observation = initial;
        observation.block.hash = hash(9);
        if (!rejects(check(), Failure{Error::NotCurrentHead})) {
            return 8;
        }
        observation.block = heads.safe;
        if (!rejects(check(), Failure{Error::NotCurrentHead})) {
            return 9;
        }
        observation = initial;
        observation.block.hash = hash(0);
        if (!rejects(check(), Failure{finality::Error::InvalidIdentity})) {
            return 10;
        }
        observation = initial;
        heads.safe.number = 43;
        if (!rejects(check(), Failure{finality::Error::InconsistentHeads})) {
            return 11;
        }
        heads = original;
        current.nonce = "Fixture124";
        return rejects(check(), Failure{siwe::Error::NonceMismatch}) ? 0 : 12;
    }
    if (scenario == "time") {
        if (!rejects(check(time::seconds{0}), Failure{Error::InvalidAgeLimit}) ||
            !rejects(check(time::hours{24} + time::seconds{1}), Failure{Error::InvalidAgeLimit}) ||
            !rejects(check(time::seconds{9}), Failure{Error::StaleObservation})) {
            return 13;
        }
        observation.blockTime = current.now + time::seconds{1};
        if (!rejects(check(), Failure{Error::InvalidBlockTime})) {
            return 14;
        }
        observation.blockTime = current.now - time::seconds{61};
        if (!rejects(check(time::minutes{5}), Failure{Error::InvalidBlockTime})) {
            return 15;
        }
        observation.blockTime = time::sys_seconds::min();
        if (!rejects(check(), Failure{Error::InvalidBlockTime})) {
            return 16;
        }
        observation = initial;
        current.now += time::minutes{4};
        return rejects(check(), Failure{siwe::Error::OutsideWindow}) ? 0 : 17;
    }
    if (scenario == "code") {
        observation.code = std::nullopt;
        if (!rejects(check(), Failure{Error::MissingCode})) {
            return 18;
        }
        for (const std::string_view code :
             {"",
              "0x0",
              "0x00",
              "0X",
              "0xgg",
              "null",
              "0xef01000000000000000000000000000000000000000022"}) {
            observation.code = code;
            if (!rejects(check(), Failure{Error::NonemptyOrInvalidCode})) {
                return 19;
            }
        }
        const std::string oversized(100000, '0');
        observation.code = oversized;
        if (!rejects(check(), Failure{Error::NonemptyOrInvalidCode})) {
            return 20;
        }
        observation.code = "0x";
        return check() ? 0 : 21;
    }
    return 22;
}

}

int main(int argc, char** argv)
{
    return argc == 2 ? run(argv[1]) : 1;
}
