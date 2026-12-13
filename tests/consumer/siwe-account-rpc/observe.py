"""Qualify account observation using an isolated historical read-only EVM."""

import copy
import json
import selectors
import subprocess
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "support"))
from isolated_evm import block, require, rpc, with_node

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "siwe-challenge-sqlite"))
from restart import initialize, check

ACCOUNT = "0xef5efa8a961e92b458c2efb46d166afae365c6f8"
FIXTURE_TIME = 1709164850


def envelope(identifier, result):
    return json.dumps({"jsonrpc": "2.0", "id": str(identifier), "result": result},
                      separators=(",", ":"))


def verify_session(name, executable, database, mode, latest):
    # Only the fixed independent reference reads are forwarded to the isolated node.
    pinned = {"blockHash": latest["hash"], "requireCanonical": True}
    sequence = [
        ("eth_chainId", []),
        ("eth_getBlockByNumber", ["finalized", False]),
        ("eth_getBlockByNumber", ["safe", False]),
        ("eth_getBlockByNumber", ["latest", False]),
        ("eth_getCode", [ACCOUNT, pinned]),
        ("eth_getBlockByNumber", ["latest", False]),
    ]
    if mode == "nonempty":
        sequence.pop()
    with subprocess.Popen([executable, "session", str(database), mode],
                          stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                          text=True, bufsize=1) as child:
        try:
            with selectors.DefaultSelector() as ready:
                ready.register(child.stdout, selectors.EVENT_READ)
                for identifier, (method, params) in enumerate(sequence, 1):
                    require(ready.select(timeout=10), "SDK account request timeout")
                    line = child.stdout.readline(4096)
                    require(line.endswith("\n"), "Missing or oversized SDK account request")
                    require(json.loads(line) == {
                        "jsonrpc": "2.0", "id": str(identifier),
                        "method": method, "params": params
                    }, f"Unexpected SDK account request {identifier}")
                    result = rpc(name, method, params)
                    # Controlled negative fixture; not a claim about actual node code.
                    if mode == "nonempty" and method == "eth_getCode":
                        result = "0x00"
                    child.stdin.write(envelope(identifier, result) + "\n")
                    child.stdin.flush()
            output, _ = child.communicate(timeout=10)
            require(child.returncode == 0 and not output,
                    f"SDK account session failed: exit {child.returncode}")
        finally:
            if child.poll() is None:
                child.kill()
                child.communicate(timeout=5)


def observe(name, executable):
    chain = rpc(name, "eth_chainId", [])
    latest = block(name, "latest")
    safe = block(name, "safe")
    finalized = block(name, "finalized")
    require(chain == "0x14a34" and int(latest["timestamp"], 16) == FIXTURE_TIME,
            "Unexpected isolated chain or clock")
    require(rpc(name, "eth_accounts", []) == [], "Unexpected unlocked accounts")
    # Correlate the read to the exact captured block, not a moving latest tag.
    code = rpc(name, "eth_getCode", [
        ACCOUNT, {"blockHash": latest["hash"], "requireCanonical": True}
    ])
    recheck = block(name, "latest")
    require(code == "0x" and recheck["hash"] == latest["hash"],
            "Unexpected account code or changed head")
    results = [chain, latest, safe, finalized, code, recheck]

    def run(scenario, values, identifiers=None, database=None):
        ids = identifiers if identifiers is not None else range(1, 7)
        arguments = [executable, scenario, *(
            envelope(identifier, value) for identifier, value in zip(ids, values, strict=True)
        )]
        if database is not None:
            arguments.append(str(database))
        subprocess.run(arguments, check=True, timeout=15)

    run("empty", results)
    # These negative responses are controlled fixture mutations, not claims
    # about the node's observed account state.
    run("correlation", results, [1, 2, 3, 4, 9, 6])
    for scenario, index, replacement in (
        ("chain", 0, "0x2105"),
        ("missing", 4, None),
        ("nonempty", 4, "0x00"),
        ("nonempty", 4, "0x0"),
    ):
        changed = list(results)
        changed[index] = replacement
        run(scenario, changed)
    changed = copy.deepcopy(results)
    changed[5]["hash"] = "0x" + "09" * 32
    run("changed-head", changed)
    changed = copy.deepcopy(results)
    changed[2] = dict(changed[2], timestamp="0x00")
    # Timestamp projection is required for the observed head and its recheck.
    changed[1]["timestamp"] = "0x00"
    run("timestamp", changed)
    # Reuse the same historical results and the independent disposable store.
    # Test rejection before success so an already-consumed row cannot mask it.
    with tempfile.TemporaryDirectory(prefix="onchain-siwe-account-") as directory:
        database = Path(directory) / "fixture.sqlite"
        initialize(database)
        check(database, 0)
        run("correlation", results, [1, 2, 3, 4, 9, 6], database)
        check(database, 0)
        for scenario, index, replacement in (
            ("chain", 0, "0x2105"),
            ("missing", 4, None),
            ("nonempty", 4, "0x00"),
            ("nonempty", 4, "0x0"),
        ):
            changed = list(results)
            changed[index] = replacement
            run(scenario, changed, database=database)
            check(database, 0)
        changed = copy.deepcopy(results)
        changed[5]["hash"] = "0x" + "09" * 32
        run("changed-head", changed, database=database)
        check(database, 0)
        changed = copy.deepcopy(results)
        changed[1]["timestamp"] = "0x00"
        run("timestamp", changed, database=database)
        check(database, 0)
        run("empty", results, database=database)
        check(database, 1)
        run("replay", results, database=database)
        check(database, 1)
    with tempfile.TemporaryDirectory(prefix="onchain-siwe-session-") as directory:
        database = Path(directory) / "fixture.sqlite"
        initialize(database)
        verify_session(name, executable, database, "nonempty", latest)
        check(database, 0)
        verify_session(name, executable, database, "consume", latest)
        check(database, 1)
        verify_session(name, executable, database, "replay", latest)
        check(database, 1)
    require(block(name, "latest")["hash"] == latest["hash"] and
            rpc(name, "eth_getCode", [ACCOUNT, {"blockHash": latest["hash"],
                                               "requireCanonical": True}]) == code,
            "Read-only fixture state changed")
    print("Isolated account observations and session: exact 5/6/6 reads, checked SQLite consumption and replay rejection verified.")


def main():
    if len(sys.argv) != 2:
        return 2
    try:
        with_node("onchain-sdk-siwe-account-", lambda name: observe(name, sys.argv[1]),
                  accounts=0, chain_id=84532, historical_siwe=True)
    except (RuntimeError, subprocess.SubprocessError, ValueError) as error:
        print(f"Local account fixture failed: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
