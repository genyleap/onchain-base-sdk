#!/usr/bin/env python3
"""Opt-in V3 position obligations on an isolated synthetic reference chain."""
import hashlib
import json
import sys
from math import isqrt

from defi_reference_probe import (
    ROOT, CHAIN, V3_FACTORY, V3_POSITIONS, ZERO, addr, data, decoded,
    hexdata, keccak256, public, raw, sdk, word, words,
)
from deployment_provenance import ADDITIONAL_UNISWAP_RUNTIMES
from isolated_evm import require, rpc, with_node


def runtime_records():
    require(public("eth_chainId", []) == hex(CHAIN), "Wrong public chain")
    block = public("eth_getBlockByNumber", ["finalized", False])
    anchor = {"blockHash": block["hash"], "requireCanonical": True}
    records = {}
    for address in (V3_FACTORY, V3_POSITIONS):
        code = public("eth_getCode", [address, anchor])
        require(keccak256(raw(code)).hex() == ADDITIONAL_UNISWAP_RUNTIMES[address],
                "Pinned V3 runtime mismatch")
        records[address] = code
    print("Pinned V3 runtime identities PASS", block["number"], block["hash"], flush=True)
    return records


def expected_liquidity(amount):
    # The fixture has price exactly 1, ticks -10/+10, equal token amounts.
    # Independently evaluate the rational square-root endpoints, rounded up
    # to Q96 integers, then the two liquidity capacity bounds.
    q = 1 << 96
    def endpoint(numerator, denominator):
        scaled = q*q*numerator
        floor = isqrt(scaled // denominator)
        return floor + int(floor*floor*denominator != scaled)
    low = endpoint(10000**10, 10001**10)
    high = endpoint(10001**10, 10000**10)
    return min(amount * (q*high//q) // (high-q), amount*q//(q-low))


def lifecycle(executable, records):
    def execute(name):
        owner, _ = rpc(name, "eth_accounts", [])
        owner = owner.lower()
        for address, code in records.items():
            rpc(name, "anvil_setCode", [address, code])
            require(rpc(name, "eth_getCode", [address, "latest"]) == code, "Runtime mismatch")

        def read(contract, signature, arguments=b""):
            return rpc(name, "eth_call", [{"to": contract,
                       "data": data(signature, arguments)}, "latest"])

        def scalar(contract, signature, arguments=b""):
            result = words(read(contract, signature, arguments))
            require(len(result) == 1, "Scalar shape")
            return result[0]

        def header():
            return rpc(name, "eth_getBlockByNumber", ["latest", False])

        def send(destination, wire, gas="0x500000"):
            require(rpc(name, "eth_chainId", []) == "0x14a34", "Wrong isolated chain")
            tx = {"from": owner, "data": wire, "gas": gas}
            if destination is not None:
                tx["to"] = destination
            rpc(name, "eth_call", [tx, "latest"])
            txid = rpc(name, "eth_sendTransaction", [tx])
            rpc(name, "evm_mine", [])
            receipt = rpc(name, "eth_getTransactionReceipt", [txid])
            require(receipt["status"] == "0x1", "Fixture execution failed")
            return receipt

        path = ROOT / "tests/fixtures/contracts/OpenZeppelinERC20Fixture.json"
        fixture = json.loads(path.read_text(encoding="utf-8"))
        require(hashlib.sha256(raw(fixture["bytecode"])).hexdigest() ==
                fixture["creationBytecodeSha256"] and
                hashlib.sha256(path.with_suffix(".sol").read_bytes()).hexdigest() ==
                fixture["sourceSha256"], "Fixture provenance")
        tokens = sorted(send(None, fixture["bytecode"])["contractAddress"].lower()
                        for _ in range(2))
        token0, token1 = tokens
        require(token0 != token1, "Duplicate token")
        def balance(token):
            return scalar(token, "balanceOf(address)", addr(owner))

        # Existing V3 synthetic constructor fixture, not deployed state.
        fee_slot = hexdata(keccak256(word(500)+word(4)))
        rpc(name, "anvil_setStorageAt", [V3_FACTORY, fee_slot, hexdata(word(10))])
        require(scalar(V3_FACTORY, "feeAmountTickSpacing(uint24)", word(500)) == 10,
                "Fixture fee tier mismatch")
        key = addr(token0)+addr(token1)+word(500)
        send(V3_FACTORY, data("createPool(address,address,uint24)", key), "0x1000000")
        pool_word = raw(read(V3_FACTORY, "getPool(address,address,uint24)", key))
        require(len(pool_word) == 32 and pool_word[:12] == bytes(12), "Pool address shape")
        pool = hexdata(pool_word[12:])
        require(pool != ZERO, "Missing fixture pool")
        send(pool, data("initialize(uint160)", word(1 << 96)))
        for token in tokens:
            require(balance(token) == 1000, "Unexpected initial fixture supply")
            send(token, data("approve(address,uint256)", addr(V3_POSITIONS)+word(400)))

        # Runtime-only manager has zero initial nextTokenId; seed ID 0
        # locally, then review the SDK's fixed position ID 1.
        send(V3_POSITIONS, sdk(executable, "v3-mint", V3_POSITIONS, *tokens,
                              owner, int(header()["timestamp"], 16)))
        require(raw(read(V3_POSITIONS, "ownerOf(uint256)", word(0))) == addr(owner),
                "Seed position identity")
        transfer = hexdata(keccak256(b"Transfer(address,address,uint256)"))
        owner_word = hexdata(addr(owner))

        def nft():
            results = [raw(read(V3_POSITIONS, signature, word(1)))
                       for signature in ("ownerOf(uint256)", "getApproved(uint256)")]
            require(all(len(item) == 32 and item[:12] == bytes(12) for item in results),
                    "NFT address word shape")
            return tuple(hexdata(item[12:]) for item in results)

        def position():
            wire = sdk(executable, "v3-position", V3_POSITIONS, 1)
            require(wire == data("positions(uint256)", word(1)), "Position read ABI")
            result = rpc(name, "eth_call", [{"to": V3_POSITIONS, "data": wire}, "latest"])
            values = words(result)
            require(len(values) == 12 and values[2:7] ==
                    [int(token0, 16), int(token1, 16), 500, (1 << 256)-10, 10],
                    "Position identity mismatch")
            decoded(executable, "position", result, [*tokens, 500, -10, 10, values[7]])
            return values[7]

        def review(mode, expected, maximum_debit, minimum_credit):
            mint = mode == "v3-mint"
            old = (ZERO, ZERO) if mint else nft()
            old_liquidity = 0 if mint else position()
            old_count = scalar(V3_POSITIONS, "balanceOf(address)", addr(owner))
            before = [balance(token) for token in tokens]
            anchor = header()
            nonce = int(rpc(name, "eth_getTransactionCount", [owner, "latest"]), 16)
            native = int(rpc(name, "eth_getBalance", [owner, "latest"]), 16)
            wire = sdk(executable, mode, V3_POSITIONS, *tokens, owner,
                       int(anchor["timestamp"], 16))
            require(header()["hash"] == anchor["hash"], "Pre-execution anchor changed")
            receipt = send(V3_POSITIONS, wire)
            tx = rpc(name, "eth_getTransactionByHash", [receipt["transactionHash"]])
            block = rpc(name, "eth_getBlockByNumber", [receipt["blockNumber"], False])
            require(block["parentHash"] == anchor["hash"] and
                    block["hash"] == tx["blockHash"] == receipt["blockHash"] and
                    tx["hash"] == receipt["transactionHash"] and
                    tx["from"].lower() == owner and tx["to"].lower() == V3_POSITIONS and
                    tx["input"] == wire and int(tx["nonce"], 16) == nonce and
                    tx["type"] == "0x2" and not tx["accessList"] and int(tx["value"], 16) == 0,
                    "Transaction correlation mismatch")
            gas, price = int(receipt["gasUsed"], 16), int(receipt["effectiveGasPrice"], 16)
            limit, priority, maximum = (int(tx[key], 16) for key in
                                       ("gas", "maxPriorityFeePerGas", "maxFeePerGas"))
            require(0 < gas <= limit and price == min(maximum, int(block["baseFeePerGas"], 16)+priority)
                    and native-int(rpc(name, "eth_getBalance", [owner, "latest"]), 16) == gas*price,
                    "Local fee mismatch")
            new = nft()
            units = position()
            require(new == (owner, ZERO) and units == expected and
                    scalar(V3_POSITIONS, "balanceOf(address)", addr(owner)) == old_count+int(mint),
                    "Position obligation mismatch")
            gross = {token: [0, 0] for token in tokens}
            nft_events = []
            for log in receipt["logs"]:
                topics = log["topics"]
                if not topics or topics[0] != transfer:
                    continue
                emitter = log["address"].lower()
                if emitter == V3_POSITIONS:
                    require(len(topics) == 4 and log["data"] == "0x", "NFT event shape")
                    nft_events.append(topics[1:])
                    continue
                require(len(topics) == 3 and len(raw(log["data"])) == 32, "ERC20 event shape")
                if owner_word in topics[1:]:
                    require(emitter in gross, "Unexpected owner asset")
                    amount = words(log["data"])[0]
                    gross[emitter][0] += amount * int(topics[1] == owner_word)
                    gross[emitter][1] += amount * int(topics[2] == owner_word)
            require(nft_events == ([[hexdata(addr(ZERO)), owner_word, hexdata(word(1))]]
                                    if mint else []), "Unexpected NFT transition")
            fields = []
            for token, previous in zip(tokens, before):
                debit, credit = gross[token]
                require(debit <= maximum_debit and credit >= minimum_credit and
                        balance(token) == previous+credit-debit, "Asset effect mismatch")
                fields.extend((token, maximum_debit, minimum_credit, debit, credit))
            result = sdk(executable, "position-review", V3_POSITIONS, owner, anchor["hash"],
                         int(anchor["number"], 16), int(anchor["timestamp"], 16), nonce,
                         limit, priority, maximum, gas, price, native, limit*maximum,
                         wire, 1, *old, *new, old_liquidity, units, expected, *fields)
            require(result == f"{gas*price} {limit*maximum}" and header()["hash"] == block["hash"],
                    "SDK obligation or anchor mismatch")
            print(mode, "liquidity", units, "gas", gas, "gross", list(gross.values()),
                  "obligation PASS", result, flush=True)

        minted = expected_liquidity(100)
        added = minted + expected_liquidity(10)
        require(minted == 200060 and added == 220066, "Independent fixture arithmetic mismatch")
        review("v3-mint", minted, 100, 0)
        review("v3-increase", added, 10, 0)
        review("v3-decrease", added-10000, 0, 0)
        review("v3-collect", added-10000, 0, 1)
        print("V3 position obligations PASS 4/4", flush=True)

    with_node("onchain-v3-position-reference-", execute, accounts=2, chain_id=84532)


if __name__ == "__main__":
    require(len(sys.argv) == 3 and sys.argv[1] == "--isolated",
            "Explicit --isolated executable required")
    lifecycle(sys.argv[2], runtime_records())
