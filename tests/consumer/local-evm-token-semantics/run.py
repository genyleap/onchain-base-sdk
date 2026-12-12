#!/usr/bin/env python3
"""Run installed ERC-20/721/1155 modules against real test-token contracts on isolated Anvil."""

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
    "OpenZeppelinERC20Fixture": {
        function_selector("approve(address,uint256)"): "Approval",
        function_selector("transfer(address,uint256)"): "Transfer",
        function_selector("transferFrom(address,address,uint256)"): "Transfer",
    },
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


def expected_event_payload(contract_name: str, sender: str, calldata: str):
    raw = bytes.fromhex(calldata[2:])
    token_kind = (
        "TestERC721" if contract_name == "OpenZeppelinERC721Fixture"
        else "TestERC1155" if contract_name == "OpenZeppelinERC1155Fixture"
        else contract_name
    )
    event_name = EVENTS_BY_FUNCTION.get(token_kind, {}).get(raw[:4])
    if event_name is None:
        return None
    arguments = raw[4:]

    def word_at(index: int) -> bytes:
        start = index * 32
        value = arguments[start:start + 32]
        require(len(value) == 32, "truncated token transaction arguments")
        return value

    def uint_word(value: int) -> bytes:
        return value.to_bytes(32, "big")

    def dynamic_array(offset: int) -> list[bytes]:
        require(offset + 32 <= len(arguments), "invalid dynamic-array offset")
        count = int.from_bytes(arguments[offset:offset + 32], "big")
        end = offset + 32 + count * 32
        require(end <= len(arguments), "truncated dynamic array")
        return [
            arguments[offset + 32 + index * 32:offset + 64 + index * 32]
            for index in range(count)
        ]

    topic0 = bytes.fromhex(event_topic(contract_name, event_name)[2:])
    sender_word = bytes(12) + bytes.fromhex(sender[2:])
    if token_kind == "OpenZeppelinERC20Fixture":
        if raw[:4] == function_selector("transferFrom(address,address,uint256)"):
            topics = [topic0, word_at(0), word_at(1)]
            data = word_at(2)
        else:
            topics = [topic0, sender_word, word_at(0)]
            data = word_at(1)
    elif token_kind == "TestERC721":
        if event_name == "Approval":
            topics = [topic0, sender_word, word_at(0), word_at(1)]
            data = b""
        elif event_name == "ApprovalForAll":
            topics = [topic0, sender_word, word_at(0)]
            data = word_at(1)
        else:
            topics = [topic0, word_at(0), word_at(1), word_at(2)]
            data = b""
    elif event_name == "ApprovalForAll":
        topics = [topic0, sender_word, word_at(0)]
        data = word_at(1)
    elif event_name == "TransferSingle":
        topics = [topic0, sender_word, word_at(0), word_at(1)]
        data = word_at(2) + word_at(3)
    else:
        topics = [topic0, sender_word, word_at(0), word_at(1)]
        ids = dynamic_array(int.from_bytes(word_at(2), "big"))
        amounts = dynamic_array(int.from_bytes(word_at(3), "big"))
        require(len(ids) == len(amounts), "batch event input arrays have different lengths")
        ids_tail = uint_word(len(ids)) + b"".join(ids)
        amounts_tail = uint_word(len(amounts)) + b"".join(amounts)
        data = uint_word(64) + uint_word(64 + len(ids_tail)) + ids_tail + amounts_tail
    return event_name, topics, data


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
    if contract_name.startswith("OpenZeppelin"):
        require(
            artifact.get("openzeppelinVersion") == "5.2.0" and
            artifact.get("openzeppelinSourcesSha256") ==
            "ef3e63e6d36a9551c347dd5d54fe32393d4916dcfc209a7db36616abe25efb4b",
            f"unexpected OpenZeppelin provenance metadata for {contract_name}",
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


def serve(name: str, executable: str, profile: str) -> None:
    require(rpc(name, "eth_chainId", []) == "0x7a69", "unexpected local chain id")
    accounts = rpc(name, "eth_accounts", [])
    require(isinstance(accounts, list) and len(accounts) >= 3,
            "Anvil did not expose three local accounts")
    token721_name = "OpenZeppelinERC721Fixture" if profile == "openzeppelin" else "TestERC721"
    token1155_name = "OpenZeppelinERC1155Fixture" if profile == "openzeppelin" else "TestERC1155"
    token20 = deploy(name, accounts[0], load_bytecode("OpenZeppelinERC20Fixture"))
    token721 = deploy(name, accounts[0], load_bytecode(token721_name))
    token1155 = deploy(name, accounts[0], load_bytecode(token1155_name))
    receiver = deploy(name, accounts[0], load_bytecode("AcceptingTokenReceiver"))
    rejecting_receiver = deploy(name, accounts[0], load_bytecode("RejectingTokenReceiver"))
    token_contracts = {
        token20.lower(): "OpenZeppelinERC20Fixture",
        token721.lower(): token721_name,
        token1155.lower(): token1155_name,
    }

    process = subprocess.Popen(
        [executable, profile],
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
            if request == "TOKEN20":
                response = token20
            elif request == "TOKEN721":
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
                        expected_event = expected_event_payload(contract_name, sender, calldata)
                        if expected_event:
                            event_name, expected_topics, expected_data = expected_event
                            matching = [
                                log for log in receipt.get("logs", [])
                                if log.get("address", "").lower() == destination.lower()
                            ]
                            require(
                                len(matching) == 1,
                                f"{contract_name} did not emit exactly one {event_name} log",
                            )
                            actual_topics = [
                                bytes.fromhex(topic[2:]) for topic in matching[0].get("topics", [])
                            ]
                            actual_data = bytes.fromhex(matching[0].get("data", "0x")[2:])
                            require(
                                actual_topics == expected_topics,
                                f"{contract_name} {event_name} indexed topics do not match calldata",
                            )
                            require(
                                actual_data == expected_data,
                                f"{contract_name} {event_name} data does not match calldata",
                            )
                    response = "OK"
            else:
                raise RuntimeError(f"invalid local token test request: {request!r}")
            process.stdin.write(response + "\n")
            process.stdin.flush()
        require(process.wait(timeout=10) == 0, "ERC-20/721/1155 token semantics consumer failed")
    finally:
        selector.close()
        if process.poll() is None:
            process.kill()
            process.wait(timeout=5)
        process.stdin.close()


def main() -> int:
    if len(sys.argv) != 3 or sys.argv[2] not in {"minimal", "openzeppelin"}:
        print("usage: run.py <consumer-executable> <minimal|openzeppelin>", file=sys.stderr)
        return 2
    try:
        with_node(
            "onchain-sdk-token-semantics-",
            lambda name: serve(name, sys.argv[1], sys.argv[2]),
            accounts=3,
        )
    except (RuntimeError, subprocess.SubprocessError, ValueError) as error:
        print(f"local ERC token semantics test failed: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
