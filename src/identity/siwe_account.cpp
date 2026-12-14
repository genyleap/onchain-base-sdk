module;

#include <chrono>
#include <expected>
#include <string_view>
#include <variant>

module onchain.identity.siwe.account;

import onchain.base.finality;
import onchain.identity.siwe;
import onchain.identity.siwe.verification;
import onchain.identity.siwe.challenge;

namespace onchain::identity::siwe::account {

namespace {

template <typename Validate>
auto checkImpl(
    const verification::VerifiedMessage& verified,
    const siwe::Policy& current,
    const Observation& observation,
    const base::finality::Heads& heads,
    std::chrono::seconds maximumAge,
    Validate validate) -> std::expected<Result, Failure>
{
    if (maximumAge <= std::chrono::seconds::zero() || maximumAge > std::chrono::hours{24}) {
        return std::unexpected{Failure{Error::InvalidAgeLimit}};
    }
    const auto message = verified.message();
    const auto validated = validate(message.text);
    if (!validated) {
        return std::unexpected{Failure{validated.error()}};
    }
    return inspectCurrentObservation(*validated, current.now, observation, heads, maximumAge);
}

}

auto inspectCurrentObservation(
    const siwe::Message& message,
    std::chrono::sys_seconds now,
    const Observation& observation,
    const base::finality::Heads& heads,
    std::chrono::seconds maximumAge) -> std::expected<Result, Failure>
{
    if (maximumAge <= std::chrono::seconds::zero() || maximumAge > std::chrono::hours{24}) {
        return std::unexpected{Failure{Error::InvalidAgeLimit}};
    }
    if (now < message.issuedAt || now >= message.expiresAt) {
        return std::unexpected{Failure{siwe::Error::OutsideWindow}};
    }
    if (observation.account != message.account) {
        return std::unexpected{Failure{Error::AccountMismatch}};
    }
    if (observation.block.chainId != message.chainId) {
        return std::unexpected{Failure{Error::ChainMismatch}};
    }
    const auto status = base::finality::classify(heads, observation.block);
    if (!status) {
        return std::unexpected{Failure{status.error()}};
    }
    if (observation.block != heads.unsafe) {
        return std::unexpected{Failure{Error::NotCurrentHead}};
    }
    if (observation.blockTime < message.issuedAt || observation.blockTime > now) {
        return std::unexpected{Failure{Error::InvalidBlockTime}};
    }
    // Avoid subtracting two unbounded signed time points.
    if (now >= std::chrono::sys_seconds::min() + maximumAge &&
        observation.blockTime < now - maximumAge) {
        return std::unexpected{Failure{Error::StaleObservation}};
    }
    if (!observation.code) {
        return std::unexpected{Failure{Error::MissingCode}};
    }
    if (*observation.code != "0x") {
        return std::unexpected{Failure{Error::NonemptyOrInvalidCode}};
    }
    return Result{observation.account, observation.block, observation.blockTime, now, *status};
}

auto check(
    const verification::VerifiedMessage& verified,
    const siwe::Policy& current,
    const Observation& observation,
    const base::finality::Heads& heads,
    std::chrono::seconds maximumAge) -> std::expected<Result, Failure>
{
    return checkImpl(
        verified, current, observation, heads, maximumAge, [&current](std::string_view text) {
            return siwe::validate(text, current);
        });
}

auto checkExtended(
    const verification::VerifiedMessage& verified,
    const siwe::ExtendedPolicy& current,
    const Observation& observation,
    const base::finality::Heads& heads,
    std::chrono::seconds maximumAge) -> std::expected<Result, Failure>
{
    return checkImpl(
        verified,
        current.identity,
        observation,
        heads,
        maximumAge,
        [&current](std::string_view text) {
            return siwe::validateExtended(text, current);
        });
}

auto checkAndConsume(
    const verification::VerifiedMessage& verified,
    const siwe::Policy& current,
    const Observation& observation,
    const base::finality::Heads& heads,
    std::chrono::seconds maximumAge,
    const challenge::Scope& scope,
    challenge::Store& store) -> std::expected<Result, CheckedConsumptionFailure>
{
    const auto checked = check(verified, current, observation, heads, maximumAge);
    if (!checked) {
        return std::unexpected{CheckedConsumptionFailure{checked.error()}};
    }
    const auto consumed = challenge::consume(verified, current, scope, store);
    if (!consumed) {
        return std::unexpected{CheckedConsumptionFailure{consumed.error()}};
    }
    return *checked;
}

auto checkAndConsumeExtended(
    const verification::VerifiedMessage& verified,
    const siwe::ExtendedPolicy& current,
    const Observation& observation,
    const base::finality::Heads& heads,
    std::chrono::seconds maximumAge,
    const challenge::Scope& scope,
    challenge::Store& store) -> std::expected<Result, CheckedConsumptionFailure>
{
    const auto checked = checkExtended(verified, current, observation, heads, maximumAge);
    if (!checked) {
        return std::unexpected{CheckedConsumptionFailure{checked.error()}};
    }
    const auto consumed = challenge::consumeExtended(verified, current, scope, store);
    if (!consumed) {
        return std::unexpected{CheckedConsumptionFailure{consumed.error()}};
    }
    return *checked;
}

namespace {

/** @brief Adapt the existing one-shot challenge boundary to a single atomic commit. */
class SessionCommitAdapter final : public challenge::Store {
public:
    SessionCommitAdapter(SessionStore& store, const EstablishedSession& record) noexcept
        : m_store{store}, m_record{record}
    {
    }

    auto compareAndConsume(const challenge::Request& request) noexcept
        -> challenge::Outcome override
    {
        return m_store.compareAndEstablish({request, m_record});
    }

private:
    SessionStore& m_store;
    const EstablishedSession& m_record;
};

template <typename Check, typename Consume>
auto establishImpl(
    const verification::VerifiedMessage& verified,
    const siwe::Policy& current,
    const challenge::Scope& scope,
    const SessionIntent& intent,
    SessionStore& store,
    Check checkEvidence,
    Consume consume) -> std::expected<EstablishedSession, SessionFailure>
{
    constexpr core::Hash256 zero{core::Hash256::Bytes{}};
    if (intent.id == zero || intent.id == scope.session) {
        return std::unexpected{SessionFailure{SessionError::InvalidSessionId}};
    }
    const auto checked = checkEvidence();
    if (!checked) {
        return std::unexpected{SessionFailure{checked.error()}};
    }
    const auto message = verified.message();
    if (intent.expiresAt <= current.now || intent.expiresAt > message.expiresAt) {
        return std::unexpected{SessionFailure{SessionError::InvalidExpiration}};
    }
    const EstablishedSession record{scope.relyingParty, intent, *checked};
    SessionCommitAdapter adapter{store, record};
    const auto consumed = consume(adapter);
    if (!consumed) {
        return std::unexpected{SessionFailure{consumed.error()}};
    }
    return record;
}

}

auto establishSession(
    const verification::VerifiedMessage& verified,
    const siwe::Policy& current,
    const Observation& observation,
    const base::finality::Heads& heads,
    std::chrono::seconds maximumAge,
    const challenge::Scope& scope,
    const SessionIntent& intent,
    SessionStore& store) -> std::expected<EstablishedSession, SessionFailure>
{
    return establishImpl(
        verified,
        current,
        scope,
        intent,
        store,
        [&] {
            return check(verified, current, observation, heads, maximumAge);
        },
        [&](challenge::Store& adapter) {
            return challenge::consume(verified, current, scope, adapter);
        });
}

auto establishSessionExtended(
    const verification::VerifiedMessage& verified,
    const siwe::ExtendedPolicy& current,
    const Observation& observation,
    const base::finality::Heads& heads,
    std::chrono::seconds maximumAge,
    const challenge::Scope& scope,
    const SessionIntent& intent,
    SessionStore& store) -> std::expected<EstablishedSession, SessionFailure>
{
    return establishImpl(
        verified,
        current.identity,
        scope,
        intent,
        store,
        [&] {
            return checkExtended(verified, current, observation, heads, maximumAge);
        },
        [&](challenge::Store& adapter) {
            return challenge::consumeExtended(verified, current, scope, adapter);
        });
}

namespace {

bool validLookup(const SessionLookup& lookup) noexcept
{
    constexpr core::Hash256 zero{core::Hash256::Bytes{}};
    return lookup.relyingParty != zero && lookup.id != zero &&
           lookup.account != core::Address{core::Address::Bytes{}} &&
           (lookup.chainId == *core::UInt256::fromQuantity("0x2105") ||
            lookup.chainId == *core::UInt256::fromQuantity("0x14a34"));
}

bool validFinality(base::finality::Status status) noexcept
{
    using base::finality::Status;
    return status == Status::Unsafe || status == Status::Safe || status == Status::Finalized;
}

}

auto inspectSession(const SessionLookup& lookup, SessionLifecycleStore& store)
    -> std::expected<SessionState, SessionLifecycleError>
{
    using enum SessionLifecycleError;
    if (!validLookup(lookup)) {
        return std::unexpected{InvalidIdentity};
    }
    const auto state = store.read(lookup);
    if (!state) {
        return std::unexpected{
            state.error() == SessionReadError::InvalidRecord ? InvalidRecord : Unavailable};
    }
    if (!*state) {
        return std::unexpected{MissingOrMismatch};
    }
    const auto& snapshot = **state;
    const auto& record = snapshot.record;
    const auto& account = record.account;
    if (record.relyingParty != lookup.relyingParty || record.intent.id != lookup.id ||
        account.account != lookup.account || account.block.chainId != lookup.chainId) {
        return std::unexpected{MissingOrMismatch};
    }
    constexpr core::Hash256 zero{core::Hash256::Bytes{}};
    if (account.block.hash == zero || !validFinality(account.finality) ||
        account.blockTime > account.checkedAt || account.checkedAt >= record.intent.expiresAt ||
        account.checkedAt > lookup.checkedAt || snapshot.observedAt < lookup.checkedAt ||
        (snapshot.revokedAt &&
         (*snapshot.revokedAt < account.checkedAt || *snapshot.revokedAt > snapshot.observedAt))) {
        return std::unexpected{InvalidRecord};
    }
    if (snapshot.revokedAt) {
        return std::unexpected{Revoked};
    }
    if (snapshot.observedAt >= record.intent.expiresAt) {
        return std::unexpected{Expired};
    }
    return snapshot;
}

auto revokeSession(const SessionLookup& lookup, SessionLifecycleStore& store)
    -> std::expected<void, SessionLifecycleError>
{
    using enum SessionLifecycleError;
    if (!validLookup(lookup)) {
        return std::unexpected{InvalidIdentity};
    }
    switch (store.compareAndRevoke(lookup)) {
    case RevocationOutcome::Revoked:
        return {};
    case RevocationOutcome::AlreadyRevoked:
        return std::unexpected{AlreadyRevoked};
    case RevocationOutcome::MissingOrMismatch:
        return std::unexpected{MissingOrMismatch};
    case RevocationOutcome::Unavailable:
        return std::unexpected{Unavailable};
    case RevocationOutcome::Indeterminate:
        return std::unexpected{Indeterminate};
    }
    return std::unexpected{Indeterminate};
}

}
