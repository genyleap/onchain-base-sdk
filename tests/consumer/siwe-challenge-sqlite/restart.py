"""Disposable database integration for the installed SIWE challenge boundary."""

import datetime
from contextlib import contextmanager
import pathlib
import sqlite3
import subprocess
import sys
import tempfile

PARTY = "0x" + "01" * 32
SESSION = "0x" + "02" * 32
ACCOUNT = "0xef5efa8a961e92b458c2efb46d166afae365c6f8"
DIGEST = "0x06f88d63538c8f906d75ab8de9478161cd7e32ab92b175041a84dfa350098552"
MESSAGE = (
    "example.invalid wants you to sign in with your Ethereum account:\n"
    "0xEF5efa8a961E92B458C2Efb46D166aFae365C6F8\n\n\n"
    "URI: https://example.invalid/login\n"
    "Version: 1\n"
    "Chain ID: 84532\n"
    "Nonce: Fixture123\n"
    "Issued At: 2024-02-29T00:00:00Z\n"
    "Expiration Time: 2024-02-29T00:05:00Z"
)
ISSUED = int(datetime.datetime(2024, 2, 29, tzinfo=datetime.timezone.utc).timestamp())
RECORD = (PARTY, "Fixture123", SESSION, ACCOUNT, "84532", "example.invalid",
          "https://example.invalid/login", MESSAGE, DIGEST, ISSUED, ISSUED + 300, 0)
INSERT = "INSERT INTO challenge VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"


@contextmanager
def connection(database):
    db = sqlite3.connect(database)
    try:
        with db:
            yield db
    finally:
        db.close()


def initialize(database):
    with connection(database) as db:
        db.execute("PRAGMA journal_mode=DELETE")
        db.execute("PRAGMA synchronous=FULL")
        db.executescript("""
            PRAGMA application_id=1329743187;
            PRAGMA user_version=1;
            CREATE TABLE challenge (
                relying_party TEXT NOT NULL,
                nonce TEXT NOT NULL,
                session TEXT NOT NULL,
                account TEXT NOT NULL,
                chain_id TEXT NOT NULL,
                domain TEXT NOT NULL,
                uri TEXT NOT NULL,
                message TEXT NOT NULL,
                digest TEXT NOT NULL,
                issued_at INTEGER NOT NULL,
                expires_at INTEGER NOT NULL CHECK(expires_at > issued_at),
                consumed INTEGER NOT NULL CHECK(consumed IN (0,1)),
                PRIMARY KEY(relying_party, nonce)
            ) WITHOUT ROWID;
        """)
        db.execute(INSERT, RECORD)


def run(executable, database, mode, expected=0, *, checked=False):
    selected_mode = "checked-" + mode if checked else mode
    result = subprocess.run([executable, str(database), selected_mode], timeout=10, check=False)
    if result.returncode != expected:
        raise RuntimeError(f"{mode}: expected {expected}, observed {result.returncode}")


def check(database, consumed):
    with connection(database) as db:
        assert db.execute("PRAGMA integrity_check").fetchall() == [("ok",)]
        assert db.execute("SELECT * FROM challenge").fetchall() == [RECORD[:-1] + (consumed,)]


def race(executable, database, *, checked=False):
    workers = []
    try:
        for _ in range(2):
            workers.append(subprocess.Popen(
                [executable, str(database), "checked-race" if checked else "race"], stdin=subprocess.PIPE
            ))
        for worker in workers:
            worker.stdin.write(b"g")
            worker.stdin.flush()
        codes = sorted(worker.wait(timeout=10) for worker in workers)
        assert codes == [0, 10], f"Unexpected concurrent outcomes: {codes}"
    finally:
        for worker in workers:
            if worker.poll() is None:
                worker.kill()
            worker.wait(timeout=5)
            worker.stdin.close()


def main():
    global MESSAGE, RECORD
    executable, scenario, *profile = sys.argv[1:]
    checked = profile in (["checked"], ["verify-checked"])
    if profile in (["verify"], ["verify-checked"]):
        MESSAGE += ("\nResources:\n- urn:verify:provider:x"
                    "\n- urn:verify:provider:x:verified:eq:true"
                    "\n- urn:verify:provider:x:followers:gte:100"
                    "\n- urn:verify:action:fixture_action")
        RECORD = RECORD[:7] + (MESSAGE,) + RECORD[8:]
    elif profile and not checked:
        raise ValueError("Unknown fixture profile")
    with tempfile.TemporaryDirectory(prefix="onchain-siwe-") as directory:
        database = pathlib.Path(directory) / "fixture.sqlite"
        initialize(database)
        check(database, 0)

        def invoke(mode, expected=0):
            run(executable, database, mode, expected, checked=checked)

        if scenario == "account-rejection" and checked:
            for mode in ("nonempty-code", "stale-account", "wrong-head"):
                invoke(mode, 15)
                check(database, 0)
            invoke("consume")
        elif scenario == "restart":
            invoke("consume")
        elif scenario == "concurrent":
            race(executable, database, checked=checked)
        elif scenario == "before-commit":
            invoke("before-commit", 71)
            check(database, 0)
            invoke("consume")
        elif scenario == "after-commit":
            invoke("after-commit", 72)
        elif scenario == "lost-ack":
            invoke("lost-ack", 14)
        elif scenario == "binding":
            invoke("wrong-session", 11)
            invoke("wrong-party", 11)
            with connection(database) as db:
                duplicate = list(RECORD)
                duplicate[2] = "0x" + "03" * 32
                try:
                    db.execute(INSERT, duplicate)
                except sqlite3.IntegrityError:
                    pass
                else:
                    raise RuntimeError("Cross-session nonce uniqueness failed")
            check(database, 0)
            # Fixed, trusted SQL statements; values are always bound.
            for alter, restore, wrong, original in (
                ("UPDATE challenge SET account=?", "UPDATE challenge SET account=?",
                 "0x" + "33" * 20, ACCOUNT),
                ("UPDATE challenge SET chain_id=?", "UPDATE challenge SET chain_id=?", "8453", "84532"),
                ("UPDATE challenge SET domain=?", "UPDATE challenge SET domain=?", "other.invalid", RECORD[5]),
                ("UPDATE challenge SET uri=?", "UPDATE challenge SET uri=?", "https://example.invalid/other", RECORD[6]),
                ("UPDATE challenge SET message=?", "UPDATE challenge SET message=?", MESSAGE + " ", MESSAGE),
                ("UPDATE challenge SET digest=?", "UPDATE challenge SET digest=?", "0x" + "00" * 32, DIGEST),
                ("UPDATE challenge SET issued_at=?", "UPDATE challenge SET issued_at=?", ISSUED + 1, ISSUED),
                ("UPDATE challenge SET expires_at=?", "UPDATE challenge SET expires_at=?", ISSUED + 301, ISSUED + 300),
            ):
                with connection(database) as db:
                    db.execute(alter, (wrong,))
                invoke("consume", 11)
                with connection(database) as db:
                    assert db.execute("SELECT consumed FROM challenge").fetchall() == [(0,)]
                    db.execute(restore, (original,))
                check(database, 0)
            invoke("consume")
        elif scenario == "clock":
            invoke("expired", 12)
            invoke("clock-rollback", 12)
            check(database, 0)
            invoke("consume")
        elif scenario == "unavailable":
            with connection(database) as db:
                db.execute("BEGIN IMMEDIATE")
                invoke("consume", 13)
                db.rollback()
            check(database, 0)
            with connection(database) as db:
                db.execute("PRAGMA user_version=2")
            invoke("consume", 13)
            with connection(database) as db:
                db.execute("PRAGMA user_version=1")
            check(database, 0)
            invoke("consume")
        else:
            raise ValueError(f"Unknown scenario: {scenario}")

        check(database, 1)
        # New process and database connection, not an automatic SDK retry.
        invoke("consume", 10)
        check(database, 1)


if __name__ == "__main__":
    main()
