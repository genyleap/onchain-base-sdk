"""Qualify the installed EarnRpc component against a disposable read-only EVM."""
import hashlib
import json
from pathlib import Path
import selectors
import subprocess
import sys

sys.dont_write_bytecode = True
TESTS = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(TESTS / "support"))
from isolated_evm import block, require, rpc, with_node

ASSET = "0x" + "0" * 36 + "1001"
VAULT = "0x" + "0" * 36 + "1002"
CONTRACTS = {ASSET: "TestEarnAsset", VAULT: "TestEarnVault"}
MODES = ("vault", "position", "comparison", "zero", "changed")


def fixture(name):
    path = TESTS / "fixtures/contracts/TestEarnVault.sol"
    artifact = json.loads(path.with_suffix(".json").read_text())
    require(artifact["compiler"] == "0.8.30+commit.73712a01.Emscripten.clang",
            "Unexpected fixture compiler")
    require(hashlib.sha256(path.read_bytes()).hexdigest() == artifact["sourceSha256"],
            "Fixture source digest mismatch")
    require(rpc(name, "eth_accounts", []) == [], "Unexpected unlocked account")
    runtimes = {}
    for address, contract in CONTRACTS.items():
        entry = artifact["contracts"][contract]
        runtime = entry["runtime"]
        require(hashlib.sha256(bytes.fromhex(runtime[2:])).hexdigest() == entry["runtimeSha256"],
                "Fixture runtime digest mismatch")
        rpc(name, "anvil_setCode", [address, runtime])
        runtimes[address] = runtime
    snapshot = rpc(name, "evm_snapshot", [])
    rpc(name, "evm_mine", [])
    head = block(name, "latest")
    verify_code(name, head, runtimes)
    return head, runtimes, snapshot


def verify_code(name, head, runtimes):
    pinned = {"blockHash": head["hash"], "requireCanonical": True}
    for address, runtime in runtimes.items():
        require(rpc(name, "eth_getCode", [address, pinned]) == runtime,
                "Fixture runtime mismatch")


def word(value):
    return f"{value:064x}"


def expected_reads(head, mode):
    pinned = {"blockHash": head["hash"], "requireCanonical": True}
    yield "eth_chainId", [], "0x2105"
    yield "eth_getBlockByNumber", [head["number"], False], None
    calls = [(VAULT, "38d52e0f", 0x1001),
             (ASSET, "313ce567", 6),
             (VAULT, "313ce567", 18),
             (VAULT, "01e1d114", 1000061),
             (VAULT, "18160ddd", 10**18),
             (VAULT, "07a2d13a" + word(10**18), 1000061)]
    if mode != "vault":
        owner = 0x34 if mode == "zero" else 0x33
        shares = 0 if mode == "zero" else 5 * 10**17
        calls += [(VAULT, "70a08231" + word(owner), shares),
                  (VAULT, "07a2d13a" + word(shares), shares * 1000061 // 10**18)]
    for address, data, value in calls:
        yield "eth_call", [{"to": address, "data": "0x" + data}, pinned], "0x" + word(value)
    yield "eth_getBlockByNumber", [head["number"], False], None


def verify(name, executable, mode, head, snapshot):
    reads = list(expected_reads(head, mode))
    replacement = None
    arguments = [executable, mode, str(int(head["number"], 16)), head["hash"]]
    with subprocess.Popen(arguments, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                          text=True, bufsize=1) as child:
        try:
            with selectors.DefaultSelector() as ready:
                ready.register(child.stdout, selectors.EVENT_READ)
                for identifier, (method, params, expected) in enumerate(reads, 1):
                    require(ready.select(timeout=10), "SDK request timeout")
                    line = child.stdout.readline(4096)
                    require(line.endswith("\n"), "Missing or oversized request")
                    require(json.loads(line) == {"jsonrpc": "2.0", "id": str(identifier),
                                                "method": method, "params": params},
                            f"Unexpected SDK request at step {identifier}")
                    # All relayed methods and arguments are independently fixed.
                    if mode == "changed" and identifier == len(reads):
                        require(rpc(name, "evm_revert", [snapshot]) is True,
                                "Fixture snapshot restoration failed")
                        rpc(name, "evm_setNextBlockTimestamp", [int(head["timestamp"], 16) + 2])
                        rpc(name, "evm_mine", [])
                        replacement = block(name, "latest")
                        require(replacement["number"] == head["number"] and
                                replacement["hash"] != head["hash"], "No replacement branch")
                    result = rpc(name, method, params)
                    if expected is not None:
                        require(result == expected, "Independent fixture value mismatch")
                    elif method == "eth_getBlockByNumber":
                        target = replacement or head
                        require(result["number"] == target["number"] and
                                result["hash"] == target["hash"] and
                                result["parentHash"] == target["parentHash"],
                                "Unexpected observed block")
                    child.stdin.write(json.dumps({"jsonrpc": "2.0", "id": str(identifier),
                                                  "result": result}, separators=(",", ":")) + "\n")
                    child.stdin.flush()
            output, _ = child.communicate(timeout=10)
            require(child.returncode == 0 and not output,
                    f"SDK terminal outcome mismatch: exit {child.returncode}")
        finally:
            if child.poll() is None:
                child.kill()
                child.communicate(timeout=5)
    current = replacement or head
    require(block(name, "latest")["hash"] == current["hash"], "Unexpected head change")
    print(f"{mode}: {len(reads)} actual, exact read requests; expected terminal outcome passed.")
    return current


def run(name, executable):
    head, runtimes, snapshot = fixture(name)
    for mode in MODES:
        current = verify(name, executable, mode, head, snapshot)
        verify_code(name, current, runtimes)
    require(rpc(name, "eth_accounts", []) == [], "Unexpected unlocked account")


def main():
    if len(sys.argv) != 2:
        return 2
    with_node("onchain-sdk-earn-", lambda name: run(name, sys.argv[1]),
              accounts=0, chain_id=8453)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
