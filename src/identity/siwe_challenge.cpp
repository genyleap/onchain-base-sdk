module;

#include <expected>
#include <string_view>
#include <variant>

module onchain.identity.siwe.challenge;

import onchain.core;
import onchain.identity.siwe;
import onchain.identity.siwe.verification;

namespace onchain::identity::siwe::challenge {

namespace {

template <typename Validate>
auto consumeImpl(
    const verification::VerifiedMessage& verified,
    const siwe::Policy& current,
    const Scope& scope,
    Store& store,
    Validate validate) -> std::expected<void, Failure>
{
    constexpr core::Hash256 zero{core::Hash256::Bytes{}};
    if (scope.relyingParty == zero || scope.session == zero) {
        return std::unexpected{Failure{Error::InvalidScope}};
    }
    const auto message = verified.message();
    const auto checked = validate(message.text);
    if (!checked) {
        return std::unexpected{Failure{checked.error()}};
    }
    const Request request{
        scope,
        checked->account,
        checked->chainId,
        current.domain,
        current.uri,
        current.nonce,
        checked->text,
        verified.digest(),
        checked->issuedAt,
        checked->expiresAt,
        current.now};
    switch (store.compareAndConsume(request)) {
    case Outcome::Consumed:
        return {};
    case Outcome::AlreadyConsumed:
        return std::unexpected{Failure{Error::AlreadyConsumed}};
    case Outcome::MissingOrMismatch:
        return std::unexpected{Failure{Error::MissingOrMismatch}};
    case Outcome::Expired:
        return std::unexpected{Failure{Error::Expired}};
    case Outcome::Unavailable:
        return std::unexpected{Failure{Error::Unavailable}};
    case Outcome::Indeterminate:
        return std::unexpected{Failure{Error::Indeterminate}};
    }
    return std::unexpected{Failure{Error::Indeterminate}};
}

}

auto consume(
    const verification::VerifiedMessage& verified,
    const siwe::Policy& current,
    const Scope& scope,
    Store& store) -> std::expected<void, Failure>
{
    return consumeImpl(verified, current, scope, store, [&current](std::string_view text) {
        return siwe::validate(text, current);
    });
}

auto consumeExtended(
    const verification::VerifiedMessage& verified,
    const siwe::ExtendedPolicy& current,
    const Scope& scope,
    Store& store) -> std::expected<void, Failure>
{
    return consumeImpl(verified, current.identity, scope, store, [&current](std::string_view text) {
        return siwe::validateExtended(text, current);
    });
}

}
