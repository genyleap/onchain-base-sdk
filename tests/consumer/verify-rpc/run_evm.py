"""Independent candidate ABI execution, never a real service attestation."""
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

REGISTRY = "0x" + "0" * 36 + "1001"
EXPIRATION = 1709165450
MODES = ("selected", "current", "rejected", "changed")


def word(value):
    return f"{value:064x}"


def fixture(name):
    source = TESTS / "fixtures/contracts/TestVerifyRegistry.sol"
    artifact = json.loads(source.with_suffix(".json").read_text())
    require(artifact["compiler"] == "0.8.30+commit.73712a01.Emscripten.clang",
            "Unexpected fixture compiler")
    require(hashlib.sha256(source.read_bytes()).hexdigest() == artifact["sourceSha256"],
            "Fixture source mismatch")
    require(rpc(name, "eth_accounts", []) == [], "Unexpected unlocked accounts")
    item = artifact["contracts"]["TestVerifyRegistry"]
    runtime = item["runtime"]
    require(hashlib.sha256(bytes.fromhex(runtime[2:])).hexdigest() == item["runtimeSha256"],
            "Fixture runtime mismatch")
    rpc(name, "anvil_setCode", [REGISTRY, runtime])
    rpc(name, "evm_setNextBlockTimestamp", [1709164851])
    rpc(name, "evm_mine", [])
    return runtime


def pinned(head):
    return {"blockHash": head["hash"], "requireCanonical": True}


def verify(name, executable, mode, runtime):
    heads = {tag: block(name, tag) for tag in ("latest", "safe", "finalized")}
    head = heads["latest"]
    timestamp = int(head["timestamp"], 16)
    require(0 < EXPIRATION - timestamp <= 600, "Historical fixture clock mismatch")
    require(rpc(name, "eth_getCode", [REGISTRY, pinned(head)]) == runtime,
            "Installed runtime mismatch")
    reads = [("eth_chainId", [], "0x14a34")]
    if mode != "selected":
        reads.extend(("eth_getBlockByNumber", [tag, False], heads[tag])
                     for tag in ("finalized", "safe"))
    reads.append(("eth_getBlockByNumber", ["latest", False], head))
    # Independent canonical ABI: five heads, 65-byte dynamic value, padding.
    data = ("8aa4a4bc" + word(0x34 if mode == "rejected" else 0x33) +
            word(0x44) + word(5) + word(EXPIRATION) + word(160) +
            word(65) + word(1) + word(1) + "1b" + "00" * 31)
    reads.append(("eth_call", [{"to": REGISTRY, "data": "0x" + data}, pinned(head)],
                  "0x" + word(0 if mode == "rejected" else 1)))
    if mode != "rejected":
        reads.append(("eth_getBlockByNumber", ["latest", False], head))
    args = [executable, mode, str(int(head["number"], 16)), head["hash"], str(timestamp)]
    for tag in ("safe", "finalized"):
        args.extend([str(int(heads[tag]["number"], 16)), heads[tag]["hash"]])
    current = head
    with subprocess.Popen(args, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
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
                            f"Unexpected request at step {identifier}")
                    if mode == "changed" and identifier == len(reads):
                        rpc(name, "evm_setNextBlockTimestamp", [timestamp + 1])
                        rpc(name, "evm_mine", [])
                        current = block(name, "latest")
                        require(current["hash"] != head["hash"] and
                                current["parentHash"] == head["hash"],
                                "Expected new latest header")
                        expected = current
                    # Only independent, fixed requests are forwarded, never arbitrary IPC.
                    result = rpc(name, method, params)
                    if method == "eth_getBlockByNumber":
                        require(all(result[key] == expected[key] for key in
                                    ("number", "hash", "parentHash", "timestamp")),
                                "Independent header mismatch")
                    else:
                        require(result == expected, "Independent ABI result mismatch")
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
    require(block(name, "latest")["hash"] == current["hash"], "Unexpected head change")
    require(rpc(name, "eth_getCode", [REGISTRY, pinned(current)]) == runtime,
            "Runtime changed")
    print(f"{mode}: {len(reads)} exact EVM reads; expected terminal result passed.")


def run(name, executable):
    runtime = fixture(name)
    for mode in MODES:
        verify(name, executable, mode, runtime)
    require(rpc(name, "eth_accounts", []) == [], "Unexpected unlocked accounts")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit(2)
    with_node("onchain-sdk-verify-", lambda name: run(name, sys.argv[1]),
              accounts=0, chain_id=84532, historical_siwe=True)
