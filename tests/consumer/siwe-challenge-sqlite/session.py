"""Disposable qualification of atomic SIWE challenge and session-record commit."""
import pathlib
import subprocess
import sys
import tempfile

sys.dont_write_bytecode = True
from restart import ACCOUNT, ISSUED, PARTY, RECORD, SESSION, check, connection, initialize

NEW_ID = "0x" + "04" * 32
EXPECTED = (PARTY, NEW_ID, SESSION, "Fixture123", ACCOUNT, "84532", "42",
            PARTY, ISSUED + 50, ISSUED + 60, ISSUED + 240, "unsafe")
INSERT = "INSERT INTO established_session VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"


def initialize_session(database):
    initialize(database)
    with connection(database) as db:
        db.execute("""
            CREATE TABLE established_session (
                relying_party TEXT NOT NULL,
                id TEXT NOT NULL,
                challenge_session TEXT NOT NULL,
                nonce TEXT NOT NULL,
                account TEXT NOT NULL,
                chain_id TEXT NOT NULL,
                block_number TEXT NOT NULL,
                block_hash TEXT NOT NULL,
                block_time INTEGER NOT NULL,
                checked_at INTEGER NOT NULL,
                expires_at INTEGER NOT NULL CHECK(expires_at > checked_at),
                finality TEXT NOT NULL,
                PRIMARY KEY(relying_party,id)
            ) WITHOUT ROWID
        """)


def assert_state(database, consumed, records):
    check(database, consumed)
    with connection(database) as db:
        assert db.execute("SELECT * FROM established_session").fetchall() == records


def run(executable, scenario, database):
    def invoke(mode, expected=0):
        result = subprocess.run([executable, str(database), "session-" + mode],
                                timeout=10, check=False)
        if result.returncode != expected:
            raise RuntimeError(f"{mode}: expected {expected}, observed {result.returncode}")

    def unchanged():
        assert_state(database, 0, [])

    if scenario == "restart":
        invoke("consume")
    elif scenario == "concurrent":
        workers = []
        try:
            for _ in range(2):
                workers.append(subprocess.Popen(
                    [executable, str(database), "session-race"], stdin=subprocess.PIPE))
            for worker in workers:
                worker.stdin.write(b"g")
                worker.stdin.flush()
            assert sorted(worker.wait(timeout=10) for worker in workers) == [0, 10]
        finally:
            for worker in workers:
                if worker.poll() is None:
                    worker.kill()
                worker.wait(timeout=5)
                worker.stdin.close()
    elif scenario == "before-commit":
        invoke("before-commit", 71)
        unchanged()
        invoke("consume")
    elif scenario == "after-commit":
        invoke("after-commit", 72)
    elif scenario == "lost-ack":
        invoke("lost-ack", 14)
    elif scenario == "binding":
        for mode in ("wrong-session", "wrong-party"):
            invoke(mode, 11)
            unchanged()
        with connection(database) as db:
            db.execute("UPDATE challenge SET digest=?", ("0x" + "00" * 32,))
        invoke("consume", 11)
        with connection(database) as db:
            assert db.execute("SELECT consumed FROM challenge").fetchall() == [(0,)]
            assert db.execute("SELECT * FROM established_session").fetchall() == []
            db.execute("UPDATE challenge SET digest=?", (RECORD[8],))
        unchanged()
        invoke("consume")
    elif scenario == "clock":
        for mode in ("clock-rollback", "expired", "session-expired"):
            invoke(mode, 12)
            unchanged()
        invoke("consume")
    elif scenario == "unavailable":
        with connection(database) as db:
            db.execute("BEGIN IMMEDIATE")
            invoke("consume", 13)
            db.rollback()
        unchanged()
        with connection(database) as db:
            db.execute("ALTER TABLE established_session RENAME TO unavailable_session")
        invoke("consume", 13)
        check(database, 0)
        with connection(database) as db:
            assert db.execute("SELECT * FROM unavailable_session").fetchall() == []
            db.execute("ALTER TABLE unavailable_session RENAME TO established_session")
        unchanged()
        invoke("consume")
    elif scenario == "account-rejection":
        for mode in ("nonempty-code", "stale-account", "wrong-head"):
            invoke(mode, 15)
            unchanged()
        for mode in ("invalid-id", "invalid-expiration"):
            invoke(mode, 16)
            unchanged()
        invoke("consume")
    elif scenario == "collision":
        existing = EXPECTED[:3] + ("Other123",) + EXPECTED[4:]
        with connection(database) as db:
            db.execute(INSERT, existing)
        invoke("consume", 11)
        assert_state(database, 0, [existing])
        with connection(database) as db:
            db.execute("DELETE FROM established_session WHERE relying_party=? AND id=?",
                       (PARTY, NEW_ID))
        unchanged()
        invoke("consume")
    else:
        raise ValueError("Unknown scenario")

    assert_state(database, 1, [EXPECTED])
    invoke("consume", 10)
    assert_state(database, 1, [EXPECTED])


def main():
    executable, scenario = sys.argv[1:]
    with tempfile.TemporaryDirectory(prefix="onchain-session-") as directory:
        database = pathlib.Path(directory) / "session.sqlite"
        initialize_session(database)
        assert_state(database, 0, [])
        run(executable, scenario, database)


if __name__ == "__main__":
    main()
