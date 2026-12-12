#!/usr/bin/env python3
"""Run ERC-721/1155 calldata and result-decoder tests against an isolated local EVM."""

from __future__ import annotations

import selectors
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "support"))
from isolated_evm import rpc, require, with_node


def dispatcher(selector: bytes, calldata_size: int, result: bytes) -> bytes:
    if len(selector) != 4 or not 0 <= calldata_size <= 65535 or len(result) > 255:
        raise ValueError("dispatcher fixture exceeds its bounded immediate operands")

    size_push = (
        b"\x60" + bytes([calldata_size])
        if calldata_size <= 255
        else b"\x61" + calldata_size.to_bytes(2, "big")
    )
    head = (
        b"\x60\x00\x35\x60\xe0\x1c\x63"
        + selector
        + b"\x14\x36"
        + size_push
        + b"\x14\x16"
    )
    revert = b"\x60\x00\x60\x00\xfd"
    destination = len(head) + 2 + 1 + len(revert)
    prefix = head + b"\x60" + bytes([destination]) + b"\x57" + revert
    require(len(prefix) == destination, "invalid EVM dispatcher destination")

    if not result:
        return prefix + b"\x5b\x60\x00\x60\x00\xf3"

    body_size = 12
    data_offset = destination + 1 + body_size
    body = (
        b"\x60"
        + bytes([len(result)])
        + b"\x60"
        + bytes([data_offset])
        + b"\x60\x00\x39\x60"
        + bytes([len(result)])
        + b"\x60\x00\xf3"
    )
    return prefix + b"\x5b" + body + result


def init_code(runtime: bytes) -> bytes:
    if len(runtime) > 255:
        raise ValueError("runtime fixture is too large for the bounded init-code builder")
    prefix = (
        b"\x60"
        + bytes([len(runtime)])
        + b"\x60\x0c\x60\x00\x39\x60"
        + bytes([len(runtime)])
        + b"\x60\x00\xf3"
    )
    require(len(prefix) == 12, "invalid deployment init-code prefix")
    return prefix + runtime


def deploy(name: str) -> str:
    accounts = rpc(name, "eth_accounts", [])
    require(isinstance(accounts, list) and bool(accounts), "Anvil did not expose a local account")
    selector = bytes.fromhex("70a08231")
    initial_result = bytes(31) + b"\x2a"
    runtime = dispatcher(selector, 36, initial_result)
    transaction_hash = rpc(
        name,
        "eth_sendTransaction",
        [
            {
                "from": accounts[0],
                "gas": "0x100000",
                "data": "0x" + init_code(runtime).hex(),
            }
        ],
    )
    require(isinstance(transaction_hash, str), "Anvil did not accept the local deployment")
    rpc(name, "evm_mine", [])
    receipt = rpc(name, "eth_getTransactionReceipt", [transaction_hash])
    require(isinstance(receipt, dict) and receipt.get("status") == "0x1",
            "local dispatcher contract deployment failed")
    address = receipt.get("contractAddress")
    require(isinstance(address, str) and len(address) == 42,
            "local dispatcher deployment returned no contract address")
    code = rpc(name, "eth_getCode", [address, "latest"])
    require(isinstance(code, str) and code != "0x", "deployed dispatcher has no runtime code")
    return address


def serve(name: str, executable: str) -> None:
    require(rpc(name, "eth_chainId", []) == "0x7a69", "unexpected local chain id")
    address = deploy(name)
    process = subprocess.Popen(
        [executable],
        stdin=subprocess.PIPE,
        stdout=subprocess.PIPE,
        text=True,
        bufsize=1,
    )
    require(process.stdin is not None and process.stdout is not None,
            "cannot open the test executable's stdio bridge")
    selector = selectors.DefaultSelector()
    selector.register(process.stdout, selectors.EVENT_READ)
    try:
        while True:
            events = selector.select(timeout=30)
            require(bool(events), "local EVM contract test timed out")
            line = process.stdout.readline()
            if line == "":
                break
            request = line.strip()
            parts = request.split(" ", 3)
            if request == "ADDRESS":
                response = address
            elif len(parts) == 4 and parts[0] == "SET":
                selector_bytes = bytes.fromhex(parts[1].removeprefix("0x"))
                calldata_size = int(parts[2], 10)
                result_bytes = bytes.fromhex(parts[3].removeprefix("0x"))
                runtime = dispatcher(selector_bytes, calldata_size, result_bytes)
                rpc(name, "anvil_setCode", [address, "0x" + runtime.hex()])
                response = "OK"
            elif len(parts) == 2 and parts[0] == "CALL":
                calldata = parts[1]
                response = rpc(
                    name,
                    "eth_call",
                    [{"to": address, "data": calldata}, "latest"],
                )
                require(isinstance(response, str) and response.startswith("0x"),
                        "eth_call returned a non-hex result")
            else:
                raise RuntimeError(f"invalid local EVM test request: {request!r}")
            process.stdin.write(response + "\n")
            process.stdin.flush()
        require(process.wait(timeout=10) == 0, "ERC-721/1155 EVM consumer failed")
    finally:
        selector.close()
        if process.poll() is None:
            process.kill()
            process.wait(timeout=5)
        process.stdin.close()


def main() -> int:
    if len(sys.argv) != 2:
        print("usage: run.py <consumer-executable>", file=sys.stderr)
        return 2
    try:
        with_node("onchain-sdk-contracts-", lambda name: serve(name, sys.argv[1]))
    except (RuntimeError, subprocess.SubprocessError, ValueError) as error:
        print(f"local EVM contract test failed: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
