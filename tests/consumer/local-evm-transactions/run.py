"""Opt-in SDK lifecycle test; all writes target the owned disposable Anvil."""

import json
import os
from pathlib import Path
import re
import selectors
import subprocess
import sys
import tempfile
import time

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "support"))
from isolated_evm import block, command, require, rpc, with_node

SENDER = "0x7e5f4552091a69125d5dfcb7b8c2659029395bdf"
READS = {"eth_chainId", "eth_getBlockByNumber", "eth_call",
         "eth_getTransactionReceipt", "eth_getTransactionCount"}
LIMIT = 4 * 1024 * 1024


def sync_directory(path):
    fd = os.open(path, os.O_RDONLY | os.O_DIRECTORY)
    try:
        os.fsync(fd)
    finally:
        os.close(fd)


def serve(name, executable, mode):
    for attempt in range(20):
        try:
            if rpc(name, "eth_chainId", []) == "0x7a69":
                break
        except (subprocess.SubprocessError, ValueError):
            if attempt == 19:
                raise
            time.sleep(0.1)
    else:
        raise RuntimeError("Unexpected chain")
    # The well-known scalar-one identity is exclusively a public test fixture.
    # Fund it only inside this freshly created network-none node.
    rpc(name, "anvil_setBalance", [SENDER, "0x56bc75e2d63100000"])
    rpc(name, "evm_mine", [])
    require(rpc(name, "eth_getTransactionCount", [SENDER, "latest"]) == "0x0",
            "Unexpected initial nonce")
    snapshot = rpc(name, "evm_snapshot", [])
    signed = False
    submitted = None
    mined = False
    reverted = False
    counts = {}
    with tempfile.TemporaryDirectory(prefix="onchain-local-tx-") as directory:
        journal = Path(directory) / "journal"
        journal.mkdir(mode=0o700)
        sync_directory(journal)
        sync_directory(directory)
        with subprocess.Popen([executable, str(journal), mode],
                              stdin=subprocess.PIPE, stdout=subprocess.PIPE) as child:
            try:
                with selectors.DefaultSelector() as selector:
                    selector.register(child.stdout, selectors.EVENT_READ)
                    buffer = bytearray()
                    deadline = time.monotonic() + 100
                    while True:
                        remaining = deadline - time.monotonic()
                        if remaining <= 0 or not selector.select(remaining):
                            raise TimeoutError("SDK fixture deadline")
                        data = os.read(child.stdout.fileno(), 65536)
                        if not data:
                            require(not buffer, "Truncated SDK request")
                            break
                        buffer.extend(data)
                        require(len(buffer) <= LIMIT, "Oversized request")
                        while b"\n" in buffer:
                            line, _, tail = buffer.partition(b"\n")
                            buffer = bytearray(tail)
                            text = line.decode("utf-8")
                            if text.startswith("SIGN "):
                                digest = text[5:]
                                require(not signed and re.fullmatch(r"0x[0-9a-f]{64}", digest),
                                        "Unexpected signing request")
                                answer = command("docker", "exec", name, "cast", "wallet", "sign",
                                                 "--no-hash", "--private-key", format(1, "064x"),
                                                 digest).strip()
                                require(re.fullmatch(r"0x[0-9a-f]{130}", answer),
                                        "Invalid signature format")
                                signed = True
                            elif text == "MINE":
                                require(submitted and not mined, "Unexpected mine")
                                rpc(name, "evm_mine", [])
                                receipt = rpc(name, "eth_getTransactionReceipt", [submitted])
                                require(receipt["status"] == "0x1" and
                                        receipt["from"].lower() == SENDER and
                                        receipt["type"] == "0x2" and
                                        receipt["transactionHash"] == submitted,
                                        "Wrong actual receipt")
                                mined = True
                                answer = submitted
                            elif text == "REORG":
                                require(mined and not reverted, "Unexpected reorg")
                                require(rpc(name, "evm_revert", [snapshot]) is True,
                                        "Snapshot revert failed")
                                require(rpc(name, "eth_getTransactionReceipt", [submitted]) is None
                                        and rpc(name, "eth_getTransactionCount",
                                                [SENDER, "latest"]) == "0x0",
                                        "Revert did not remove inclusion")
                                rpc(name, "evm_increaseTime", [60])
                                rpc(name, "evm_mine", [])
                                reverted = True
                                answer = "OK"
                            else:
                                request = json.loads(text)
                                method = request["method"]
                                params = request["params"]
                                require(request["jsonrpc"] == "2.0" and
                                        isinstance(request["id"], str) and isinstance(params, list),
                                        "Unexpected request envelope")
                                counts[method] = counts.get(method, 0) + 1
                                if method == "eth_sendRawTransaction":
                                    require(signed and submitted is None and len(params) == 1 and
                                            isinstance(params[0], str) and
                                            re.fullmatch(r"0x02[0-9a-f]+", params[0]),
                                            "Unauthorized or duplicate fixture submission")
                                    records = list(journal.iterdir())
                                    require(len(records) == 1 and records[0].is_file() and
                                            records[0].stat().st_size == 129,
                                            "Journal reservation absent before actual submission")
                                    submitted = rpc(name, method, params)
                                    result = submitted
                                else:
                                    require(method in READS, "Unexpected SDK RPC method")
                                    result = rpc(name, method, params)
                                if method == "eth_sendRawTransaction" and mode == "unknown":
                                    answer = "DISCONNECTED"
                                else:
                                    answer = json.dumps({"jsonrpc": "2.0", "id": request["id"],
                                                         "result": result}, separators=(",", ":"))
                            payload = (answer + "\n").encode()
                            require(len(payload) <= LIMIT, "Oversized response")
                            child.stdin.write(payload)
                            child.stdin.flush()
                require(child.wait(timeout=5) == 0, "SDK lifecycle fixture failed")
                require(signed and submitted and mined and reverted and
                        counts.get("eth_sendRawTransaction") == 1 and
                        counts.get("eth_call") == 1 and
                        counts.get("eth_getTransactionReceipt") == 2 and
                        counts.get("eth_getTransactionCount") == 2,
                        "Incomplete lifecycle or duplicate dispatch")
                print(f"local transaction {mode}: {sum(counts.values())} SDK RPCs, one actual send")
            finally:
                if child.poll() is None:
                    child.kill()
                    child.wait(timeout=5)


def main():
    executable, mode = sys.argv[1:]
    require(mode in {"acknowledged", "unknown"}, "Unknown mode")
    with_node("onchain-sdk-tx-", lambda name: serve(name, executable, mode))


if __name__ == "__main__":
    main()
