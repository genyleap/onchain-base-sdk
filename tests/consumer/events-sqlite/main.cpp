#include <sqlite3.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <memory>
#include <print>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

import onchain.core;
import onchain.evm.events;

namespace {

namespace events = onchain::evm::events;
using events::BlockHeader;
using events::CheckpointBlock;
using events::CheckpointChange;
using events::CommitOutcome;
using onchain::core::Hash256;
using onchain::core::UInt256;

using Bytes = std::vector<std::uint8_t>;
using Database = std::unique_ptr<sqlite3, decltype(&sqlite3_close_v2)>;
using Statement = std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)>;

constexpr int fixtureApplicationId{1329743171};

auto hash(std::uint8_t value) -> Hash256
{
    Hash256::Bytes bytes{};
    bytes.back() = value;
    return Hash256{bytes};
}

auto chain() -> UInt256
{
    UInt256::Bytes bytes{};
    bytes.back() = 1;
    return UInt256{bytes};
}

auto header(std::uint64_t height, std::uint8_t value, std::uint8_t parent) -> BlockHeader
{
    return {{chain(), height, hash(value)}, hash(parent)};
}

auto anchor() -> CheckpointBlock
{
    return {header(10, 10, 9), {}};
}

auto next() -> CheckpointBlock
{
    const auto block = header(11, 11, 10);
    return {block, {{block.position, hash(31), 2}}};
}

auto replacement() -> CheckpointBlock
{
    const auto block = header(11, 21, 10);
    return {block, {{block.position, hash(41), 4}}};
}

auto encode(std::span<const CheckpointBlock> blocks) -> Bytes
{
    auto encoded = events::encodeCheckpoint(chain(), hash(90), blocks);
    if (!encoded) {
        throw std::runtime_error{"Checkpoint encoding failed"};
    }
    return std::move(*encoded);
}

auto heightKey(std::uint64_t height) noexcept -> std::array<std::uint8_t, 8>
{
    std::array<std::uint8_t, 8> result{};
    for (std::size_t index = result.size(); index != 0;) {
        --index;
        result[index] = static_cast<std::uint8_t>(height & 0xffU);
        height >>= 8U;
    }
    return result;
}

void require(sqlite3* db, bool condition)
{
    if (!condition) {
        throw std::runtime_error{sqlite3_errmsg(db)};
    }
}

void execute(sqlite3* db, const char* sql)
{
    require(db, sqlite3_exec(db, sql, nullptr, nullptr, nullptr) == SQLITE_OK);
}

auto prepare(sqlite3* db, const char* sql) -> Statement
{
    sqlite3_stmt* raw{};
    const auto code = sqlite3_prepare_v2(db, sql, -1, &raw, nullptr);
    Statement statement{raw, sqlite3_finalize};
    require(db, code == SQLITE_OK && statement != nullptr);
    return statement;
}

void bind(sqlite3* db, sqlite3_stmt* statement, int index, std::span<const std::uint8_t> bytes)
{
    require(
        db,
        !bytes.empty() &&
            sqlite3_bind_blob64(statement, index, bytes.data(), bytes.size(), SQLITE_TRANSIENT) ==
                SQLITE_OK);
}

auto integer(sqlite3* db, const char* sql) -> sqlite3_int64
{
    const auto statement = prepare(db, sql);
    require(
        db,
        sqlite3_step(statement.get()) == SQLITE_ROW &&
            sqlite3_column_type(statement.get(), 0) == SQLITE_INTEGER);
    const auto value = sqlite3_column_int64(statement.get(), 0);
    require(db, sqlite3_step(statement.get()) == SQLITE_DONE);
    return value;
}

auto textValue(sqlite3* db, const char* sql) -> std::string
{
    const auto statement = prepare(db, sql);
    require(
        db,
        sqlite3_step(statement.get()) == SQLITE_ROW &&
            sqlite3_column_type(statement.get(), 0) == SQLITE_TEXT);
    const auto* data = sqlite3_column_text(statement.get(), 0);
    require(db, data != nullptr);
    const auto length = sqlite3_column_bytes(statement.get(), 0);
    require(db, length >= 0);
    const std::string result{reinterpret_cast<const char*>(data), static_cast<std::size_t>(length)};
    require(db, sqlite3_step(statement.get()) == SQLITE_DONE);
    return result;
}

auto blob(sqlite3* db, const char* sql, std::span<const std::uint8_t> key = {}) -> Bytes
{
    const auto statement = prepare(db, sql);
    if (!key.empty()) {
        bind(db, statement.get(), 1, key);
    }
    require(
        db,
        sqlite3_step(statement.get()) == SQLITE_ROW &&
            sqlite3_column_type(statement.get(), 0) == SQLITE_BLOB);
    const auto count = sqlite3_column_bytes(statement.get(), 0);
    require(db, count > 0 && static_cast<std::size_t>(count) <= events::maximumCheckpointBytes);
    const auto* data = static_cast<const std::uint8_t*>(sqlite3_column_blob(statement.get(), 0));
    require(db, data != nullptr);
    const std::span bytes{data, static_cast<std::size_t>(count)};
    Bytes result(bytes.begin(), bytes.end());
    require(db, sqlite3_step(statement.get()) == SQLITE_DONE);
    return result;
}

auto open(const char* path, bool initialize) -> Database
{
    if (initialize && std::filesystem::exists(path)) {
        throw std::runtime_error{"Fixture initialization requires a new database"};
    }
    sqlite3* raw{};
    const auto flags = SQLITE_OPEN_READWRITE | (initialize ? SQLITE_OPEN_CREATE : 0);
    const auto code = sqlite3_open_v2(path, &raw, flags, nullptr);
    Database db{raw, sqlite3_close_v2};
    if (code != SQLITE_OK || !db) {
        throw std::runtime_error{"Fixture database open failed"};
    }
    if (!initialize && (integer(db.get(), "PRAGMA application_id") != fixtureApplicationId ||
                        integer(db.get(), "PRAGMA user_version") != 1)) {
        throw std::runtime_error{"Not the disposable event fixture schema"};
    }
    if (initialize) {
        execute(db.get(), "PRAGMA journal_mode=DELETE");
    }
    execute(db.get(), "PRAGMA synchronous=FULL");
    require(
        db.get(),
        textValue(db.get(), "PRAGMA journal_mode") == "delete" &&
            integer(db.get(), "PRAGMA synchronous") == 2);
    return db;
}

class Transaction final {
public:
    explicit Transaction(sqlite3* db) : m_db{db}
    {
        execute(m_db, "BEGIN IMMEDIATE");
    }

    ~Transaction()
    {
        if (m_active) {
            // Best-effort cleanup only. The caller never reports success after failure.
            const auto ignored = sqlite3_exec(m_db, "ROLLBACK", nullptr, nullptr, nullptr);
            (void)ignored;
        }
    }

    Transaction(const Transaction&) = delete;
    auto operator=(const Transaction&) -> Transaction& = delete;

    void finish(const char* sql)
    {
        execute(m_db, sql);
        m_active = false;
    }

private:
    sqlite3* m_db;
    bool m_active{true};
};

auto storedCheckpoint(sqlite3* db) -> Bytes
{
    return blob(db, "SELECT data FROM checkpoint WHERE id=1");
}

auto load(sqlite3* db) -> std::vector<CheckpointBlock>
{
    const auto bytes = storedCheckpoint(db);
    auto decoded = events::decodeCheckpoint(chain(), hash(90), bytes);
    if (!decoded) {
        throw std::runtime_error{"Stored checkpoint failed validation"};
    }
    return std::move(*decoded);
}

bool verifyEffect(sqlite3* db, const CheckpointBlock& block)
{
    return blob(
               db,
               "SELECT data FROM effects WHERE height=?1",
               heightKey(block.header.position.number)) == encode({&block, 1});
}

void insertEffect(sqlite3* db, const CheckpointBlock& block)
{
    const auto statement = prepare(db, "INSERT INTO effects(height,data) VALUES(?1,?2)");
    const auto key = heightKey(block.header.position.number);
    const auto data = encode({&block, 1});
    bind(db, statement.get(), 1, key);
    bind(db, statement.get(), 2, data);
    require(db, sqlite3_step(statement.get()) == SQLITE_DONE && sqlite3_changes(db) == 1);
}

void initialize(sqlite3* db)
{
    Transaction transaction{db};
    execute(db, "PRAGMA application_id=1329743171");
    execute(db, "PRAGMA user_version=1");
    execute(
        db,
        "CREATE TABLE checkpoint(id INTEGER PRIMARY KEY CHECK(id=1),"
        "data BLOB NOT NULL CHECK(typeof(data)='blob' AND length(data)>0))");
    execute(
        db,
        "CREATE TABLE effects(height BLOB PRIMARY KEY NOT NULL "
        "CHECK(typeof(height)='blob' AND length(height)=8),"
        "data BLOB NOT NULL CHECK(typeof(data)='blob' AND length(data)>0)) WITHOUT ROWID");
    const auto block = anchor();
    const auto bytes = encode({&block, 1});
    const auto statement = prepare(db, "INSERT INTO checkpoint(id,data) VALUES(1,?1)");
    bind(db, statement.get(), 1, bytes);
    require(db, sqlite3_step(statement.get()) == SQLITE_DONE && sqlite3_changes(db) == 1);
    insertEffect(db, block);
    transaction.finish("COMMIT");
}

enum class Fault {
    None,
    BeforeCommit,
    AfterCommit,
    UnknownAfterCommit
};

// Test-only adapter. The synthetic application effect is one row per applied block.
class SqliteStore final : public events::CheckpointStore {
public:
    SqliteStore(sqlite3* db, Fault fault, CheckpointChange trigger) noexcept
        : m_db{db}, m_fault{fault}, m_trigger{trigger}
    {
    }

    auto commit(
        CheckpointChange change,
        std::span<const CheckpointBlock> expected,
        std::span<const CheckpointBlock> replacement) noexcept -> CommitOutcome override
    {
        try {
            if (expected.empty() || replacement.empty()) {
                return CommitOutcome::Unknown;
            }
            const auto before = encode(expected);
            const auto after = encode(replacement);
            Transaction transaction{m_db};
            if (storedCheckpoint(m_db) != before) {
                transaction.finish("ROLLBACK");
                return CommitOutcome::Conflict;
            }
            for (const auto& block : expected) {
                if (!verifyEffect(m_db, block)) {
                    transaction.finish("ROLLBACK");
                    return CommitOutcome::Conflict;
                }
            }
            if (change == CheckpointChange::Advance) {
                insertEffect(m_db, replacement.back());
            } else {
                const auto statement = prepare(m_db, "DELETE FROM effects WHERE height>?1");
                const auto key = heightKey(replacement.back().header.position.number);
                bind(m_db, statement.get(), 1, key);
                require(
                    m_db,
                    sqlite3_step(statement.get()) == SQLITE_DONE &&
                        expected.size() >= replacement.size() &&
                        static_cast<std::size_t>(sqlite3_changes(m_db)) ==
                            expected.size() - replacement.size());
            }
            const auto statement = prepare(m_db, "UPDATE checkpoint SET data=?1 WHERE id=1");
            bind(m_db, statement.get(), 1, after);
            require(
                m_db, sqlite3_step(statement.get()) == SQLITE_DONE && sqlite3_changes(m_db) == 1);
            const auto inject =
                change == m_trigger && expected.back().header != replacement.back().header;
            if (inject && m_fault == Fault::BeforeCommit) {
                std::_Exit(71);
            }
            transaction.finish("COMMIT");
            if (inject && m_fault == Fault::AfterCommit) {
                std::_Exit(72);
            }
            if (inject && m_fault == Fault::UnknownAfterCommit) {
                return CommitOutcome::Unknown;
            }
            return CommitOutcome::Committed;
        } catch (...) {
            return CommitOutcome::Unknown;
        }
    }

private:
    sqlite3* m_db;
    Fault m_fault;
    CheckpointChange m_trigger;
};

int check(sqlite3* db, std::string_view mode)
{
    std::vector<CheckpointBlock> expected{anchor()};
    if (mode == "check-next") {
        expected.push_back(next());
    } else if (mode == "check-replacement") {
        expected.push_back(replacement());
    }
    if (storedCheckpoint(db) != encode(expected) ||
        integer(db, "SELECT count(*) FROM effects") !=
            static_cast<sqlite3_int64>(expected.size()) ||
        textValue(db, "PRAGMA integrity_check") != "ok") {
        return 10;
    }
    for (const auto& block : expected) {
        if (!verifyEffect(db, block)) {
            return 11;
        }
    }
    return 0;
}

int operate(sqlite3* db, std::string_view mode)
{
    const auto blocks = load(db);
    auto cursor = events::BlockLogCursor::restore(chain(), blocks);
    if (!cursor) {
        return 20;
    }
    const bool rollback = mode == "reorg" || mode == "rollback-before" ||
                          mode == "rollback-after" || mode == "rollback-unknown";
    const auto fault = mode == "advance-before" || mode == "rollback-before" ? Fault::BeforeCommit
                       : mode == "advance-after" || mode == "rollback-after" ? Fault::AfterCommit
                       : mode == "advance-unknown" || mode == "rollback-unknown"
                           ? Fault::UnknownAfterCommit
                           : Fault::None;
    SqliteStore store{db, fault, rollback ? CheckpointChange::Rollback : CheckpointChange::Advance};
    events::ReplayCommitter replay{std::move(*cursor), store};
    const auto fork = replacement();
    if (rollback) {
        const std::array path{fork.header, anchor().header};
        const auto recovered = replay.recover(11, path);
        if (mode == "rollback-unknown") {
            const auto again = replay.recover(11, path);
            return !recovered &&
                           recovered.error() ==
                               events::ReplayFailure{events::CommitError::Unknown} &&
                           replay.requiresReload() && !again &&
                           again.error() ==
                               events::ReplayFailure{events::CommitError::ReloadRequired}
                       ? 0
                       : 26;
        }
        if (recovered != std::size_t{1}) {
            return 21;
        }
        return replay.apply(fork.header, fork.logs) == events::Observation::Advanced ? 0 : 22;
    }

    const std::array path{blocks.back().header};
    if (replay.recover(path.front().position.number, path) != std::size_t{0}) {
        return 23;
    }
    const auto block = mode == "replacement" ? fork : next();
    const auto result = replay.apply(block.header, block.logs);
    if (mode == "advance-unknown") {
        const auto again = replay.apply(block.header, block.logs);
        return !result && result.error() == events::ReplayFailure{events::CommitError::Unknown} &&
                       replay.requiresReload() && !again &&
                       again.error() == events::ReplayFailure{events::CommitError::ReloadRequired}
                   ? 0
                   : 24;
    }
    const auto expected =
        mode == "duplicate-next" ? events::Observation::Duplicate : events::Observation::Advanced;
    return result == expected ? 0 : 25;
}

int staleCheckpoint(sqlite3* db)
{
    // Deliberately supply an outdated snapshot to exercise the database comparison.
    // This is a negative fixture, not the supported initialization contract.
    const auto old = anchor();
    auto cursor = events::BlockLogCursor::start(old.header, old.logs);
    if (!cursor) {
        return 30;
    }
    SqliteStore store{db, Fault::None, CheckpointChange::Advance};
    events::ReplayCommitter replay{std::move(*cursor), store};
    const auto fork = replacement();
    const auto result = replay.apply(fork.header, fork.logs);
    const auto repeated = replay.apply(fork.header, fork.logs);
    return !result && result.error() == events::ReplayFailure{events::CommitError::Conflict} &&
                   replay.requiresReload() && replay.tip() == old.header && !repeated &&
                   repeated.error() == events::ReplayFailure{events::CommitError::ReloadRequired}
               ? 0
               : 31;
}

}

int main(int argc, char** argv)
{
    if (argc != 3) {
        return 100;
    }
    const std::string_view mode{argv[2]};
    try {
        auto db = open(argv[1], mode == "init");
        if (mode == "init") {
            initialize(db.get());
            return 0;
        }
        if (mode == "check-anchor" || mode == "check-next" || mode == "check-replacement") {
            return check(db.get(), mode);
        }
        if (mode == "stale-checkpoint") {
            return staleCheckpoint(db.get());
        }
        if (mode == "advance" || mode == "advance-before" || mode == "advance-after" ||
            mode == "advance-unknown" || mode == "duplicate-next" || mode == "replacement" ||
            mode == "reorg" || mode == "rollback-before" || mode == "rollback-after" ||
            mode == "rollback-unknown") {
            return operate(db.get(), mode);
        }
        return 101;
    } catch (const std::exception& error) {
        std::println(stderr, "SQLite fixture: {}", error.what());
        return 102;
    }
}
