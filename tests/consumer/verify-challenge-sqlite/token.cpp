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
import onchain.identity.siwe.challenge;
import onchain.identity.verify;

namespace {

namespace core = onchain::core;

namespace crypto = onchain::crypto;

namespace siwe = onchain::identity::siwe;

namespace challenge = siwe::challenge;

namespace verify = onchain::identity::verify;

namespace time = std::chrono;

#include "../../support/siwe_fixture.hpp"
#include "../../support/siwe_challenge_fixture.hpp"
#include "../../support/siwe_challenge_sqlite_store.hpp"

constexpr std::string_view walletA{"0x0000000000000000000000000000000000000033"};

constexpr std::string_view walletB{"0x0000000000000000000000000000000000000044"};

/** @brief Synthetic-only provider; no cryptographic qualification is claimed. */
class FixtureHash final : public crypto::KeccakProvider {
public:
    explicit FixtureHash(core::Address wallet) : m_wallet(wallet)
    {
    }

    auto digest(std::span<const std::byte>) const
        -> std::expected<core::Hash256, crypto::Error> override
    {
        switch (m_calls++) {
        case 0:
            return core::Hash256::fromHex(fixtureChecksum).value();
        case 1:
            return core::Hash256::fromHex(fixtureDigest).value();
        case 2: {
            core::Hash256::Bytes bytes{};
            const auto address = m_wallet.bytes();
            for (std::size_t i{}; i < address.size(); ++i) {
                bytes[i + 12] = address[i];
            }
            return core::Hash256{bytes};
        }
        default:
            return std::unexpected{crypto::Error::ProviderFailure};
        }
    }

private:
    core::Address m_wallet;
    mutable std::size_t m_calls{};
};

/** @brief Local one-shot stub to isolate durable token behavior from challenge persistence. */
class Challenge final : public challenge::Store {
public:
    auto compareAndConsume(const challenge::Request&) noexcept -> challenge::Outcome override
    {
        if (m_consumed) {
            return challenge::Outcome::AlreadyConsumed;
        }
        m_consumed = true;
        return challenge::Outcome::Consumed;
    }

private:
    bool m_consumed{};
};

/** @brief Disposable token store with application-wide exact-token uniqueness. */
class Tokens final : public verify::TokenStore {
public:
    Tokens(const char* path, std::string_view mode) : m_path(path), m_mode(mode)
    {
    }

    auto compareAndConsume(const verify::TokenClaim& claim) noexcept
        -> verify::TokenOutcome override
    {
        using verify::TokenOutcome;
        bool commitAttempted{};
        try {
            const auto db = open(m_path, 1329743188);
            execute(db.get(), "BEGIN IMMEDIATE");
            if ((claim.application != hash(1) && claim.application != hash(2)) ||
                (claim.wallet.toHex() != walletA && claim.wallet.toHex() != walletB) ||
                (claim.action != "fixture_action" && claim.action != "other_action") ||
                m_mode == "rejected") {
                return TokenOutcome::Rejected;
            }
            const auto statement = prepare(db.get(), R"(
                INSERT INTO token_claim(application,token,wallet,action)
                VALUES(?1,?2,?3,?4)
                ON CONFLICT(application,token) DO NOTHING
            )");
            bind(statement.get(), 1, claim.application.toHex());
            bind(statement.get(), 2, claim.token);
            bind(statement.get(), 3, claim.wallet.toHex());
            bind(statement.get(), 4, claim.action);
            require(sqlite3_step(statement.get()) == SQLITE_DONE);
            const auto count = sqlite3_changes(db.get());
            if (count == 0) {
                return TokenOutcome::AlreadyConsumed;
            }
            require(count == 1);
            if (m_mode == "before-commit") {
                std::_Exit(71);
            }
            commitAttempted = true;
            execute(db.get(), "COMMIT");
            if (m_mode == "after-commit") {
                std::_Exit(72);
            }
            return m_mode == "lost-ack" ? TokenOutcome::Indeterminate : TokenOutcome::Consumed;
        } catch (...) {
            return commitAttempted ? TokenOutcome::Indeterminate : TokenOutcome::Unavailable;
        }
    }

private:
    const char* m_path;
    std::string_view m_mode;
};

int run(const char* path, std::string_view mode, std::string_view profile)
{
    if (mode == "race" && std::getchar() != 'g') {
        return 90;
    }
    if (profile != "a" && profile != "b" && profile != "other-action" && profile != "other-app" &&
        profile != "other-token") {
        return 91;
    }
    const auto wallet = profile == "b" ? walletB : walletA;
    const std::string_view action = profile == "other-action" ? "other_action" : "fixture_action";
    const std::string_view token = profile == "other-token" ? "Synthetic-token" : "synthetic-token";
    const auto app = hash(profile == "other-app" ? 2 : 1);
    auto identity = policy();
    identity.account = core::Address::fromHex(wallet).value();
    const verify::RequestPolicy current{identity, verify::Provider::X, action, {}};
    auto message = changed(fixtureAddress, wallet);
    message += "\nResources:\n- urn:verify:provider:x\n- urn:verify:action:";
    message += action;
    const auto signature =
        crypto::Signature::fromCompact(fixtureBytes<64>(fixtureCompact), fixtureParity).value();
    const FixtureHash keccak{identity.account};
    const Recovery recovery{};
    const auto verified =
        verify::VerifiedRequest::verify(message, current, signature, keccak, recovery);
    if (!verified) {
        return 92;
    }
    Challenge challengeStore;
    const auto prepared =
        verify::PreparedRequest::prepare(*verified, current, expectedScope, challengeStore);
    if (!prepared) {
        return 93;
    }
    auto reply = std::string{R"({"token":")"};
    reply += token;
    reply += R"(","action":")";
    reply += action;
    reply += R"(","wallet":")";
    reply += wallet;
    reply += R"("})";
    Tokens store{path, mode};
    const auto result = prepared->consumeToken(200, reply, app, store);
    if (result) {
        return 0;
    }
    const auto* error = std::get_if<verify::TokenError>(&result.error());
    if (!error) {
        return 94;
    }
    switch (*error) {
    case verify::TokenError::AlreadyConsumed:
        return 10;
    case verify::TokenError::Rejected:
        return 11;
    case verify::TokenError::Unavailable:
        return 13;
    case verify::TokenError::Indeterminate:
        return 14;
    case verify::TokenError::InvalidApplication:
        return 95;
    }
    return 96;
}

}

int main(int argc, char** argv)
{
    return argc == 4 ? run(argv[1], argv[2], argv[3]) : 97;
}
