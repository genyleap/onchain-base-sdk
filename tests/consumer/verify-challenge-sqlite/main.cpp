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
#include <utility>
#include <variant>

import onchain.core;
import onchain.crypto;
import onchain.identity.siwe;
import onchain.identity.siwe.challenge;
import onchain.identity.siwe.account;
import onchain.base.finality;
import onchain.identity.verify;

namespace {

namespace core = onchain::core;

namespace crypto = onchain::crypto;

namespace siwe = onchain::identity::siwe;

namespace challenge = siwe::challenge;

namespace verify = onchain::identity::verify;

namespace account = siwe::account;

namespace finality = onchain::base::finality;

namespace time = std::chrono;

#include "../../support/siwe_fixture.hpp"
#include "../../support/siwe_challenge_fixture.hpp"
#include "../../support/siwe_challenge_sqlite_store.hpp"

constexpr std::string_view resources{"\nResources:\n- urn:verify:provider:x"
                                     "\n- urn:verify:provider:x:verified:eq:true"
                                     "\n- urn:verify:provider:x:followers:gte:100"
                                     "\n- urn:verify:action:fixture_action"};

constexpr std::array traits{
    verify::Trait{"verified", verify::Operation::Equal, "true"},
    verify::Trait{"followers", verify::Operation::GreaterEqual, "100"}};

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
    const verify::RequestPolicy current{policy(), verify::Provider::X, "fixture_action", traits};
    const auto message = std::string{fixture} + std::string{resources};
    const auto verified =
        verify::VerifiedRequest::verify(message, current, *signature, keccak, recovery);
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
    const auto exitFailure = [](const verify::ConsumptionFailure& failure) {
        const auto* error = std::get_if<challenge::Error>(&failure);
        if (!error) {
            return 93;
        }
        switch (*error) {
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
    };
    if (!checked) {
        const auto result = verify::PreparedRequest::prepare(*verified, current, scope, store);
        return result ? (result->body().empty() ? 97 : 0) : exitFailure(result.error());
    }
    const finality::Heads heads{
        {current.identity.chainId, 42, hash(1)},
        {current.identity.chainId, 40, hash(2)},
        {current.identity.chainId, 38, hash(3)}};
    account::Observation observation{
        current.identity.account, heads.unsafe, current.identity.now - time::seconds{10}, "0x"};
    if (mode == "nonempty-code") {
        observation.code = "0x01";
    } else if (mode == "stale-account") {
        observation.blockTime -= time::seconds{1};
    } else if (mode == "wrong-head") {
        observation.block = heads.safe;
    }
    const auto prepared = verify::prepareCheckedRequest(
        *verified, current, observation, heads, time::seconds{10}, scope, store);
    if (prepared) {
        return !prepared->request.body().empty() &&
                       prepared->account.account == current.identity.account &&
                       prepared->account.block == heads.unsafe &&
                       prepared->account.blockTime == observation.blockTime &&
                       prepared->account.checkedAt == current.identity.now &&
                       prepared->account.finality == finality::Status::Unsafe
                   ? 0
                   : 98;
    }
    if (const auto* failure = std::get_if<verify::ConsumptionFailure>(&prepared.error())) {
        return exitFailure(*failure);
    }
    const auto& failure = std::get<account::Failure>(prepared.error());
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
