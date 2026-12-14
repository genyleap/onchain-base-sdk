"""Run the installed SDK against synthetic native Basenames contracts in isolated Anvil."""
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
REVERSE = "0x" + "0" * 36 + "1002"
FORWARD = "0x" + "0" * 36 + "1003"
REGISTRAR = "0x" + "0" * 36 + "1004"
ACCOUNT = "0x" + "0" * 38 + "33"
MISMATCH = "0x" + "0" * 38 + "34"
ABSENT = "0x" + "0" * 38 + "35"
MODES = ("manual", "composed", "registrar", "registrar-mismatch", "registrar-absent")
CONTRACTS = {
    REGISTRY: "TestBasenamesRegistry",
    REVERSE: "TestBasenamesReverse",
    FORWARD: "TestBasenamesForward",
    REGISTRAR: "TestStandaloneReverseRegistrar",
}


def fixture(name):
    path = TESTS / "fixtures/contracts/TestBasenames.sol"
    artifact = json.loads(path.with_suffix(".json").read_text())
    require(hashlib.sha256(path.read_bytes()).hexdigest() == artifact["sourceSha256"],
            "Fixture source digest mismatch")
    require(rpc(name, "eth_accounts", []) == [], "Unexpected unlocked account")
    runtimes = {}
    for address, contract in CONTRACTS.items():
        entry = artifact["contracts"][contract]
        runtime = entry["runtime"]
        require(hashlib.sha256(bytes.fromhex(runtime[2:])).hexdigest() == entry["runtimeSha256"],
                "Fixture runtime digest mismatch")
        # Setup only, on the disposable network-disabled node. No signed transactions.
        rpc(name, "anvil_setCode", [address, runtime])
        runtimes[address] = runtime
    rpc(name, "evm_mine", [])
    head = block(name, "latest")
    pinned = {"blockHash": head["hash"], "requireCanonical": True}
    for address, runtime in runtimes.items():
        require(rpc(name, "eth_getCode", [address, pinned]) == runtime,
                "Installed runtime mismatch")
    return head, runtimes


def expected_reads(head, mode, account):
    vectors = json.loads((TESTS / "fixtures/basenames_namehash.json").read_text())["vectors"]
    nodes = {entry["name"]: entry["node"][2:] for entry in vectors}
    reverse = nodes[ACCOUNT[2:] + ".80014a34.reverse"]
    forward = nodes["fixture.basetest.eth"]
    pinned = {"blockHash": head["hash"], "requireCanonical": True}
    if mode.startswith("registrar"):
        calls = [(REGISTRAR, "4ec3bd23" + "0" * 24 + account[2:])]
    else:
        calls = [(REGISTRY, "0178b8bf" + reverse), (REVERSE, "691f3431" + reverse)]
    if mode != "registrar-absent":
        calls.extend([(REGISTRY, "0178b8bf" + forward),
                      (FORWARD, "f1cb7e06" + forward + "0" * 56 + "80014a34")])
    for address, data in calls:
        yield "eth_chainId", []
        yield "eth_call", [{"to": address, "data": "0x" + data}, pinned]
        yield "eth_getBlockByNumber", [head["number"], False]


def verify(name, executable, mode):
    head, runtimes = fixture(name)
    account = {"registrar-mismatch": MISMATCH, "registrar-absent": ABSENT}.get(mode, ACCOUNT)
    arguments = [executable, REGISTRY, account, head["number"], head["hash"]]
    if mode != "manual":
        arguments.append(mode)
    if mode.startswith("registrar"):
        arguments.append(REGISTRAR)
    reads = list(expected_reads(head, mode, account))
    with subprocess.Popen(arguments, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                          text=True, bufsize=1) as child:
        try:
            with selectors.DefaultSelector() as ready:
                ready.register(child.stdout, selectors.EVENT_READ)
                for identifier, (method, params) in enumerate(reads, 1):
                    require(ready.select(timeout=10), "SDK request timeout")
                    line = child.stdout.readline(4096)
                    require(line.endswith("\n"), "Missing or oversized request")
                    request = json.loads(line)
                    require(request == {"jsonrpc": "2.0", "id": str(identifier),
                                        "method": method, "params": params},
                            f"Unexpected SDK request at step {identifier}")
                    # The independent reference sequence, not child-controlled arguments,
                    # authorizes each read. No arbitrary methods or destinations are relayed.
                    result = rpc(name, method, params)
                    reply = {"jsonrpc": "2.0", "id": str(identifier), "result": result}
                    child.stdin.write(json.dumps(reply, separators=(",", ":")) + "\n")
                    child.stdin.flush()
            output, _ = child.communicate(timeout=10)
            require(child.returncode == 0 and not output,
                    f"SDK confirmation failed: exit {child.returncode}, extra output {output!r}")
        finally:
            if child.poll() is None:
                child.kill()
                child.communicate(timeout=5)
    pinned = {"blockHash": head["hash"], "requireCanonical": True}
    require(block(name, "latest")["hash"] == head["hash"], "Fixture head changed during reads")
    for address, runtime in runtimes.items():
        require(rpc(name, "eth_getCode", [address, pinned]) == runtime, "Fixture code changed")
    print(f"{mode}: {len(reads)} exact read requests; expected terminal outcome passed.")


def main():
    if len(sys.argv) not in (2, 3) or (len(sys.argv) == 3 and sys.argv[2] not in MODES):
        return 2
    mode = sys.argv[2] if len(sys.argv) == 3 else "manual"
    with_node("onchain-sdk-basenames-", lambda name: verify(name, sys.argv[1], mode),
              accounts=0, chain_id=84532, historical_siwe=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
