"""Qualify account observation using an isolated historical read-only EVM."""

import copy
import json
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "support"))
from isolated_evm import block, require, rpc, with_node

ACCOUNT = "0xef5efa8a961e92b458c2efb46d166afae365c6f8"
FIXTURE_TIME = 1709164850


def envelope(identifier, result):
    return json.dumps({"jsonrpc": "2.0", "id": str(identifier), "result": result},
                      separators=(",", ":"))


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

    def run(scenario, values, identifiers=None):
        ids = identifiers if identifiers is not None else range(1, 7)
        subprocess.run([executable, scenario, *(
            envelope(identifier, value) for identifier, value in zip(ids, values, strict=True)
        )], check=True, timeout=15)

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
    require(block(name, "latest")["hash"] == latest["hash"] and
            rpc(name, "eth_getCode", [ACCOUNT, {"blockHash": latest["hash"],
                                               "requireCanonical": True}]) == code,
            "Read-only fixture state changed")
    print("Isolated account observations and controlled response rejection verified.")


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
