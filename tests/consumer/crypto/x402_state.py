#!/usr/bin/env python3
"""Exercise only the fixed expired vector on the pinned isolated historical EVM."""

import hashlib
import json
import subprocess
import sys
from pathlib import Path

from x402_evm import CHAIN, DOMAIN, PAYER, RECIPIENT, TOKEN, word
from isolated_evm import block, require, rpc, with_node

sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "tools"))
from abi_codegen import selector

FIXTURE = Path(__file__).resolve().parents[2] / "fixtures" / "contracts" / "TestX402Authorization"
ADDRESS = "0x" + TOKEN.hex()


def check_node(name, executable):
    artifact = json.loads(FIXTURE.with_suffix(".json").read_text(encoding="utf-8"))
    runtime = artifact["deployedBytecode"]
    require(artifact["compiler"] == "solc 0.8.30+commit.73712a01" and
            artifact["evmVersion"] == "cancun" and
            artifact["sourceSha256"] == hashlib.sha256(FIXTURE.with_suffix(".sol").read_bytes()).hexdigest() and
            artifact["runtimeBytecodeSha256"] == hashlib.sha256(bytes.fromhex(runtime[2:])).hexdigest(),
            "Fixture provenance mismatch")
    require(rpc(name, "eth_chainId", []) == hex(CHAIN) and
            int(block(name, "latest")["timestamp"], 16) == 900,
            "Wrong historical isolated chain")
    require(rpc(name, "eth_getCode", [ADDRESS, "latest"]) == "0x", "Fixture address occupied")
    rpc(name, "anvil_setCode", [ADDRESS, runtime])
    require(rpc(name, "eth_getCode", [ADDRESS, "latest"]) == runtime, "Fixture code mismatch")
    accounts = rpc(name, "eth_accounts", [])
    require(len(accounts) == 2, "Missing disposable accounts")

    def calldata(method, *values):
        return "0x" + (selector(method) + b"".join(word(v) for v in values)).hex()

    def read(method, *values):
        return rpc(name, "eth_call", [{"to": ADDRESS, "data": calldata(method, *values)}, "latest"])

    def mine(timestamp):
        rpc(name, "evm_setNextBlockTimestamp", [timestamp])
        rpc(name, "evm_mine", [])
        result = block(name, "latest")
        require(int(result["timestamp"], 16) == timestamp, "Unexpected fixture time")
        return result

    def transact(timestamp, method, *values):
        rpc(name, "evm_setNextBlockTimestamp", [timestamp])
        tx = rpc(name, "eth_sendTransaction", [{
            "from": accounts[0], "to": ADDRESS, "gas": "0x100000",
            "data": calldata(method, *values)
        }])
        rpc(name, "evm_mine", [])
        receipt = rpc(name, "eth_getTransactionReceipt", [tx])
        header = block(name, receipt["blockNumber"])
        require(receipt["transactionHash"] == tx and receipt["blockHash"] == header["hash"] and
                int(header["timestamp"], 16) == timestamp, "Fixture receipt identity mismatch")
        return receipt, header

    def state(payer, recipient, used):
        require(int(read("balanceOf(address)", PAYER), 16) == payer and
                int(read("balanceOf(address)", RECIPIENT), 16) == recipient and
                int(read("authorizationState(address,bytes32)", PAYER, 1), 16) == used,
                "Unexpected token state")

    initialized, _ = transact(901, "initializeFixture()")
    require(initialized["status"] == "0x1", "Fixture initialization failed")
    state(20000, 0, 0)
    require(read("DOMAIN_SEPARATOR()") == "0x" + DOMAIN.hex(), "Independent domain mismatch")
    premature, _ = transact(970, "executeFixture(uint256,uint8)", 10000, 27)
    require(premature["status"] == "0x0" and not premature["logs"], "Early authorization accepted")
    wrong_amount, _ = transact(990, "executeFixture(uint256,uint8)", 9999, 27)
    require(wrong_amount["status"] == "0x0" and not wrong_amount["logs"], "Wrong amount accepted")
    wrong_parity, _ = transact(991, "executeFixture(uint256,uint8)", 10000, 28)
    require(wrong_parity["status"] == "0x0" and not wrong_parity["logs"], "Wrong parity accepted")
    state(20000, 0, 0)
    reviewed = mine(998)
    state(20000, 0, 0)
    require(read("DOMAIN_SEPARATOR()") == "0x" + DOMAIN.hex(), "Reviewed domain mismatch")
    subprocess.run([executable, str(int(reviewed["number"], 16)), reviewed["hash"],
                    "", "", "", "preflight"], check=True, timeout=15)
    snapshot = rpc(name, "evm_snapshot", [])

    def reconcile(receipt, header, scenario):
        subprocess.run([executable, str(int(reviewed["number"], 16)), reviewed["hash"],
                        json.dumps(receipt, separators=(",", ":")),
                        json.dumps(header, separators=(",", ":")),
                        receipt["transactionHash"], scenario], check=True, timeout=15)

    receipt, header = transact(1001, "executeFixture(uint256,uint8)", 10000, 27)
    require(receipt["status"] == "0x1" and len(receipt["logs"]) == 2, "Expected transfer and nonce logs")
    state(10000, 10000, 1)
    reconcile(receipt, header, "matched")
    replay, header = transact(1002, "executeFixture(uint256,uint8)", 10000, 27)
    require(replay["status"] == "0x0" and not replay["logs"], "Replay accepted")
    state(10000, 10000, 1)
    reconcile(replay, header, "reverted")
    require(rpc(name, "evm_revert", [snapshot]) is True, "Fixture snapshot restore failed")
    state(20000, 0, 0)
    expired, _ = transact(1060, "executeFixture(uint256,uint8)", 10000, 27)
    require(expired["status"] == "0x0" and not expired["logs"], "Expired unused authorization accepted")
    state(20000, 0, 0)
    print("Historical isolated token fixture: exact balances, nonce, actual receipts and replay rejection matched.")


def main():
    if len(sys.argv) != 2:
        return 2
    try:
        with_node("onchain-sdk-x402-state-", lambda name: check_node(name, sys.argv[1]),
                  chain_id=CHAIN, historical_x402=True)
    except (RuntimeError, subprocess.SubprocessError, ValueError) as error:
        print(f"Local x402 state fixture failed: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
