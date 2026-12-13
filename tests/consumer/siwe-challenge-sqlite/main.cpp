#include <sqlite3.h>

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <expected>
#include <memory>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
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

#include "../../support/siwe_fixture.hpp"
#include "../../support/siwe_challenge_fixture.hpp"

#include "../../support/siwe_challenge_sqlite_store.hpp"

int challengeExit(const std::expected<void, challenge::Failure>& result)
{
    if (result) {
        return 0;
    }
    if (!std::holds_alternative<challenge::Error>(result.error())) {
        return 93;
    }
    switch (std::get<challenge::Error>(result.error())) {
    case challenge::Error::AlreadyConsumed:
        return 10;
    case challenge::Error::MissingOrMismatch:
        return 11;
    case challenge::Error::Expired:
        return 12;
    case challenge::Error::Unavailable:
        return 13;
    case challenge::Error::Indeterminate:
        return 14;
    case challenge::Error::InvalidScope:
        return 94;
    }
    return 95;
}

int run(const char* path, std::string_view mode)
{
    const bool checked = mode.starts_with("checked-");
    if (checked) {
        mode.remove_prefix(std::string_view{"checked-"}.size());
    }
    if (mode == "race" && std::getchar() != 'g') {
        return 90;
    }
    const auto signature =
        crypto::Signature::fromCompact(fixtureBytes<64>(fixtureCompact), fixtureParity);
    if (!signature) {
        return 91;
    }
    const Keccak keccak{};
    const Recovery recovery{};
    const auto current = policy();
    const auto verified =
        verification::VerifiedMessage::verify(fixture, current, *signature, keccak, recovery);
    if (!verified) {
        return 92;
    }
    auto scope = expectedScope;
    if (mode == "wrong-session") {
        scope.session = hash(3);
    } else if (mode == "wrong-party") {
        scope.relyingParty = hash(3);
    }
    Store store{path, mode};
    if (!checked) {
        return challengeExit(challenge::consume(*verified, current, scope, store));
    }
    const finality::Heads heads{
        {current.chainId, 42, hash(1)},
        {current.chainId, 40, hash(2)},
        {current.chainId, 38, hash(3)}};
    account::Observation observation{
        current.account, heads.unsafe, current.now - time::seconds{10}, "0x"};
    if (mode == "nonempty-code") {
        observation.code = "0x01";
    } else if (mode == "stale-account") {
        observation.blockTime -= time::seconds{1};
    } else if (mode == "wrong-head") {
        observation.block = heads.safe;
    }
    const auto result = account::checkAndConsume(
        *verified, current, observation, heads, time::seconds{10}, scope, store);
    if (result) {
        return result->account == current.account && result->block == heads.unsafe &&
                       result->blockTime == observation.blockTime &&
                       result->checkedAt == current.now &&
                       result->finality == finality::Status::Unsafe
                   ? 0
                   : 98;
    }
    if (const auto* failure = std::get_if<challenge::Failure>(&result.error())) {
        return challengeExit(std::unexpected{*failure});
    }
    const auto& failure = std::get<account::Failure>(result.error());
    const auto* error = std::get_if<account::Error>(&failure);
    return error && ((mode == "nonempty-code" && *error == account::Error::NonemptyOrInvalidCode) ||
                     (mode == "stale-account" && *error == account::Error::StaleObservation) ||
                     (mode == "wrong-head" && *error == account::Error::NotCurrentHead))
               ? 15
               : 97;
}

}

int main(int argc, char** argv)
{
    return argc == 3 ? run(argv[1], argv[2]) : 96;
}
