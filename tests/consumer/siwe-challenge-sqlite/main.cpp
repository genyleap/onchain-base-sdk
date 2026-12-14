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

/** @brief Disposable fixture storing both effects in the same SQLite transaction. */
class Sessions final : public account::SessionStore {
public:
    Sessions(const char* path, std::string_view mode) : m_path{path}, m_mode{mode}
    {
    }

    auto compareAndEstablish(const account::SessionCommitRequest& request) noexcept
        -> challenge::Outcome override
    {
        return consumeTransaction(
            m_path, m_mode, request.challengeRequest, [&](sqlite3* db, time::sys_seconds now) {
                const auto& challenge = request.challengeRequest;
                const auto& record = request.record;
                if (record.relyingParty != challenge.scope.relyingParty ||
                    record.account.account != challenge.account ||
                    record.account.block.chainId != challenge.chainId ||
                    record.account.checkedAt != challenge.checkedAt ||
                    record.intent.id == hash(0) || record.intent.id == challenge.scope.session ||
                    record.intent.expiresAt > challenge.expiresAt ||
                    record.account.finality != finality::Status::Unsafe) {
                    return Outcome::MissingOrMismatch;
                }
                if (now >= record.intent.expiresAt) {
                    return Outcome::Expired;
                }
                const auto statement = prepare(db, R"(
                    INSERT INTO established_session(
                        relying_party,id,challenge_session,nonce,account,chain_id,
                        block_number,block_hash,block_time,checked_at,expires_at,finality)
                    VALUES(?1,?2,?3,?4,?5,?6,?7,?8,?9,?10,?11,?12)
                    ON CONFLICT(relying_party,id) DO NOTHING
                )");
                bind(statement.get(), 1, record.relyingParty.toHex());
                bind(statement.get(), 2, record.intent.id.toHex());
                bind(statement.get(), 3, challenge.scope.session.toHex());
                bind(statement.get(), 4, challenge.nonce);
                bind(statement.get(), 5, record.account.account.toHex());
                bind(statement.get(), 6, record.account.block.chainId.toDecimal());
                bind(statement.get(), 7, std::to_string(record.account.block.number));
                bind(statement.get(), 8, record.account.block.hash.toHex());
                bind(statement.get(), 9, record.account.blockTime);
                bind(statement.get(), 10, record.account.checkedAt);
                bind(statement.get(), 11, record.intent.expiresAt);
                bind(statement.get(), 12, "unsafe");
                require(sqlite3_step(statement.get()) == SQLITE_DONE);
                const auto count = sqlite3_changes(db);
                require(count == 0 || count == 1);
                return count == 1 ? Outcome::Consumed : Outcome::MissingOrMismatch;
            });
    }

private:
    const char* m_path;
    std::string_view m_mode;
};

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
    const bool session = mode.starts_with("session-");
    const bool checked = session || mode.starts_with("checked-");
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
    if (session) {
        account::SessionIntent intent{hash(4), current.now + time::minutes{3}};
        if (mode == "invalid-id") {
            intent.id = scope.session;
        } else if (mode == "invalid-expiration") {
            intent.expiresAt = current.now;
        }
        Sessions sessions{path, mode};
        const auto committed = account::establishSession(
            *verified, current, observation, heads, time::seconds{10}, scope, intent, sessions);
        if (committed) {
            return committed->relyingParty == scope.relyingParty &&
                           committed->intent.id == intent.id &&
                           committed->intent.expiresAt == intent.expiresAt &&
                           committed->account.account == current.account &&
                           committed->account.block == heads.unsafe &&
                           committed->account.blockTime == observation.blockTime &&
                           committed->account.checkedAt == current.now &&
                           committed->account.finality == finality::Status::Unsafe
                       ? 0
                       : 98;
        }
        if (const auto* failure = std::get_if<challenge::Failure>(&committed.error())) {
            return challengeExit(std::unexpected{*failure});
        }
        if (const auto* error = std::get_if<account::SessionError>(&committed.error())) {
            return ((mode == "invalid-id" && *error == account::SessionError::InvalidSessionId) ||
                    (mode == "invalid-expiration" &&
                     *error == account::SessionError::InvalidExpiration))
                       ? 16
                       : 97;
        }
        const auto* failure = std::get_if<account::Failure>(&committed.error());
        const auto* error = failure ? std::get_if<account::Error>(failure) : nullptr;
        return error && ((mode == "nonempty-code" &&
                          *error == account::Error::NonemptyOrInvalidCode) ||
                         (mode == "stale-account" && *error == account::Error::StaleObservation) ||
                         (mode == "wrong-head" && *error == account::Error::NotCurrentHead))
                   ? 15
                   : 97;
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
