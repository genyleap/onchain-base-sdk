"""Independent process qualification of a disposable Verify token store."""
from contextlib import contextmanager
from pathlib import Path
import sqlite3
import subprocess
import sys
import tempfile

APP = "0x" + "01" * 32
OTHER_APP = "0x" + "02" * 32
WALLET_A = "0x" + "00" * 19 + "33"
WALLET_B = "0x" + "00" * 19 + "44"
TOKEN = "synthetic-token"
ACTION = "fixture_action"
RECORD_A = (APP, TOKEN, WALLET_A, ACTION)
RECORD_B = (APP, TOKEN, WALLET_B, ACTION)


@contextmanager
def connection(path):
    db = sqlite3.connect(path)
    try:
        with db:
            yield db
    finally:
        db.close()


def initialize(path):
    with connection(path) as db:
        db.executescript("""
            PRAGMA journal_mode=DELETE;
            PRAGMA synchronous=FULL;
            PRAGMA application_id=1329743188;
            PRAGMA user_version=1;
            CREATE TABLE token_claim(
                application TEXT NOT NULL COLLATE BINARY,
                token TEXT NOT NULL COLLATE BINARY,
                wallet TEXT NOT NULL,
                action TEXT NOT NULL,
                PRIMARY KEY(application, token)
            ) WITHOUT ROWID;
        """)


def check(path, expected):
    with connection(path) as db:
        assert db.execute("PRAGMA integrity_check").fetchall() == [("ok",)]
        rows = db.execute("SELECT application,token,wallet,action FROM token_claim").fetchall()
        assert sorted(rows) == sorted(expected)


def run(exe, path, mode="consume", profile="a", expected=0):
    result = subprocess.run([exe, str(path), mode, profile], timeout=10, check=False)
    assert result.returncode == expected, (mode, profile, expected, result.returncode)


def race(exe, path):
    workers = []
    try:
        for profile in ("a", "b"):
            workers.append(subprocess.Popen([exe, str(path), "race", profile], stdin=subprocess.PIPE))
        for worker in workers:
            worker.stdin.write(b"g")
            worker.stdin.flush()
        codes = [worker.wait(timeout=10) for worker in workers]
        assert sorted(codes) == [0, 10], codes
        return RECORD_A if codes[0] == 0 else RECORD_B
    finally:
        for worker in workers:
            if worker.poll() is None:
                worker.kill()
            worker.wait(timeout=5)
            worker.stdin.close()


def main():
    exe, scenario = sys.argv[1:]
    with tempfile.TemporaryDirectory(prefix="onchain-verify-token-") as directory:
        path = Path(directory) / "fixture.sqlite"
        initialize(path)
        check(path, [])
        expected = [RECORD_A]
        if scenario == "restart":
            run(exe, path)
            run(exe, path, expected=10)
        elif scenario == "cross-wallet":
            run(exe, path)
            run(exe, path, profile="b", expected=10)
            run(exe, path, profile="other-action", expected=10)
        elif scenario == "namespace":
            run(exe, path)
            run(exe, path, profile="other-app")
            run(exe, path, profile="other-token")
            expected += [(OTHER_APP, TOKEN, WALLET_A, ACTION),
                         (APP, "Synthetic-token", WALLET_A, ACTION)]
            run(exe, path, profile="other-app", expected=10)
            run(exe, path, profile="other-token", expected=10)
        elif scenario == "concurrent":
            expected = [race(exe, path)]
        elif scenario == "before-commit":
            run(exe, path, "before-commit", expected=71)
            check(path, [])
            run(exe, path, profile="b")
            expected = [RECORD_B]
        elif scenario == "after-commit":
            run(exe, path, "after-commit", expected=72)
        elif scenario == "lost-ack":
            run(exe, path, "lost-ack", expected=14)
        elif scenario == "rejected":
            run(exe, path, "rejected", expected=11)
            check(path, [])
            run(exe, path)
        elif scenario == "unavailable":
            with connection(path) as db:
                db.execute("BEGIN IMMEDIATE")
                run(exe, path, expected=13)
                db.rollback()
            check(path, [])
            with connection(path) as db:
                db.execute("PRAGMA user_version=2")
            run(exe, path, expected=13)
            with connection(path) as db:
                db.execute("PRAGMA user_version=1")
            check(path, [])
            run(exe, path)
        else:
            raise ValueError(scenario)
        check(path, expected)
        # Separate later contender; never an automatic retry of uncertain commit.
        run(exe, path, profile="b", expected=10)
        check(path, expected)


if __name__ == "__main__":
    main()
