"""Independent disposable session lifecycle and permanent revocation checks."""
import pathlib
import subprocess
import sys
import tempfile

sys.dont_write_bytecode = True
from restart import ISSUED, PARTY, connection
from session import EXPECTED, NEW_ID, assert_state, initialize_session


def run(executable, scenario, database):
    def invoke(mode, expected=0):
        result = subprocess.run([executable, str(database), mode], timeout=10, check=False)
        if result.returncode != expected:
            raise RuntimeError(f"{mode}: expected {expected}, observed {result.returncode}")

    def state(revoked_at=None):
        assert_state(database, 1, [EXPECTED])
        with connection(database) as db:
            expected = [] if revoked_at is None else [(PARTY, NEW_ID, revoked_at)]
            assert db.execute("SELECT * FROM revoked_session").fetchall() == expected

    invoke("inspect-active", 11)
    invoke("session-consume")
    state()
    invoke("inspect-active")
    if scenario == "binding":
        for suffix in ("wrong-party", "wrong-id", "wrong-wallet", "wrong-chain"):
            invoke("inspect-" + suffix, 11)
            invoke("revoke-" + suffix, 11)
            state()
        invoke("inspect-rollback", 19)
        invoke("revoke-rollback", 13)
        state()
        invoke("revoke-normal")
    elif scenario == "expiry":
        invoke("inspect-expired", 12)
        state()
        invoke("revoke-expired")
        state(ISSUED + 240)
        invoke("inspect-expired", 17)
        invoke("revoke-expired", 18)
        return
    elif scenario == "before-commit":
        invoke("revoke-before-commit", 71)
        state()
        invoke("inspect-active")
        invoke("revoke-normal")
    elif scenario == "after-commit":
        invoke("revoke-after-commit", 72)
    elif scenario == "lost-ack":
        invoke("revoke-lost-ack", 14)
    elif scenario == "concurrent":
        workers = []
        try:
            for _ in range(2):
                workers.append(subprocess.Popen(
                    [executable, str(database), "revoke-race"], stdin=subprocess.PIPE))
            for worker in workers:
                worker.stdin.write(b"g")
                worker.stdin.flush()
            assert sorted(worker.wait(timeout=10) for worker in workers) == [0, 18]
        finally:
            for worker in workers:
                if worker.poll() is None:
                    worker.kill()
                worker.wait(timeout=5)
                worker.stdin.close()
    elif scenario == "unavailable":
        with connection(database) as db:
            db.execute("BEGIN IMMEDIATE")
            invoke("revoke-normal", 13)
            db.rollback()
        state()
        with connection(database) as db:
            db.execute("ALTER TABLE revoked_session RENAME TO unavailable_revocation")
        invoke("inspect-active", 13)
        invoke("revoke-normal", 13)
        with connection(database) as db:
            db.execute("ALTER TABLE unavailable_revocation RENAME TO revoked_session")
        state()
        invoke("revoke-normal")
    elif scenario == "malformed":
        with connection(database) as db:
            db.execute("UPDATE established_session SET block_hash=?", ("0x" + "00" * 32,))
        invoke("inspect-active", 19)
        with connection(database) as db:
            db.execute("UPDATE established_session SET block_hash=?", (EXPECTED[7],))
        state()
        invoke("revoke-normal")
    else:
        raise ValueError("Unknown scenario")
    state(ISSUED + 61)
    invoke("inspect-active", 17)
    invoke("revoke-normal", 18)
    invoke("session-consume", 10)
    state(ISSUED + 61)


def main():
    executable, scenario = sys.argv[1:]
    with tempfile.TemporaryDirectory(prefix="onchain-session-lifecycle-") as directory:
        database = pathlib.Path(directory) / "session.sqlite"
        initialize_session(database)
        with connection(database) as db:
            db.execute("""
                CREATE TABLE revoked_session (
                    relying_party TEXT NOT NULL,
                    id TEXT NOT NULL,
                    revoked_at INTEGER NOT NULL,
                    PRIMARY KEY(relying_party,id)
                ) WITHOUT ROWID
            """)
        run(executable, scenario, database)


if __name__ == "__main__":
    main()
