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
    if (observation.account != validated->account) {
        return std::unexpected{Failure{Error::AccountMismatch}};
    }
    if (observation.block.chainId != validated->chainId) {
        return std::unexpected{Failure{Error::ChainMismatch}};
    }
    const auto status = base::finality::classify(heads, observation.block);
    if (!status) {
        return std::unexpected{Failure{status.error()}};
    }
    if (observation.block != heads.unsafe) {
        return std::unexpected{Failure{Error::NotCurrentHead}};
    }
    if (observation.blockTime < validated->issuedAt || observation.blockTime > current.now) {
        return std::unexpected{Failure{Error::InvalidBlockTime}};
    }
    if (current.now - observation.blockTime > maximumAge) {
        return std::unexpected{Failure{Error::StaleObservation}};
    }
    if (!observation.code) {
        return std::unexpected{Failure{Error::MissingCode}};
    }
    if (*observation.code != "0x") {
        return std::unexpected{Failure{Error::NonemptyOrInvalidCode}};
    }
    return Result{
        observation.account, observation.block, observation.blockTime, current.now, *status};
}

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

}
