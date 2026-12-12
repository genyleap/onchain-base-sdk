"""Opt-in integration: own a disposable network-disabled Anvil and forward SDK reads."""

import json
import os
import selectors
import subprocess
import sys
import time
import uuid

IMAGE = ("ghcr.io/foundry-rs/foundry@sha256:"
         "8347b728d5d393dac1c018691b36f506d23b9dcd78341d40ea0fcb11c3a19cdd")
ENDPOINT = "http://127.0.0.1:8545"
CONTRACT = "0x0000000000000000000000000000000000001234"
READ_METHODS = {"eth_chainId", "eth_getBlockByHash", "eth_getLogs", "eth_getBlockByNumber"}
LIMIT = 4 * 1024 * 1024


def command(*args):
    return subprocess.run(args, check=True, capture_output=True, text=True, timeout=10).stdout


def rpc(name, method, params):
    return json.loads(command("docker", "exec", name, "cast", "rpc", "--no-proxy",
                              "--rpc-timeout", "5", "--rpc-url", ENDPOINT,
                              "--raw", method, json.dumps(params, separators=(",", ":"))))


def require(condition, message):
    if not condition:
        raise RuntimeError(message)


def block(name, number):
    return rpc(name, "eth_getBlockByNumber", [number, False])


def emit(name, sender, data):
    tx = rpc(name, "eth_sendTransaction", [{"from": sender, "to": CONTRACT,
                                            "gas": "0x10000", "data": data}])
    rpc(name, "evm_mine", [])
    receipt = rpc(name, "eth_getTransactionReceipt", [tx])
    require(receipt["status"] == "0x1" and len(receipt["logs"]) == 1,
            "Expected actual EVM log from successful transaction")
    require(receipt["logs"][0]["address"].lower() == CONTRACT, "Wrong log emitter")
    return receipt


def serve(name, executable):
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
    # Test-only LOG0 with empty memory payload; no Solidity/compiler dependency.
    rpc(name, "anvil_setCode", [CONTRACT, "0x60006000a000"])
    rpc(name, "evm_mine", [])
    anchor = block(name, "latest")
    snapshot = rpc(name, "evm_snapshot", [])
    accounts = rpc(name, "eth_accounts", [])
    original = emit(name, accounts[0], "0x01")
    require(original["blockNumber"] == "0x2", "Unexpected first event height")
    dropped = False
    drop_next = False
    replaced = False
    count = 0
    with subprocess.Popen([executable], stdin=subprocess.PIPE, stdout=subprocess.PIPE) as child:
        try:
            with selectors.DefaultSelector() as selector:
                selector.register(child.stdout, selectors.EVENT_READ)
                buffer = bytearray()
                deadline = time.monotonic() + 90
                while True:
                    left = deadline - time.monotonic()
                    if left <= 0 or not selector.select(left):
                        raise TimeoutError("SDK fixture deadline")
                    data = os.read(child.stdout.fileno(), 65536)
                    if not data:
                        require(not buffer, "Truncated fixture request")
                        break
                    buffer.extend(data)
                    require(len(buffer) <= LIMIT, "Oversized fixture request")
                    while b"\n" in buffer:
                        line, _, tail = buffer.partition(b"\n")
                        buffer = bytearray(tail)
                        text = line.decode("utf-8")
                        if text == "ANCHOR":
                            answer = anchor["hash"]
                        elif text == "ORIGINAL":
                            answer = original["blockHash"]
                        elif text == "DROP":
                            require(not dropped and not drop_next, "Unexpected repeated drop")
                            drop_next = True
                            answer = "OK"
                        elif text == "REPLACE":
                            require(dropped and not replaced, "Unexpected replacement")
                            require(rpc(name, "evm_revert", [snapshot]) is True, "Revert failed")
                            require(rpc(name, "eth_getTransactionReceipt",
                                        [original["transactionHash"]]) is None,
                                    "Old receipt survived revert")
                            rpc(name, "evm_increaseTime", [60])
                            replacement = emit(name, accounts[0], "0x02")
                            require(replacement["blockNumber"] == original["blockNumber"]
                                    and replacement["blockHash"] != original["blockHash"],
                                    "Replacement branch must differ at same height")
                            answer = replacement["blockHash"]
                            replaced = True
                        else:
                            request = json.loads(text)
                            require(request["jsonrpc"] == "2.0" and
                                    request["method"] in READ_METHODS and
                                    isinstance(request["id"], str) and
                                    isinstance(request["params"], list),
                                    "Unexpected SDK request")
                            result = rpc(name, request["method"], request["params"])
                            count += 1
                            if drop_next:
                                require(request["method"] == "eth_chainId", "Wrong drop stage")
                                answer = "DISCONNECTED"
                                drop_next = False
                                dropped = True
                            else:
                                answer = json.dumps({"jsonrpc": "2.0", "id": request["id"],
                                                     "result": result}, separators=(",", ":"))
                        payload = (answer + "\n").encode()
                        require(len(payload) <= LIMIT, "Oversized RPC response")
                        child.stdin.write(payload)
                        child.stdin.flush()
            require(child.wait(timeout=5) == 0, "SDK fixture failed")
            require(dropped and replaced and count == 17, "Incomplete real RPC sequence")
            print(f"isolated EVM: {count} real RPC reads, one dropped reply, one replacement")
        finally:
            if child.poll() is None:
                child.kill()
                child.wait(timeout=5)


def main():
    name = "onchain-sdk-events-" + uuid.uuid4().hex[:12]
    command("docker", "run", "-d", "--rm", "--name", name, "--pull", "never",
            "--network", "none", "--read-only", "--cap-drop", "ALL",
            "--security-opt", "no-new-privileges", "--user", "65534:65534",
            "--tmpfs", "/tmp:rw,nosuid,nodev,noexec,size=64m", "--memory", "512m",
            "--cpus", "1", "--pids-limit", "128", "--entrypoint", "anvil", IMAGE,
            "--host", "127.0.0.1", "--port", "8545", "--chain-id", "31337",
            "--accounts", "2", "--no-mining", "--silent")
    try:
        info = json.loads(command("docker", "inspect", name))[0]
        require(info["HostConfig"]["NetworkMode"] == "none" and
                info["HostConfig"]["ReadonlyRootfs"] and
                not info["NetworkSettings"]["Ports"] and
                info["Config"]["User"] == "65534:65534", "Isolation mismatch")
        serve(name, sys.argv[1])
    finally:
        command("docker", "stop", name)


if __name__ == "__main__":
    main()
