#!/usr/bin/env python3
"""Opt-in finite authority review on a network-disabled synthetic EVM."""
import hashlib
import json
import sys

from defi_reference_probe import ROOT, PERMIT2, addr, data, hexdata, keccak256, raw, sdk, word, words
from isolated_evm import require, rpc, with_node
from v4_native_reference_lifecycle import runtimes


def lifecycle(executable, code):
    def execute(name):
        require(rpc(name, "eth_chainId", []) == "0x14a34", "Wrong isolated chain")
        owner, spender = rpc(name, "eth_accounts", [])
        rpc(name, "anvil_setCode", [PERMIT2, code])
        require(rpc(name, "eth_getCode", [PERMIT2, "latest"]) == code, "Runtime mismatch")

        def header():
            return rpc(name, "eth_getBlockByNumber", ["latest", False])

        def send(destination, wire):
            require(rpc(name, "eth_chainId", []) == "0x14a34", "Isolation chain changed")
            tx = {"from": owner, "data": wire,
                  "gas": "0x100000" if destination is None else "0x40000"}
            if destination is not None:
                tx["to"] = destination
            rpc(name, "eth_call", [tx, "latest"])
            txid = rpc(name, "eth_sendTransaction", [tx])
            rpc(name, "evm_mine", [])
            receipt = rpc(name, "eth_getTransactionReceipt", [txid])
            require(receipt["status"] == "0x1", "Isolated execution failed")
            return receipt

        fixture_path = ROOT / "tests/fixtures/contracts/OpenZeppelinERC20Fixture.json"
        fixture = json.loads(fixture_path.read_text(encoding="utf-8"))
        require(hashlib.sha256(raw(fixture["bytecode"])).hexdigest() ==
                fixture["creationBytecodeSha256"] and
                hashlib.sha256(fixture_path.with_suffix(".sol").read_bytes()).hexdigest() ==
                fixture["sourceSha256"], "Token fixture integrity mismatch")
        token = send(None, fixture["bytecode"])["contractAddress"]

        def call(destination, signature, arguments):
            return words(rpc(name, "eth_call", [{"to": destination,
                         "data": data(signature, arguments)}, "latest"]))

        def state():
            erc20 = call(token, "allowance(address,address)", addr(owner)+addr(spender))
            permit = call(PERMIT2, "allowance(address,address,address)",
                          addr(owner)+addr(token)+addr(spender))
            bitmap = call(PERMIT2, "nonceBitmap(address,uint256)", addr(owner)+word(1))
            require(len(erc20) == len(bitmap) == 1 and len(permit) == 3, "State shape")
            return {"erc20": (*erc20, 0, 0), "permit": tuple(permit),
                    "bitmap": (*bitmap, 0, 0)}

        def balances():
            return tuple(call(token, "balanceOf(address)", addr(account))[0]
                         for account in (owner, spender))

        def native_balance():
            return int(rpc(name, "eth_getBalance", [owner, "latest"]), 16)

        def reviewed(label, kind, destination, wire, expected):
            anchor = header()
            before = state()
            old_balances = balances()
            nonce = int(rpc(name, "eth_getTransactionCount", [owner, "latest"]), 16)
            native_before = native_balance()
            require(header()["hash"] == anchor["hash"], "Pre-execution anchor changed")
            receipt = send(destination, wire)
            actual = rpc(name, "eth_getTransactionByHash", [receipt["transactionHash"]])
            mined = rpc(name, "eth_getBlockByNumber", [receipt["blockNumber"], False])
            require(mined["parentHash"] == anchor["hash"] and
                    mined["hash"] == receipt["blockHash"] == actual["blockHash"] and
                    actual["hash"] == receipt["transactionHash"] and
                    actual["from"].lower() == owner.lower() and
                    actual["to"].lower() == destination.lower() and actual["input"] == wire and
                    int(actual["nonce"], 16) == nonce and int(actual["value"], 16) == 0 and
                    actual["type"] == "0x2" and not actual["accessList"],
                    "Transaction identity mismatch")
            gas, price = int(receipt["gasUsed"], 16), int(receipt["effectiveGasPrice"], 16)
            gas_limit = int(actual["gas"], 16)
            priority = int(actual["maxPriorityFeePerGas"], 16)
            max_fee = int(actual["maxFeePerGas"], 16)
            require(0 < gas <= gas_limit and
                    price == min(max_fee, int(mined["baseFeePerGas"], 16) + priority) and
                    native_before - native_balance() == gas * price, "Native fee mismatch")
            after = state()
            desired = expected(mined) if callable(expected) else expected
            require(after[kind] == desired and
                    all(after[key] == value for key, value in before.items() if key != kind),
                    "Persistent authority mismatch")
            transfer = hexdata(keccak256(b"Transfer(address,address,uint256)"))
            require(balances() == old_balances and
                    not any(log["topics"] and log["topics"][0] == transfer
                            for log in receipt["logs"]), "Unexpected asset movement")
            result = sdk(executable, "authority-review", destination, owner, token, spender,
                         anchor["hash"], int(anchor["number"], 16), int(anchor["timestamp"], 16),
                         nonce, gas_limit, priority, max_fee, gas, price, native_before,
                         gas_limit * max_fee, wire, kind, *before[kind], *desired, *after[kind])
            require(result == f"{gas * price} {gas_limit * max_fee}", "SDK fee composition")
            require(header()["hash"] == mined["hash"], "Post-execution anchor changed")
            print(label, "gas", gas, "obligation PASS", result, flush=True)

        require(all(value == (0, 0, 0) for value in state().values()), "Nonempty authority")
        reviewed("ERC20 finite approval", "erc20", token,
                 data("approve(address,uint256)", addr(spender)+word(100)), (100, 0, 0))
        reviewed("ERC20 revocation", "erc20", token,
                 data("approve(address,uint256)", addr(spender)+word(0)), (0, 0, 0))

        now = int(header()["timestamp"], 16)
        wire = sdk(executable, "approve", PERMIT2, spender, token, 100, now)
        require(wire == data("approve(address,address,uint160,uint48)",
                            addr(token)+addr(spender)+word(100)+word(now+600)), "Approval ABI")
        reviewed("Permit2 finite approval", "permit", PERMIT2, wire, (100, now+600, 0))
        wire = sdk(executable, "invalidate", PERMIT2, spender, token)
        require(wire == data("invalidateNonces(address,address,uint48)",
                            addr(token)+addr(spender)+word(7)), "Nonce ABI")
        reviewed("Permit2 sequential nonce", "permit", PERMIT2, wire, (100, now+600, 7))
        wire = sdk(executable, "revoke", PERMIT2, spender, token)
        require(wire == data("approve(address,address,uint160,uint48)",
                            addr(token)+addr(spender)+word(0)+word(0)), "Revocation ABI")
        reviewed("Permit2 revocation", "permit", PERMIT2, wire,
                 lambda mined: (0, int(mined["timestamp"], 16), 7))
        wire = sdk(executable, "invalidate-bit", PERMIT2, 511)
        require(wire == data("invalidateUnorderedNonces(uint256,uint256)",
                            word(1)+word(1 << 255)), "Bitmap ABI")
        reviewed("Permit2 unordered nonce", "bitmap", PERMIT2, wire, (1 << 255, 0, 0))
        print("Isolated finite authority obligations PASS 6/6", flush=True)

    with_node("onchain-authority-reference-", execute, accounts=2, chain_id=84532)


if __name__ == "__main__":
    require(len(sys.argv) == 3 and sys.argv[1] == "--isolated",
            "Explicit opt-in required: --isolated executable")
    lifecycle(sys.argv[2], runtimes()[PERMIT2])
