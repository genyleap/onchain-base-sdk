"""Run the installed SDK fixture only against a private disposable SQLite database."""

import pathlib
import subprocess
import sys
import tempfile


def run(executable, database, mode, expected=0):
    result = subprocess.run(
        [executable, str(database), mode], timeout=10, check=False
    )
    if result.returncode != expected:
        raise RuntimeError(
            f"{mode}: expected exit {expected}, observed {result.returncode}"
        )


def main():
    executable, scenario = sys.argv[1:]
    with tempfile.TemporaryDirectory(prefix="onchain-events-") as directory:
        database = pathlib.Path(directory) / "fixture.sqlite"
        run(executable, database, "init")
        run(executable, database, "check-anchor")

        if scenario == "normal":
            run(executable, database, "advance")
            run(executable, database, "check-next")
            run(executable, database, "reorg")
            run(executable, database, "check-replacement")
        elif scenario == "advance-before":
            run(executable, database, "advance-before", 71)
            run(executable, database, "check-anchor")
            run(executable, database, "advance")
            run(executable, database, "check-next")
        elif scenario == "advance-after":
            run(executable, database, "advance-after", 72)
            run(executable, database, "check-next")
            run(executable, database, "duplicate-next")
            run(executable, database, "check-next")
        elif scenario == "rollback-before":
            run(executable, database, "advance")
            run(executable, database, "rollback-before", 71)
            run(executable, database, "check-next")
            run(executable, database, "reorg")
            run(executable, database, "check-replacement")
        elif scenario == "rollback-after":
            run(executable, database, "advance")
            run(executable, database, "rollback-after", 72)
            run(executable, database, "check-anchor")
            run(executable, database, "replacement")
            run(executable, database, "check-replacement")
        elif scenario == "lost-ack":
            run(executable, database, "advance-unknown")
            run(executable, database, "check-next")
            run(executable, database, "duplicate-next")
            run(executable, database, "check-next")
        elif scenario == "rollback-unknown":
            run(executable, database, "advance")
            run(executable, database, "rollback-unknown")
            run(executable, database, "check-anchor")
            run(executable, database, "replacement")
            run(executable, database, "check-replacement")
        elif scenario == "stale-checkpoint":
            run(executable, database, "advance")
            run(executable, database, "stale-checkpoint")
            run(executable, database, "check-next")
        else:
            raise ValueError(f"Unknown scenario: {scenario}")


if __name__ == "__main__":
    main()
