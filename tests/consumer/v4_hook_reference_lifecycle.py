#!/usr/bin/env python3
"""Opt-in V4 static-fee swap/liquidity hook reference execution, isolated only."""
import hashlib
import json
import sys

from defi_reference_probe import (
    ROOT, V4_MANAGER, V4_POSITIONS, V4_ROUTER, STATE_VIEW, PERMIT2, ZERO,
    addr, data, decoded, hexdata, keccak256, raw, sdk, word, words,
)
from isolated_evm import require, rpc, with_node
from v4_native_reference_lifecycle import runtimes

SWAP_HOOK = "0x0000000000000000000000000000000000000080"
LIQUIDITY_HOOK = "0x0000000000000000000000000000000000000a00"


def dynamic(payload):
    return word(len(payload)) + payload + bytes((-len(payload)) % 32)


def seed_mint(key, owner, token0, token1, stamp):
    # Independent reference PositionManager MINT_POSITION/SETTLE_PAIR
    # encoding, for the beforeSwap-only pool outside the reviewed liquidity
    # profile. Actual reviewed liquidity operations use SDK calldata.
    mint = (key + word((1 << 256)-10) + word(10) + word(100000)
            + word(100) + word(100) + addr(owner) + word(384) + word(0))
    pair = addr(token0) + addr(token1)
    params = word(2)+word(64)+word(64+len(dynamic(mint)))+dynamic(mint)+dynamic(pair)
    plan = word(64)+word(128)+dynamic(bytes([2, 13]))+params
    return data("modifyLiquidities(bytes,uint256)", word(64)+word(stamp+60)+dynamic(plan))


def lifecycle(executable, observed):
    def execute(name):
        owner, _ = rpc(name, "eth_accounts", [])

        def install(address, code):
            rpc(name, "anvil_setCode", [address, code])
            require(rpc(name, "eth_getCode", [address, "latest"]) == code, "Runtime mismatch")

        for address, code in observed.items():
            install(address, code)
        path = ROOT / "tests/fixtures/contracts/V4ReviewHookFixture.json"
        hook = json.loads(path.read_text(encoding="utf-8"))
        code = hook["deployedBytecode"]
        require(hashlib.sha256(raw(code)).hexdigest() == hook["runtimeSha256"] and
                hashlib.sha256(path.with_suffix(".sol").read_bytes()).hexdigest() ==
                hook["sourceSha256"], "Hook fixture integrity mismatch")
        hook_hash = hexdata(keccak256(raw(code)))
        for address in (SWAP_HOOK, LIQUIDITY_HOOK):
            install(address, code)

        def call(to, signature, arguments=b""):
            return rpc(name, "eth_call", [{"to": to, "data": data(signature, arguments)}, "latest"])

        def send(to, wire, label):
            require(rpc(name, "eth_chainId", []) == "0x14a34", "Wrong isolated chain")
            tx = {"from": owner, "data": wire, "gas": "0x500000"}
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

        path = ROOT / "tests/fixtures/contracts/OpenZeppelinERC20Fixture.json"
        fixture = json.loads(path.read_text(encoding="utf-8"))
        require(hashlib.sha256(raw(fixture["bytecode"])).hexdigest() ==
                fixture["creationBytecodeSha256"] and
                hashlib.sha256(path.with_suffix(".sol").read_bytes()).hexdigest() ==
                fixture["sourceSha256"], "Token fixture integrity mismatch")
        token0, token1 = sorted(send(None, fixture["bytecode"], "fixture")["contractAddress"]
                                for _ in range(2))

        def header():
            return rpc(name, "eth_getBlockByNumber", ["latest", False])

        def balance(token):
            return words(call(token, "balanceOf(address)", addr(owner)))[0]

        for token in (token0, token1):
            send(token, data("approve(address,uint256)", addr(PERMIT2)+word(900)), "token approval")
            for spender in (V4_POSITIONS, V4_ROUTER):
                stamp = int(header()["timestamp"], 16)
                wire = sdk(executable, "approve", PERMIT2, spender, token, 500, stamp)
                require(wire == data("approve(address,address,uint160,uint48)",
                        addr(token)+addr(spender)+word(500)+word(stamp+600)), "Approval ABI")
                send(PERMIT2, wire, "Permit2 approval")

        def pool_key(address):
            return addr(token0)+addr(token1)+word(500)+word(10)+addr(address)

        for address in (SWAP_HOOK, LIQUIDITY_HOOK):
            send(V4_MANAGER, data("initialize((address,address,uint24,int24,address),uint160)",
                                 pool_key(address)+word(1 << 96)), "initialize hook pool")

        send(V4_POSITIONS, seed_mint(pool_key(SWAP_HOOK), owner, token0, token1,
                                   int(header()["timestamp"], 16)), "independent seed mint")

        def count(address, name):
            return words(call(address, name+"Count()"))[0]

        def liquidity(token_id):
            wire = sdk(executable, "v4-liquidity", V4_POSITIONS, token_id)
            result = rpc(name, "eth_call", [{"to": V4_POSITIONS, "data": wire}, "latest"])
            values = words(result)
            decoded(executable, "liquidity", result, values)
            return values[0]

        def reviewed(mode, address, token_id=1):
            before = header()
            key = pool_key(address)
            pool_id = hexdata(keccak256(key))
            slot = call(STATE_VIEW, "getSlot0(bytes32)", raw(pool_id))
            require(keccak256(raw(rpc(name, "eth_getCode", [address, "latest"]))).hex() ==
                    hook_hash[2:], "Observed hook hash changed")
            position, units = "0x", 0
            destination = V4_ROUTER if mode == "hook-swap" else V4_POSITIONS
            if mode not in ("hook-swap", "hook-mint"):
                require(raw(call(V4_POSITIONS, "ownerOf(uint256)", word(token_id))) ==
                        addr(owner), "Position owner mismatch")
                position = call(V4_POSITIONS, "getPoolAndPositionInfo(uint256)", word(token_id))
                require(raw(position)[:160] == key, "Position pool mismatch")
                units = liquidity(token_id)
            require(header()["hash"] == before["hash"], "Observation block changed")
            wire = sdk(executable, mode, destination, V4_MANAGER, token0, token1, owner,
                       address, pool_id, hook_hash, before["hash"],
                       int(before["number"], 16), int(before["timestamp"], 16),
                       slot, hexdata(key), position, units, token_id)
            if mode == "hook-swap":
                return send(destination, wire, mode)

            mint = mode == "hook-mint"
            expected_liquidity = {"hook-mint": 100000, "hook-increase": 110000,
                                  "hook-decrease": 100000, "hook-collect": 100000}[mode]
            maximum_debit = {"hook-mint": 100, "hook-increase": 20,
                             "hook-decrease": 0, "hook-collect": 0}[mode]
            minimum_credit = 1 if mode == "hook-decrease" else 0
            def nft_state():
                result = raw(call(V4_POSITIONS, "ownerOf(uint256)", word(token_id)))
                approval = raw(call(V4_POSITIONS, "getApproved(uint256)", word(token_id)))
                require(len(result) == len(approval) == 32 and
                        result[:12] == approval[:12] == bytes(12), "NFT state shape")
                return hexdata(result[12:]), hexdata(approval[12:])

            old_state = (ZERO, ZERO) if mint else nft_state()
            old_count = words(call(V4_POSITIONS, "balanceOf(address)", addr(owner)))[0]
            if mint:
                require(words(call(V4_POSITIONS, "nextTokenId()")) == [token_id],
                        "Unexpected next NFT identity")
            tokens = (token0, token1)
            balances = [balance(token) for token in tokens]
            nonce = int(rpc(name, "eth_getTransactionCount", [owner, "latest"]), 16)
            native_before = int(rpc(name, "eth_getBalance", [owner, "latest"]), 16)
            require(header()["hash"] == before["hash"], "Pre-execution anchor changed")
            receipt = send(destination, wire, mode)
            actual = rpc(name, "eth_getTransactionByHash", [receipt["transactionHash"]])
            mined = rpc(name, "eth_getBlockByNumber", [receipt["blockNumber"], False])
            require(mined["parentHash"] == before["hash"] and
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
                    native_before - int(rpc(name, "eth_getBalance", [owner, "latest"]), 16) ==
                    gas * price, "Native fee mismatch")
            new_state = nft_state()
            new_liquidity = liquidity(token_id)
            require(new_state == (owner.lower(), ZERO) and
                    words(call(V4_POSITIONS, "balanceOf(address)", addr(owner))) ==
                    [old_count + int(mint)], "NFT ownership/approval mismatch")

            transfer = hexdata(keccak256(b"Transfer(address,address,uint256)"))
            owner_word = hexdata(addr(owner))
            gross = {token.lower(): [0, 0] for token in tokens}
            nft_transfers = []
            for entry in receipt["logs"]:
                topics = entry["topics"]
                if not topics or topics[0] != transfer:
                    continue
                emitter = entry["address"].lower()
                if emitter == V4_POSITIONS.lower():
                    require(len(topics) == 4 and entry["data"] == "0x", "NFT event shape")
                    nft_transfers.append(topics[1:])
                    continue
                require(len(topics) == 3 and len(raw(entry["data"])) == 32, "ERC20 event shape")
                if owner_word not in topics[1:]:
                    continue
                require(emitter in gross, "Unreviewed owner asset")
                amount = words(entry["data"])[0]
                if topics[1] == owner_word:
                    gross[emitter][0] += amount
                if topics[2] == owner_word:
                    gross[emitter][1] += amount
            require(nft_transfers == ([[hexdata(addr(ZERO)), owner_word,
                                       hexdata(word(token_id))]] if mint else []),
                    "Unexpected NFT transition")
            fields = []
            for token, previous in zip(tokens, balances):
                debit, credit = gross[token.lower()]
                require(debit <= maximum_debit and credit >= minimum_credit and
                        balance(token) == previous + credit - debit, "Gross effect mismatch")
                fields.extend((token, maximum_debit, minimum_credit, debit, credit))
            result = sdk(executable, "position-review", destination, owner, before["hash"],
                         int(before["number"], 16), int(before["timestamp"], 16), nonce,
                         gas_limit, priority, max_fee, gas, price, native_before,
                         gas_limit * max_fee, wire, token_id, *old_state, *new_state,
                         units, new_liquidity, expected_liquidity, *fields)
            require(result == f"{gas * price} {gas_limit * max_fee}", "SDK fee composition")
            require(header()["hash"] == mined["hash"], "Post-execution anchor changed")
            print(mode, "NFT/liquidity obligation and gas PASS", result, flush=True)
            return receipt

        before = [balance(token0), balance(token1)]
        reviewed("hook-swap", SWAP_HOOK)
        after = [balance(token0), balance(token1)]
        require(before[0]-after[0] == 10 and after[1]-before[1] == 8 and
                count(SWAP_HOOK, "swap") == 1, "Hook swap effect/callback mismatch")
        print("beforeSwap callback verified; debit 10 credit 8", flush=True)

        reviewed("hook-mint", LIQUIDITY_HOOK)
        require(liquidity(1) == 100000 and count(LIQUIDITY_HOOK, "add") == 1,
                "Hook mint mismatch")
        reviewed("hook-increase", LIQUIDITY_HOOK)
        require(liquidity(1) == 110000 and count(LIQUIDITY_HOOK, "add") == 2,
                "Hook increase mismatch")
        reviewed("hook-decrease", LIQUIDITY_HOOK)
        require(liquidity(1) == 100000 and count(LIQUIDITY_HOOK, "remove") == 1,
                "Hook decrease mismatch")
        reviewed("hook-collect", LIQUIDITY_HOOK)
        require(liquidity(1) == 100000 and count(LIQUIDITY_HOOK, "remove") == 2 and
                count(LIQUIDITY_HOOK, "swap") == 0, "Hook collect mismatch")
        print("Isolated V4 static beforeSwap and beforeAdd/beforeRemove lifecycle PASS",
              flush=True)

    with_node("onchain-v4-hooks-", execute, accounts=2, chain_id=84532)


if __name__ == "__main__":
    require(len(sys.argv) == 3 and sys.argv[1] == "--isolated",
            "Explicit opt-in required: --isolated executable")
    lifecycle(sys.argv[2], runtimes())
