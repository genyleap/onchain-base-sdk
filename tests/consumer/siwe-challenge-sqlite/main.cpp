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

using Database = std::unique_ptr<sqlite3, decltype(&sqlite3_close_v2)>;
using Statement = std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)>;
using challenge::Outcome;

void require(bool condition)
{
    if (!condition) {
        throw std::runtime_error{"SQLite fixture operation failed"};
    }
}

void execute(sqlite3* db, const char* sql)
{
    require(sqlite3_exec(db, sql, nullptr, nullptr, nullptr) == SQLITE_OK);
}

auto prepare(sqlite3* db, const char* sql) -> Statement
{
    sqlite3_stmt* raw{};
    const auto code = sqlite3_prepare_v2(db, sql, -1, &raw, nullptr);
    Statement result{raw, sqlite3_finalize};
    require(code == SQLITE_OK && result != nullptr);
    return result;
}

auto integer(sqlite3* db, const char* sql) -> sqlite3_int64
{
    const auto statement = prepare(db, sql);
    require(sqlite3_step(statement.get()) == SQLITE_ROW &&
            sqlite3_column_type(statement.get(), 0) == SQLITE_INTEGER);
    const auto value = sqlite3_column_int64(statement.get(), 0);
    require(sqlite3_step(statement.get()) == SQLITE_DONE);
    return value;
}

void bind(sqlite3_stmt* statement, int index, std::string_view value)
{
    require(sqlite3_bind_text64(statement, index, value.data(), value.size(),
                                SQLITE_TRANSIENT, SQLITE_UTF8) == SQLITE_OK);
}

void bind(sqlite3_stmt* statement, int index, time::sys_seconds value)
{
    require(sqlite3_bind_int64(statement, index, value.time_since_epoch().count()) == SQLITE_OK);
}

auto open(const char* path) -> Database
{
    sqlite3* raw{};
    const auto code = sqlite3_open_v2(path, &raw,
        SQLITE_OPEN_READWRITE | SQLITE_OPEN_NOFOLLOW, nullptr);
    Database db{raw, sqlite3_close_v2};
    require(code == SQLITE_OK && db != nullptr);
    require(sqlite3_busy_timeout(db.get(), 1500) == SQLITE_OK);
    require(integer(db.get(), "PRAGMA application_id") == 1329743187 &&
            integer(db.get(), "PRAGMA user_version") == 1);
    execute(db.get(), "PRAGMA synchronous=FULL");
    require(integer(db.get(), "PRAGMA synchronous") == 2);
    const auto mode = prepare(db.get(), "PRAGMA journal_mode");
    require(sqlite3_step(mode.get()) == SQLITE_ROW &&
            sqlite3_column_type(mode.get(), 0) == SQLITE_TEXT);
    const auto* name = sqlite3_column_text(mode.get(), 0);
    require(name != nullptr && std::string_view{reinterpret_cast<const char*>(name)} == "delete");
    require(sqlite3_step(mode.get()) == SQLITE_DONE);
    return db;
}

// This adapter exists only in a disposable process fixture. Closing the
// connection rolls back an unfinished transaction; each call owns its handle.
class Store final : public challenge::Store {
public:
    Store(const char* path, std::string_view mode) : m_path{path}, m_mode{mode} {}

    auto compareAndConsume(const challenge::Request& request) noexcept -> Outcome override
    {
        bool commitAttempted{};
        try {
            const auto db = open(m_path);
            execute(db.get(), "BEGIN IMMEDIATE");
            const auto selected = prepare(db.get(), R"(
                SELECT consumed FROM challenge
                WHERE relying_party=?1 AND nonce=?2 AND session=?3
                  AND account=?4 AND chain_id=?5 AND domain=?6 AND uri=?7
                  AND message=?8 AND digest=?9 AND issued_at=?10 AND expires_at=?11
            )");
            bind(selected.get(), 1, request.scope.relyingParty.toHex());
            bind(selected.get(), 2, request.nonce);
            bind(selected.get(), 3, request.scope.session.toHex());
            bind(selected.get(), 4, request.account.toHex());
            bind(selected.get(), 5, request.chainId.toDecimal());
            bind(selected.get(), 6, request.domain);
            bind(selected.get(), 7, request.uri);
            bind(selected.get(), 8, request.message);
            bind(selected.get(), 9, request.digest.toHex());
            bind(selected.get(), 10, request.issuedAt);
            bind(selected.get(), 11, request.expiresAt);
            const auto step = sqlite3_step(selected.get());
            if (step == SQLITE_DONE) {
                return Outcome::MissingOrMismatch;
            }
            require(step == SQLITE_ROW && sqlite3_column_type(selected.get(), 0) == SQLITE_INTEGER);
            const auto consumed = sqlite3_column_int(selected.get(), 0);
            require((consumed == 0 || consumed == 1) && sqlite3_step(selected.get()) == SQLITE_DONE);
            // Independently controlled historical fixture clock, read in the
            // transaction. No system or production clock is modified.
            const auto now = policy().now +
                (m_mode == "expired" ? time::seconds{240} :
                 m_mode == "clock-rollback" ? time::seconds{-1} : time::seconds{0});
            if (now < request.checkedAt || now < request.issuedAt || now >= request.expiresAt) {
                return Outcome::Expired;
            }
            if (consumed == 1) {
                return Outcome::AlreadyConsumed;
            }
            const auto update = prepare(db.get(),
                "UPDATE challenge SET consumed=1 WHERE relying_party=?1 AND nonce=?2 AND consumed=0");
            bind(update.get(), 1, request.scope.relyingParty.toHex());
            bind(update.get(), 2, request.nonce);
            require(sqlite3_step(update.get()) == SQLITE_DONE && sqlite3_changes(db.get()) == 1);
            if (m_mode == "before-commit") {
                std::_Exit(71);
            }
            commitAttempted = true;
            execute(db.get(), "COMMIT");
            if (m_mode == "after-commit") {
                std::_Exit(72);
            }
            return m_mode == "lost-ack" ? Outcome::Indeterminate : Outcome::Consumed;
        } catch (...) {
            return commitAttempted ? Outcome::Indeterminate : Outcome::Unavailable;
        }
    }

private:
    const char* m_path;
    std::string_view m_mode;
};

int run(const char* path, std::string_view mode)
{
    if (mode == "race" && std::getchar() != 'g') {
        return 90;
    }
    const auto signature = crypto::Signature::fromCompact(
        fixtureBytes<64>(fixtureCompact), fixtureParity);
    if (!signature) {
        return 91;
    }
    const Keccak keccak{};
    const Recovery recovery{};
    const auto current = policy();
    const auto verified = verification::VerifiedMessage::verify(
        fixture, current, *signature, keccak, recovery);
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
        case challenge::Error::AlreadyConsumed: return 10;
        case challenge::Error::MissingOrMismatch: return 11;
        case challenge::Error::Expired: return 12;
        case challenge::Error::Unavailable: return 13;
        case challenge::Error::Indeterminate: return 14;
        case challenge::Error::InvalidScope: return 94;
    }
    return 95;
}

}

int main(int argc, char** argv)
{
    return argc == 3 ? run(argv[1], argv[2]) : 96;
}
