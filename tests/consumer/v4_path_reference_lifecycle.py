#!/usr/bin/env python3
"""Opt-in isolated V4 dynamic-fee and two-to-four-hop reference qualification."""
import hashlib
import json
import sys

from defi_reference_probe import (
    ROOT, V4_MANAGER, V4_POSITIONS, V4_ROUTER, STATE_VIEW, PERMIT2, ZERO,
    addr, data, hexdata, keccak256, raw, sdk, word, words,
)
from isolated_evm import require, rpc, with_node
from v4_native_reference_lifecycle import runtimes
from v4_hook_reference_lifecycle import seed_mint

HOOK = "0x0000000000000000000000000000000000000080"
ZERO_HASH = "0x" + "00"*32
DYNAMIC_FEE = 0x800000


def lifecycle(executable, observed, hop_count):
    require(hop_count in (2, 3, 4), "Invalid fixture hop count")
    def execute(name):
        require(rpc(name, "eth_chainId", []) == "0x14a34", "Wrong isolated chain")
        owner, _ = rpc(name, "eth_accounts", [])

        def install(address, code):
            rpc(name, "anvil_setCode", [address, code])
            require(rpc(name, "eth_getCode", [address, "latest"]) == code, "Runtime mismatch")

        for address, code in observed.items():
            install(address, code)
        path = ROOT / "tests/fixtures/contracts/V4DynamicReviewHookFixture.json"
        fixture = json.loads(path.read_text(encoding="utf-8"))
        hook_code = fixture["deployedBytecode"]
        require(hashlib.sha256(raw(hook_code)).hexdigest() == fixture["runtimeSha256"] and
                hashlib.sha256(path.with_suffix(".sol").read_bytes()).hexdigest() ==
                fixture["sourceSha256"], "Hook fixture integrity mismatch")
        install(HOOK, hook_code)
        hook_hash = hexdata(keccak256(raw(hook_code)))

        def call(to, signature, arguments=b""):
            return rpc(name, "eth_call", [{"to": to, "data": data(signature, arguments)}, "latest"])

        def send(to, wire, label, value=0):
            require(rpc(name, "eth_chainId", []) == "0x14a34", "Wrong isolated chain")
            tx = {"from": owner, "data": wire, "gas": "0x500000", "value": hex(value)}
            if to is not None:
                tx["to"] = to
            try:
                rpc(name, "eth_call", [tx, "latest"])
                txid = rpc(name, "eth_sendTransaction", [tx])
            except Exception as error:
                raise RuntimeError(f"{label}: {getattr(error, 'stderr', '')}") from error
            rpc(name, "evm_mine", [])
            receipt = rpc(name, "eth_getTransactionReceipt", [txid])
            require(receipt["status"] == "0x1", f"{label} reverted")
            print(label, "gas", int(receipt["gasUsed"], 16), flush=True)
            return receipt

        def header():
            return rpc(name, "eth_getBlockByNumber", ["latest", False])

        def stamp():
            return int(header()["timestamp"], 16)

        def eth(address):
            return int(rpc(name, "eth_getBalance", [address, "latest"]), 16)

        path = ROOT / "tests/fixtures/contracts/OpenZeppelinERC20Fixture.json"
        fixture = json.loads(path.read_text(encoding="utf-8"))
        require(hashlib.sha256(raw(fixture["bytecode"])).hexdigest() ==
                fixture["creationBytecodeSha256"] and
                hashlib.sha256(path.with_suffix(".sol").read_bytes()).hexdigest() ==
                fixture["sourceSha256"], "Token fixture integrity mismatch")
        tokens = sorted(send(None, fixture["bytecode"], "fixture")["contractAddress"]
                        for _ in range(hop_count + 1))
        token0, token1, token2 = tokens[:3]

        def balance(token, account=owner):
            return words(call(token, "balanceOf(address)", addr(account)))[0]

        for token in tokens:
            send(token, data("approve(address,uint256)", addr(PERMIT2)+word(900)), "token approval")
            for spender in (V4_POSITIONS, V4_ROUTER):
                now = stamp()
                wire = sdk(executable, "approve", PERMIT2, spender, token, 500, now)
                require(wire == data("approve(address,address,uint160,uint48)",
                        addr(token)+addr(spender)+word(500)+word(now+600)), "Approval ABI")
                send(PERMIT2, wire, "Permit2 approval")

        def key(first, second, fee, hook):
            return addr(first)+addr(second)+word(fee)+word(10)+addr(hook)

        dynamic = key(token0, token1, DYNAMIC_FEE, HOOK)
        static = [key(first, second, 500, ZERO)
                  for first, second in zip(tokens[1:], tokens[2:])]
        native = key(ZERO, token1, 500, ZERO)
        for pool in (dynamic, *static, native):
            send(V4_MANAGER, data("initialize((address,address,uint24,int24,address),uint160)",
                                 pool+word(1 << 96)), "initialize pool")
        send(HOOK, data("configure((address,address,uint24,int24,address))", dynamic),
             "configure cached fee")
        send(V4_POSITIONS, seed_mint(dynamic, owner, token0, token1, stamp()),
             "independent dynamic seed mint")
        for first, second in zip(tokens[1:], tokens[2:]):
            send(V4_POSITIONS, sdk(executable, "v4-mint", V4_POSITIONS, first, second,
                                    owner, stamp()), "static seed mint")
        value, wire = sdk(executable, "native-mint", V4_POSITIONS, ZERO, token1, owner,
                          stamp()).splitlines()
        require(int(value) == 100 and eth(V4_POSITIONS) == 0, "Native seed budget")
        send(V4_POSITIONS, wire, "native seed mint", int(value))
        require(eth(V4_POSITIONS) == 0, "Native seed refund")

        ids = {pool: hexdata(keccak256(pool)) for pool in (dynamic, *static, native)}

        def slot(pool):
            return call(STATE_VIEW, "getSlot0(bytes32)", raw(ids[pool]))

        def swap_count():
            return words(call(HOOK, "swapCount()"))[0]

        def prepare(mode, first, pool0):
            block = header()
            route = [pool0, *static]
            slots = [slot(pool) for pool in route]
            require(header()["hash"] == block["hash"], "Observation block changed")
            require(keccak256(raw(rpc(name, "eth_getCode", [HOOK, "latest"]))).hex() ==
                    hook_hash[2:], "Hook code changed")
            return sdk(executable, mode, V4_ROUTER, V4_MANAGER, owner,
                       first, token1, token2, HOOK, hook_hash, block["hash"],
                       int(block["number"], 16), int(block["timestamp"], 16),
                       slots[0], slots[1], hexdata(pool0), ids[pool0],
                       hexdata(static[0]), ids[static[0]],
                       *(field for index in range(2, hop_count)
                         for field in (tokens[index + 1], slots[index],
                                       hexdata(route[index]), ids[route[index]])))

        def fees(receipt):
            topic = hexdata(keccak256(b"Swap(bytes32,address,int128,int128,uint160,uint128,int24,uint24)"))
            result = {}
            for entry in receipt["logs"]:
                if entry["address"].lower() == V4_MANAGER.lower() and entry["topics"][0] == topic:
                    fields = words(entry["data"])
                    require(len(fields) == 6 and len(entry["topics"]) == 3, "Swap event shape")
                    require(entry["topics"][1] not in result, "Unexpected repeated pool")
                    result[entry["topics"][1]] = fields[-1]
            return result

        require(words(slot(dynamic))[-1] == 300, "Cached fee is not 300")
        modes = ("dynamic-path-in", "dynamic-path-out")
        if hop_count == 2:
            modes = ("dynamic-single-in", "dynamic-single-out", *modes)
        for mode in modes:
            output = tokens[-1] if "path" in mode else token1
            before = [balance(token) for token in tokens]
            count = swap_count()
            wire = prepare(mode, token0, dynamic)
            receipt = send(V4_ROUTER, wire, mode)
            after = [balance(token) for token in tokens]
            paid = before[0]-after[0]
            credit = balance(output)-before[tokens.index(output)]
            require((paid == 10 and credit >= 1) if mode.endswith("-in")
                    else (0 < paid <= 20 and credit == 5), "Dynamic swap effects")
            if "path" in mode:
                require(before[1:-1] == after[1:-1], "Intermediate owner balance changed")
            expected_fees = {ids[dynamic]: 500}
            if "path" in mode:
                expected_fees.update({ids[pool]: 500 for pool in static})
            require(fees(receipt) == expected_fees and swap_count() == count+1 and
                    words(slot(dynamic))[-1] == 300, "Dynamic fee/callback evidence")
            print(mode, "debit", paid, "credit", credit,
                  "cached fee 300, actual fee 500", flush=True)

        for mode in ("native-path-in", "native-path-out"):
            require(eth(V4_ROUTER) == 0, "Funding domain not empty")
            count = swap_count()
            before_owner, before_pool = eth(owner), eth(V4_MANAGER)
            before = [balance(token) for token in tokens]
            value, wire = prepare(mode, ZERO, native).splitlines()
            cap = 10 if mode.endswith("-in") else 20
            require(int(value) == cap, "Native path value mismatch")
            receipt = send(V4_ROUTER, wire, mode, cap)
            paid = before_owner-eth(owner)-int(receipt["gasUsed"], 16)*int(receipt["effectiveGasPrice"], 16)
            credit = balance(tokens[-1])-before[-1]
            require((paid == 10 and credit >= 1) if mode.endswith("-in")
                    else (0 < paid < cap and credit == 5), "Native path effects")
            require(eth(V4_MANAGER)-before_pool == paid and eth(V4_ROUTER) == 0 and
                    [balance(token) for token in tokens[:-1]] == before[:-1] and
                    fees(receipt) == {ids[pool]: 500 for pool in (native, *static)} and
                    swap_count() == count, "Native path settlement")
            print(mode, "debit", paid, "refund", cap-paid, "credit", credit, flush=True)
        print(f"Isolated V4 mixed and native {hop_count}-hop lifecycle PASS", flush=True)

    with_node("onchain-v4-paths-", execute, accounts=2, chain_id=84532)


if __name__ == "__main__":
    require(len(sys.argv) == 3 and sys.argv[1] == "--isolated",
            "Explicit opt-in required: --isolated executable")
    observed = runtimes()
    for hop_count in (2, 3, 4):
        lifecycle(sys.argv[2], observed, hop_count)
