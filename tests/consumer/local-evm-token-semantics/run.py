#!/usr/bin/env python3
"""Run installed ERC-721/1155 modules against real test-token contracts on isolated Anvil."""

from __future__ import annotations

import hashlib
import json
import selectors
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "support"))
from isolated_evm import rpc, require, with_node

sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "tools"))
from abi_codegen import keccak256, selector as function_selector


FIXTURES = Path(__file__).resolve().parents[2] / "fixtures" / "contracts"
EVENTS_BY_FUNCTION = {
    "TestERC721": {
        function_selector("approve(address,uint256)"): "Approval",
        function_selector("setApprovalForAll(address,bool)"): "ApprovalForAll",
        function_selector("transferFrom(address,address,uint256)"): "Transfer",
        function_selector("safeTransferFrom(address,address,uint256)"): "Transfer",
        function_selector("safeTransferFrom(address,address,uint256,bytes)"): "Transfer",
    },
    "TestERC1155": {
        function_selector("setApprovalForAll(address,bool)"): "ApprovalForAll",
        function_selector("safeTransferFrom(address,address,uint256,uint256,bytes)"): "TransferSingle",
        function_selector("safeBatchTransferFrom(address,address,uint256[],uint256[],bytes)"): "TransferBatch",
    },
}


def event_topic(contract_name: str, event_name: str) -> str:
    artifact = json.loads((FIXTURES / f"{contract_name}.json").read_text(encoding="utf-8"))
    event = next(
        entry for entry in artifact["abi"]
        if entry.get("type") == "event" and entry.get("name") == event_name
    )
    signature = f"{event_name}({','.join(param['type'] for param in event['inputs'])})"
    return "0x" + keccak256(signature.encode("ascii")).hex()


def deploy(name: str, account: str, bytecode: str) -> str:
    require(bytecode.startswith("0x") and len(bytecode) > 2, f"{name} bytecode is missing")
    transaction_hash = rpc(
        name,
        "eth_sendTransaction",
        [{"from": account, "gas": "0x1000000", "data": bytecode}],
    )
    require(isinstance(transaction_hash, str), f"{name} deployment was not accepted")
    rpc(name, "evm_mine", [])
    receipt = rpc(name, "eth_getTransactionReceipt", [transaction_hash])
    require(
        isinstance(receipt, dict) and receipt.get("status") == "0x1",
        f"{name} deployment reverted",
    )
    address = receipt.get("contractAddress")
    require(isinstance(address, str) and len(address) == 42, f"{name} has no contract address")
    code = rpc(name, "eth_getCode", [address, "latest"])
    require(isinstance(code, str) and code != "0x", f"{name} deployed no runtime code")
    return address


def load_bytecode(contract_name: str) -> str:
    path = FIXTURES / f"{contract_name}.json"
    artifact = json.loads(path.read_text(encoding="utf-8"))
    require(artifact.get("contractName") == contract_name, f"wrong artifact: {path}")
    require(artifact.get("compiler") == "solc 0.8.30+commit.73712a01",
            f"unexpected compiler for {contract_name}")
    source = (FIXTURES / f"{contract_name}.sol").read_bytes()
    require(
        artifact.get("sourceSha256") == hashlib.sha256(source).hexdigest(),
        f"compiled artifact does not match {contract_name}.sol",
    )
    require(
        artifact.get("optimizer") == {"enabled": True, "runs": 200} and
        artifact.get("evmVersion") == "cancun",
        f"unexpected compiler settings for {contract_name}",
    )
    bytecode = artifact.get("bytecode")
    require(
        isinstance(bytecode, str) and bytecode.startswith("0x") and
        len(bytecode) > 2 and len(bytecode) % 2 == 0,
        f"invalid creation bytecode for {contract_name}",
    )
    runtime = artifact.get("deployedBytecode")
    require(
        isinstance(runtime, str) and runtime.startswith("0x") and
        len(runtime) > 2 and len(runtime) % 2 == 0,
        f"invalid runtime bytecode for {contract_name}",
    )
    require(
        artifact.get("creationBytecodeSha256") ==
        hashlib.sha256(bytes.fromhex(bytecode[2:])).hexdigest() and
        artifact.get("runtimeBytecodeSha256") ==
        hashlib.sha256(bytes.fromhex(runtime[2:])).hexdigest(),
        f"bytecode checksum mismatch for {contract_name}",
    )
    return bytecode


def serve(name: str, executable: str) -> None:
    require(rpc(name, "eth_chainId", []) == "0x7a69", "unexpected local chain id")
    accounts = rpc(name, "eth_accounts", [])
    require(isinstance(accounts, list) and len(accounts) >= 3,
            "Anvil did not expose three local accounts")
    token721 = deploy(name, accounts[0], load_bytecode("TestERC721"))
    token1155 = deploy(name, accounts[0], load_bytecode("TestERC1155"))
    receiver = deploy(name, accounts[0], load_bytecode("AcceptingTokenReceiver"))
    rejecting_receiver = deploy(name, accounts[0], load_bytecode("RejectingTokenReceiver"))
    token_contracts = {token721.lower(): "TestERC721", token1155.lower(): "TestERC1155"}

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
            require(bool(events), "local ERC token semantics test timed out")
            line = process.stdout.readline()
            if line == "":
                break
            request = line.strip()
            parts = request.split(" ", 3)
            if request == "TOKEN721":
                response = token721
            elif request == "TOKEN1155":
                response = token1155
            elif request == "RECEIVER":
                response = receiver
            elif request == "REJECTING_RECEIVER":
                response = rejecting_receiver
            elif request in {"ACCOUNT0", "ACCOUNT1", "ACCOUNT2"}:
                response = accounts[int(request[-1])]
            elif len(parts) == 4 and parts[0] == "CALL":
                _, sender, destination, calldata = parts
                response = rpc(
                    name,
                    "eth_call",
                    [{"from": sender, "to": destination, "data": calldata}, "latest"],
                )
                require(isinstance(response, str) and response.startswith("0x"),
                        "eth_call returned a non-hex result")
            elif len(parts) == 4 and parts[0] in {"SEND", "REVERT"}:
                operation, sender, destination, calldata = parts
                transaction_hash = rpc(
                    name,
                    "eth_sendTransaction",
                    [{
                        "from": sender,
                        "to": destination,
                        "data": calldata,
                        "gas": "0x1000000",
                    }],
                )
                rpc(name, "evm_mine", [])
                receipt = rpc(name, "eth_getTransactionReceipt", [transaction_hash])
                require(isinstance(receipt, dict), "token transaction has no receipt")
                status = receipt.get("status")
                if operation == "REVERT":
                    require(status in {"0x0", "0x1"}, "invalid transaction receipt status")
                    if status == "0x0":
                        require(not receipt.get("logs"), "reverted token transaction emitted logs")
                        response = "REVERT"
                    else:
                        response = "OK"
                else:
                    require(status == "0x1", "prepared token transaction reverted")
                    contract_name = token_contracts.get(destination.lower())
                    if contract_name:
                        selector_bytes = bytes.fromhex(calldata[2:10])
                        event_name = EVENTS_BY_FUNCTION.get(contract_name, {}).get(selector_bytes)
                        if event_name:
                            expected_topic = event_topic(contract_name, event_name)
                            matching = [
                                log for log in receipt.get("logs", [])
                                if log.get("topics") and
                                log["topics"][0].lower() == expected_topic.lower()
                            ]
                            require(
                                len(matching) == 1,
                                f"{contract_name} did not emit exactly one {event_name} event",
                            )
                    response = "OK"
            else:
                raise RuntimeError(f"invalid local token test request: {request!r}")
            process.stdin.write(response + "\n")
            process.stdin.flush()
        require(process.wait(timeout=10) == 0, "ERC-721/1155 token semantics consumer failed")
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
        with_node("onchain-sdk-token-semantics-", lambda name: serve(name, sys.argv[1]), accounts=3)
    except (RuntimeError, subprocess.SubprocessError, ValueError) as error:
        print(f"local ERC token semantics test failed: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
