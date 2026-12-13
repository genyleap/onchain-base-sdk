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

namespace {

namespace core = onchain::core;

namespace crypto = onchain::crypto;

namespace siwe = onchain::identity::siwe;

namespace verification = siwe::verification;

namespace challenge = siwe::challenge;

namespace time = std::chrono;

#include "../../support/siwe_fixture.hpp"
#include "../../support/siwe_challenge_fixture.hpp"

#include "../../support/siwe_challenge_sqlite_store.hpp"

int run(const char* path, std::string_view mode)
{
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
    const auto result = challenge::consume(*verified, current, scope, store);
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

}

int main(int argc, char** argv)
{
    return argc == 3 ? run(argv[1], argv[2]) : 96;
}
