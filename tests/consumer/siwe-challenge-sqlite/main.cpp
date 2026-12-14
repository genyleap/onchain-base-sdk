#include <sqlite3.h>

#include <array>
#include <charconv>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <expected>
#include <memory>
#include <optional>
#include <system_error>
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

/** @brief Read typed fields from the disposable fixture without retaining SQLite views. */
auto columnText(sqlite3_stmt* statement, int column) -> std::string_view
{
    require(sqlite3_column_type(statement, column) == SQLITE_TEXT);
    const auto* value = sqlite3_column_text(statement, column);
    const auto count = sqlite3_column_bytes(statement, column);
    require(value != nullptr && count >= 0 && count <= 256);
    return {reinterpret_cast<const char*>(value), static_cast<std::size_t>(count)};
}

auto columnTime(sqlite3_stmt* statement, int column) -> time::sys_seconds
{
    require(sqlite3_column_type(statement, column) == SQLITE_INTEGER);
    return time::sys_seconds{time::seconds{sqlite3_column_int64(statement, column)}};
}

auto loadSession(sqlite3* db, const account::SessionLookup& lookup, time::sys_seconds now)
    -> std::optional<account::SessionState>
{
    const auto query = prepare(db, R"(
        SELECT s.block_number,s.block_hash,s.block_time,s.checked_at,s.expires_at,
               s.finality,r.revoked_at
        FROM established_session s
        LEFT JOIN revoked_session r ON r.relying_party=s.relying_party AND r.id=s.id
        WHERE s.relying_party=?1 AND s.id=?2 AND s.account=?3 AND s.chain_id=?4
    )");
    bind(query.get(), 1, lookup.relyingParty.toHex());
    bind(query.get(), 2, lookup.id.toHex());
    bind(query.get(), 3, lookup.account.toHex());
    bind(query.get(), 4, lookup.chainId.toDecimal());
    const auto step = sqlite3_step(query.get());
    if (step == SQLITE_DONE) {
        return std::nullopt;
    }
    require(step == SQLITE_ROW);
    const auto numberText = columnText(query.get(), 0);
    std::uint64_t number{};
    const auto [end, error] =
        std::from_chars(numberText.data(), numberText.data() + numberText.size(), number);
    require(error == std::errc{} && end == numberText.data() + numberText.size());
    const auto blockHash = core::Hash256::fromHex(columnText(query.get(), 1));
    require(blockHash.has_value());
    const auto blockTime = columnTime(query.get(), 2);
    const auto checkedAt = columnTime(query.get(), 3);
    const auto expiresAt = columnTime(query.get(), 4);
    const auto statusText = columnText(query.get(), 5);
    require(statusText == "unsafe");
    const auto revokedAt = sqlite3_column_type(query.get(), 6) == SQLITE_NULL
                               ? std::optional<time::sys_seconds>{}
                               : std::optional{columnTime(query.get(), 6)};
    require(sqlite3_step(query.get()) == SQLITE_DONE);
    return account::SessionState{
        {lookup.relyingParty,
         {lookup.id, expiresAt},
         {lookup.account,
          {lookup.chainId, number, *blockHash},
          blockTime,
          checkedAt,
          finality::Status::Unsafe}},
        now,
        revokedAt};
}

class Lifecycle final : public account::SessionLifecycleStore {
public:
    Lifecycle(const char* path, std::string_view mode) : m_path{path}, m_mode{mode}
    {
    }

    auto read(const account::SessionLookup& lookup) noexcept
        -> std::expected<std::optional<account::SessionState>, account::SessionReadError> override
    {
        try {
            const auto db = open(m_path);
            const auto now = clock();
            return loadSession(db.get(), lookup, now);
        } catch (...) {
            return std::unexpected{account::SessionReadError::Unavailable};
        }
    }

    auto compareAndRevoke(const account::SessionLookup& lookup) noexcept
        -> account::RevocationOutcome override
    {
        using enum account::RevocationOutcome;
        bool commitAttempted{};
        try {
            const auto db = open(m_path);
            execute(db.get(), "BEGIN IMMEDIATE");
            const auto now = clock();
            if (now < lookup.checkedAt) {
                return Unavailable;
            }
            const auto state = loadSession(db.get(), lookup, now);
            if (!state) {
                return MissingOrMismatch;
            }
            if (now < state->record.account.checkedAt) {
                return Unavailable;
            }
            if (state->revokedAt) {
                return AlreadyRevoked;
            }
            const auto insert = prepare(
                db.get(),
                "INSERT INTO revoked_session(relying_party,id,revoked_at) VALUES(?1,?2,?3)");
            bind(insert.get(), 1, lookup.relyingParty.toHex());
            bind(insert.get(), 2, lookup.id.toHex());
            bind(insert.get(), 3, now);
            require(sqlite3_step(insert.get()) == SQLITE_DONE && sqlite3_changes(db.get()) == 1);
            if (m_mode == "revoke-before-commit") {
                std::_Exit(71);
            }
            commitAttempted = true;
            execute(db.get(), "COMMIT");
            if (m_mode == "revoke-after-commit") {
                std::_Exit(72);
            }
            return m_mode == "revoke-lost-ack" ? Indeterminate : Revoked;
        } catch (...) {
            return commitAttempted ? Indeterminate : Unavailable;
        }
    }

private:
    auto clock() const -> time::sys_seconds
    {
        return policy().now +
               (m_mode == "inspect-expired" || m_mode == "revoke-expired"     ? time::seconds{180}
                : m_mode == "inspect-rollback" || m_mode == "revoke-rollback" ? time::seconds{-1}
                                                                              : time::seconds{1});
    }

    const char* m_path;
    std::string_view m_mode;
};

int lifecycle(const char* path, std::string_view mode)
{
    if (mode == "revoke-race" && std::getchar() != 'g') {
        return 90;
    }
    const auto current = policy();
    account::SessionLookup lookup{
        expectedScope.relyingParty, hash(4), current.account, current.chainId, current.now};
    if (mode.ends_with("-wrong-party")) {
        lookup.relyingParty = hash(9);
    } else if (mode.ends_with("-wrong-id")) {
        lookup.id = hash(9);
    } else if (mode.ends_with("-wrong-wallet")) {
        lookup.account =
            core::Address::fromHex("0x0000000000000000000000000000000000000033").value();
    } else if (mode.ends_with("-wrong-chain")) {
        lookup.chainId = core::UInt256::fromDecimal("8453").value();
    }
    const auto exit = [](account::SessionLifecycleError error) {
        using enum account::SessionLifecycleError;
        switch (error) {
        case MissingOrMismatch:
            return 11;
        case Expired:
            return 12;
        case Unavailable:
            return 13;
        case Indeterminate:
            return 14;
        case Revoked:
            return 17;
        case AlreadyRevoked:
            return 18;
        case InvalidRecord:
            return 19;
        case InvalidIdentity:
            return 20;
        }
        return 99;
    };
    Lifecycle store{path, mode};
    if (mode.starts_with("revoke-")) {
        const auto result = account::revokeSession(lookup, store);
        return result ? 0 : exit(result.error());
    }
    const auto result = account::inspectSession(lookup, store);
    if (!result) {
        return exit(result.error());
    }
    const auto& record = result->record;
    return record.relyingParty == lookup.relyingParty && record.intent.id == lookup.id &&
                   record.intent.expiresAt == current.now + time::minutes{3} &&
                   record.account.account == lookup.account &&
                   record.account.block == finality::BlockPosition{lookup.chainId, 42, hash(1)} &&
                   record.account.blockTime == current.now - time::seconds{10} &&
                   record.account.checkedAt == current.now &&
                   record.account.finality == finality::Status::Unsafe &&
                   result->observedAt == current.now + time::seconds{1} && !result->revokedAt
               ? 0
               : 98;
}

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
    if (mode.starts_with("inspect-") || mode.starts_with("revoke-")) {
        return lifecycle(path, mode);
    }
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
