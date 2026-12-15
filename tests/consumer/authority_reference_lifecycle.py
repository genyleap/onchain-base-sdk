#!/usr/bin/env python3
"""Opt-in finite authority review on a network-disabled synthetic EVM."""
import copy
import hashlib
import json
import sys

from defi_reference_probe import ROOT, PERMIT2, addr, data, hexdata, keccak256, raw, sdk, word, words
from isolated_evm import require, rpc, with_node
from v4_native_reference_lifecycle import runtimes


def check_authority_trace(trace, transaction, receipt, expected_output):
    # Restricted direct-owner fixture profile, not a generic trace analyzer.
    require(isinstance(trace, dict) and trace.get("type") == "CALL",
            "Unexpected trace root")
    require(trace["from"].lower() == transaction["from"].lower() and
            trace["to"].lower() == transaction["to"].lower() and
            trace["input"] == transaction["input"],
            "Trace call identity mismatch")
    require(int(trace["value"], 16) == int(transaction["value"], 16) == 0 and
            int(trace["gasUsed"], 16) == int(receipt["gasUsed"], 16),
            "Trace value or gas mismatch")
    require(receipt["status"] == "0x1" and not trace.get("error") and
            not trace.get("revertReason") and trace.get("output", "0x") == expected_output,
            "Trace outcome mismatch")
    require(trace.get("calls", []) == [], "Unexpected nested authority call")


def trace_self_test():
    tx = {"from": "0x" + "11" * 20, "to": "0x" + "22" * 20,
          "input": "0x01020304", "value": "0x0"}
    receipt = {"gasUsed": "0x6000", "status": "0x1"}
    trace = {**tx, "type": "CALL", "gasUsed": "0x6000", "output": "0x"}
    check_authority_trace(trace, tx, receipt, "0x")
    for field, value in (
        ("type", "DELEGATECALL"), ("from", tx["to"]), ("to", tx["from"]),
        ("input", "0x"), ("value", "0x1"), ("gasUsed", "0x6001"),
        ("error", "execution reverted"), ("output", "0x01"),
        ("calls", [copy.deepcopy(trace)]),
    ):
        changed = {**trace, field: value}
        try:
            check_authority_trace(changed, tx, receipt, "0x")
        except RuntimeError:
            pass
        else:
            raise RuntimeError(f"Unexpected trace acceptance: {field}")
    print("Authority trace synthetic cases PASS 10/10", flush=True)


def lifecycle(executable, code=None):
    def execute(name):
        require(rpc(name, "eth_chainId", []) == "0x14a34", "Wrong isolated chain")
        owner, spender = rpc(name, "eth_accounts", [])
        operator_only = code is None
        if not operator_only:
            rpc(name, "anvil_setCode", [PERMIT2, code])
            require(rpc(name, "eth_getCode", [PERMIT2, "latest"]) == code, "Runtime mismatch")

        def header():
            return rpc(name, "eth_getBlockByNumber", ["latest", False])

        def send(destination, wire):
            require(rpc(name, "eth_chainId", []) == "0x14a34", "Isolation chain changed")
            tx = {"from": owner, "data": wire,
                  "gas": "0x500000" if destination is None else "0x40000"}
            if destination is not None:
                tx["to"] = destination
            rpc(name, "eth_call", [tx, "latest"])
            txid = rpc(name, "eth_sendTransaction", [tx])
            rpc(name, "evm_mine", [])
            receipt = rpc(name, "eth_getTransactionReceipt", [txid])
            require(receipt["status"] == "0x1", "Isolated execution failed")
            return receipt

        def deploy_fixture(filename):
            path = ROOT / "tests/fixtures/contracts" / filename
            fixture = json.loads(path.read_text(encoding="utf-8"))
            require(hashlib.sha256(raw(fixture["bytecode"])).hexdigest() ==
                    fixture["creationBytecodeSha256"] and
                    hashlib.sha256(path.with_suffix(".sol").read_bytes()).hexdigest() ==
                    fixture["sourceSha256"], "Token fixture integrity mismatch")
            contract = send(None, fixture["bytecode"])["contractAddress"]
            require(contract is not None and rpc(name, "eth_getCode", [contract, "latest"]) != "0x",
                    "Fixture deployment missing")
            return contract

        token = deploy_fixture("OpenZeppelinERC20Fixture.json")
        collection = deploy_fixture("OpenZeppelinERC721Fixture.json") if operator_only else None

        def call(destination, signature, arguments):
            return words(rpc(name, "eth_call", [{"to": destination,
                         "data": data(signature, arguments)}, "latest"]))

        def state():
            if operator_only:
                active = call(collection, "isApprovedForAll(address,address)",
                              addr(owner)+addr(spender))
                require(active in ([0], [1]), "Invalid NFT operator state")
                return {"operator": (*active, 0, 0)}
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

        def nft_state():
            if not operator_only:
                return None
            owner_id = int(owner, 16)
            holder = call(collection, "ownerOf(uint256)", word(1))
            approval = call(collection, "getApproved(uint256)", word(1))
            counts = tuple(call(collection, "balanceOf(address)", addr(account))[0]
                           for account in (owner, spender))
            require(holder == [owner_id] and approval == [0] and counts == (1, 0),
                    "Unexpected NFT owner, approval or count")
            return holder, approval, counts

        def native_balance():
            return int(rpc(name, "eth_getBalance", [owner, "latest"]), 16)

        def reviewed(label, kind, destination, wire, expected):
            anchor = header()
            before = state()
            old_balances = balances()
            old_nft = nft_state()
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
            # Trace only the transaction just created inside the existing
            # network-disabled fixture; never query a public tracing service.
            trace = rpc(name, "debug_traceTransaction",
                        [receipt["transactionHash"], {"tracer": "callTracer"}])
            check_authority_trace(trace, actual, receipt,
                                  hexdata(word(1)) if kind == "erc20" else "0x")
            after = state()
            desired = expected(mined) if callable(expected) else expected
            require(after[kind] == desired and
                    all(after[key] == value for key, value in before.items() if key != kind),
                    "Persistent authority mismatch")
            transfer = hexdata(keccak256(b"Transfer(address,address,uint256)"))
            require(balances() == old_balances and nft_state() == old_nft and
                    not any(log["topics"] and log["topics"][0] == transfer
                            for log in receipt["logs"]), "Unexpected asset movement")
            if kind == "operator":
                topic = hexdata(keccak256(b"ApprovalForAll(address,address,bool)"))
                require(len(receipt["logs"]) == 1, "Unexpected operator event count")
                event = receipt["logs"][0]
                require(event["address"].lower() == collection.lower() and
                        event["topics"] == [topic, hexdata(addr(owner)), hexdata(addr(spender))] and
                        words(event["data"]) == [desired[0]], "Operator event mismatch")
            result = sdk(executable, "authority-review", destination, owner, token, spender,
                         anchor["hash"], int(anchor["number"], 16), int(anchor["timestamp"], 16),
                         nonce, gas_limit, priority, max_fee, gas, price, native_before,
                         gas_limit * max_fee, wire, kind, *before[kind], *desired, *after[kind])
            expected_result = ("FORBIDDEN_AUTHORITY" if kind == "operator" and desired[0]
                               else f"{gas * price} {gas_limit * max_fee}")
            require(result == expected_result, "SDK authority/fee result mismatch")
            require(header()["hash"] == mined["hash"], "Post-execution anchor changed")
            print(label, "gas", gas, "trace/obligation PASS", result, flush=True)

        require(all(value == (0, 0, 0) for value in state().values()), "Nonempty authority")
        if operator_only:
            # The synthetic grant is a negative review case and fixture setup
            # for revocation; no transfer or delegated execution occurs.
            for label, active in (("NFT blanket grant rejected", 1),
                                  ("NFT operator revocation", 0),
                                  ("NFT inactive revocation", 0)):
                reviewed(label, "operator", collection,
                         data("setApprovalForAll(address,bool)", addr(spender)+word(active)),
                         (active, 0, 0))
            print("Isolated NFT operator obligations PASS 3/3", flush=True)
            return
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
    require(len(sys.argv) == 3 and sys.argv[1] in ("--isolated", "--operator-only"),
            "Explicit opt-in required: --isolated or --operator-only executable")
    trace_self_test()
    lifecycle(sys.argv[2], runtimes()[PERMIT2] if sys.argv[1] == "--isolated" else None)
