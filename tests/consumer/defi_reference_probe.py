#!/usr/bin/env python3
"""Explicit opt-in, read-only Base ABI observations and network-disabled Permit2 execution.

The installed C++ SDK prepares and decodes the calls. Independent Python ABI
words, official deployment addresses and actual EVM results are compared.
No public transaction submission, private key, wallet or new SDK dependency.
"""
from __future__ import annotations

import json
import subprocess
import sys
import urllib.request
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tests" / "support"))
from abi_codegen import keccak256, selector
from isolated_evm import rpc, require, with_node

ENDPOINT = "https://base-rpc.publicnode.com"
CHAIN = 8453
WETH = "0x4200000000000000000000000000000000000006"
USDC = "0x833589fcd6edb6e08f4c7c32d4f71b54bda02913"
OWNER = "0x000000000000000000000000000000000000b001"
ZERO = "0x" + "00" * 20
V2 = "0x4752ba5dbc23f44d87826276bf6fd6b1c372ad24"
V2_FACTORY = "0x8909dc15e40173ff4699343b6eb8132c65e18ec6"
V3_FACTORY = "0x33128a8fc17869897dce68ed026d694621f6fdfd"
V3 = "0x3d4e44eb1374240ce5f1b871ab261cd16335b76a"
V3_ROUTER = "0x2626664c2603336e57b271c5c0b26f421741e481"
V3_POSITIONS = "0x03a520b32c04bf3beef7beb72e919cf822ed34f1"
V4 = "0xe1a6c5803e3c44368b171bd680c7d32dfc92ca47"
V4_MANAGER = "0x498581ff718922c3f8e6a244956af099b2652b2b"
V4_POSITIONS = "0x7c5f5a4bbd8fd63184577525326123b519429bdc"
V4_ROUTER = "0xd6145b2d3f379919e8cdeda7b97e37c4b2ca9c40"
STATE_VIEW = "0xa3c0c9b65bad0b08107aa264b0f3db444b867a71"
AAVE = "0xa238dd80c259a72e81d7e4664a9801593f98d1c5"
AAVE_PROVIDER = "0xe20fcbdbffc4dd138ce8b2e6fbb6cb49777ad64d"
AAVE_ORACLE = "0x2cc0fc26ed4563a5ce5e8bdcfe1a2878676ae156"
PERMIT2 = "0x000000000022d473030f116ddee9f6b43ac78ba3"
AMOUNT = 10**15
MAX_REPLY = 1024 * 1024

def public(method, params):
    require(method in {"eth_chainId", "eth_getBlockByNumber", "eth_getCode", "eth_call",
                       "eth_getStorageAt", "eth_getTransactionByBlockHashAndIndex",
                       "eth_getTransactionReceipt"}, "Non-read-only public method")
    payload = json.dumps({"jsonrpc": "2.0", "id": 1, "method": method,
                          "params": params}, separators=(",", ":")).encode()
    request = urllib.request.Request(ENDPOINT, data=payload,
                                    headers={"Content-Type": "application/json"})
    with urllib.request.urlopen(request, timeout=8) as reply:
        raw = reply.read(MAX_REPLY + 1)
        require(reply.geturl() == ENDPOINT, "Unexpected endpoint redirect")
    require(len(raw) <= MAX_REPLY, "Oversized RPC result")
    response = json.loads(raw)
    require(response.get("jsonrpc") == "2.0" and response.get("id") == 1 and
            "error" not in response and "result" in response,
            f"{method}: {response.get('error')}")
    return response["result"]

def word(value):
    return value.to_bytes(32, "big")

def addr(value):
    raw = bytes.fromhex(value.removeprefix("0x"))
    require(len(raw) == 20, "Malformed fixture address")
    return bytes(12) + raw

def hexdata(value):
    return "0x" + value.hex()

def data(signature, arguments=b""):
    return hexdata(selector(signature) + arguments)

def raw(value):
    require(isinstance(value, str) and value.startswith("0x") and len(value) % 2 == 0,
            "Invalid hex data")
    return bytes.fromhex(value[2:])

def words(value):
    binary = raw(value)
    require(len(binary) % 32 == 0, "Invalid ABI word alignment")
    return [int.from_bytes(binary[i:i+32], "big") for i in range(0, len(binary), 32)]

def sdk(executable, *args):
    return subprocess.run([executable, *map(str, args)], check=True, timeout=10,
                          capture_output=True, text=True).stdout.strip()

def decoded(executable, mode, result, expected):
    actual = sdk(executable, "decode-" + mode, result)
    require(actual == " ".join(map(str, expected)), f"{mode} independent decode mismatch")
    print(f"{mode}: {actual}", flush=True)

def domain(chain):
    return hexdata(keccak256(keccak256(
        b"EIP712Domain(string name,uint256 chainId,address verifyingContract)")
        + keccak256(b"Permit2") + word(chain) + addr(PERMIT2)))

def live(executable):
    require(public("eth_chainId", []) == hex(CHAIN), "Wrong public chain")
    block = public("eth_getBlockByNumber", ["finalized", False])
    height, block_hash = block["number"], block["hash"]
    anchor = {"blockHash": block_hash, "requireCanonical": True}
    require(len(raw(block_hash)) == 32 and int(height, 16) > 0, "Invalid block identity")
    print("block", int(height, 16), block_hash, flush=True)
    observed = {}
    for label, address in (("v2-router", V2), ("v2-factory", V2_FACTORY),
                           ("v3-factory", V3_FACTORY), ("v3-quoter", V3), ("v3-router", V3_ROUTER),
                           ("v3-positions", V3_POSITIONS), ("v4-quoter", V4),
                           ("v4-manager", V4_MANAGER), ("v4-positions", V4_POSITIONS),
                           ("v4-router", V4_ROUTER), ("v4-state", STATE_VIEW),
                           ("aave-pool", AAVE), ("aave-provider", AAVE_PROVIDER),
                           ("aave-oracle", AAVE_ORACLE), ("permit2", PERMIT2)):
        code = public("eth_getCode", [address, anchor])
        require(len(raw(code)) > 0, f"Missing {label} runtime")
        observed[label] = code
        print("code", label, address, hexdata(keccak256(raw(code))), flush=True)

    def call(mode, target, expected, *args):
        prepared = sdk(executable, mode, target, *args)
        require(prepared == expected, f"{mode} independent calldata mismatch")
        return public("eth_call", [{"to": target, "data": prepared}, anchor])

    result = call("v2", V2, data("getAmountsOut(uint256,address[])",
                  word(AMOUNT)+word(64)+word(2)+addr(WETH)+addr(USDC)))
    w = words(result)
    require(len(w) == 4 and w[:3] == [32, 2, AMOUNT] and w[3] > 0, "V2 result")
    decoded(executable, "v2", result, w[2:])

    path = raw(WETH) + (500).to_bytes(3, "big") + raw(USDC)
    result = call("v3", V3, data("quoteExactInput(bytes,uint256)",
                  word(64)+word(AMOUNT)+word(len(path))+path+bytes(64-len(path))))
    w = words(result)
    require(len(w) == 8 and w[0] > 0 and w[1:3] == [128, 192]
            and w[4] == 1 and w[6] == 1, "V3 result")
    decoded(executable, "v3", result, [w[0], w[5], w[7], w[3]])

    # One hookless V4 WETH/USDC pool with a fixed fee and tick spacing.
    key = addr(WETH)+addr(USDC)+word(500)+word(10)+addr(ZERO)
    pool = hexdata(keccak256(key))
    result = call("slot", STATE_VIEW, data("getSlot0(bytes32)", raw(pool)), pool)
    w = words(result)
    require(len(w) == 4 and w[0] > 0 and w[3] == 500, "V4 pool state")
    tick = w[1] - (1 << 256) if w[1] >= 1 << 255 else w[1]
    decoded(executable, "slot", result, [w[0], tick, w[2], w[3]])
    # PathKey[] is dynamic because the hookData field is dynamic.
    path_key = addr(USDC)+word(500)+word(10)+addr(ZERO)+word(160)+word(0)
    quote_tuple = addr(WETH)+word(96)+word(AMOUNT)+word(1)+word(32)+path_key
    result = call("v4", V4, data(
        "quoteExactInput((address,(address,uint24,int24,address,bytes)[],uint128))",
        word(32)+quote_tuple))
    w = words(result)
    require(len(w) == 2 and w[0] > 0, "V4 quote")
    decoded(executable, "v4", result, w)

    result = call("aave", AAVE, data("getUserAccountData(address)", addr(OWNER)), OWNER)
    w = words(result)
    require(len(w) == 6 and w[3] <= 10000 and w[4] <= w[3], "Aave risk projection")
    decoded(executable, "aave", result, w)
    for sig, expected in (("getPool()", AAVE), ("getPriceOracle()", AAVE_ORACLE)):
        result = public("eth_call", [{"to": AAVE_PROVIDER, "data": data(sig)}, anchor])
        require(raw(result) == addr(expected), f"Aave provider {sig} mismatch")
    # EIP-1967 implementation slot, provenance observation, not a source proof.
    slot = hex(int.from_bytes(keccak256(b"eip1967.proxy.implementation"), "big") - 1)
    implementation = public("eth_getStorageAt", [AAVE, slot, anchor])
    require(len(raw(implementation)) == 32 and raw(implementation)[:12] == bytes(12)
            and raw(implementation)[12:] != bytes(20), "Aave implementation identity")
    implementation_address = hexdata(raw(implementation)[12:])
    implementation_code = public("eth_getCode", [implementation_address, anchor])
    require(len(raw(implementation_code)) > 0, "Missing Aave implementation code")
    print("aave-implementation", implementation_address,
          hexdata(keccak256(raw(implementation_code))), flush=True)

    result = call("domain", PERMIT2, data("DOMAIN_SEPARATOR()"))
    require(result == domain(CHAIN), "Permit2 domain mismatch")
    decoded(executable, "domain", result, [domain(CHAIN)])
    result = call("allowance", PERMIT2, data("allowance(address,address,address)",
                  addr(OWNER)+addr(USDC)+addr(V4_ROUTER)), OWNER, USDC, V4_ROUTER)
    w = words(result)
    require(len(w) == 3 and w[0] < 1 << 160 and w[1] < 1 << 48
            and w[2] < 1 << 48, "Permit2 packed allowance")
    decoded(executable, "allowance", result, w)
    result = call("bitmap", PERMIT2, data("nonceBitmap(address,uint256)", addr(OWNER)+word(1)),
                  OWNER, 511)
    w = words(result)
    require(len(w) == 1, "Permit2 bitmap")
    decoded(executable, "bitmap", result, w)
    check = public("eth_getBlockByNumber", [height, False])
    require(check["hash"] == block_hash and check["number"] == height, "Block changed")
    print("live reference reads PASS; provider-attested only", flush=True)
    return observed

def isolated(executable, observed):
    permit_code = observed["permit2"]
    def execute(name):
        require(rpc(name, "eth_chainId", []) == "0x14a34", "Wrong isolated chain")
        accounts = rpc(name, "eth_accounts", [])
        require(len(accounts) == 2, "Unexpected local accounts")
        owner, spender = accounts
        token = "0x000000000000000000000000000000000000a001"
        # Runtime copied to its exact address, fresh synthetic storage. No fork.
        rpc(name, "anvil_setCode", [PERMIT2, permit_code])
        require(rpc(name, "eth_getCode", [PERMIT2, "latest"]) == permit_code,
                "Isolated runtime mismatch")

        def read(mode, expected, *args):
            prepared = sdk(executable, mode, PERMIT2, *args)
            require(prepared == expected, f"local {mode} calldata mismatch")
            return rpc(name, "eth_call", [{"to": PERMIT2, "data": prepared}, "latest"])

        def send(mode, expected, *args):
            require(rpc(name, "eth_chainId", []) == "0x14a34", "Isolation chain changed")
            prepared = sdk(executable, mode, PERMIT2, *args)
            require(prepared == expected, f"local {mode} calldata mismatch")
            tx = rpc(name, "eth_sendTransaction", [{"from": owner, "to": PERMIT2,
                      "data": prepared, "gas": "0x40000"}])
            rpc(name, "evm_mine", [])
            receipt = rpc(name, "eth_getTransactionReceipt", [tx])
            require(receipt["status"] == "0x1", f"{mode} isolated execution failed")
            print("isolated", mode, "gas", int(receipt["gasUsed"], 16), flush=True)

        def allowance():
            result = read("allowance", data("allowance(address,address,address)",
                          addr(owner)+addr(token)+addr(spender)), owner, token, spender)
            w = words(result)
            decoded(executable, "allowance", result, w)
            return w

        def bitmap():
            result = read("bitmap", data("nonceBitmap(address,uint256)", addr(owner)+word(1)),
                          owner, 511)
            w = words(result)
            decoded(executable, "bitmap", result, w)
            return w[0]

        result = read("domain", data("DOMAIN_SEPARATOR()"))
        require(result == domain(84532), "Isolated domain mismatch")
        decoded(executable, "domain", result, [domain(84532)])
        require(allowance() == [0, 0, 0] and bitmap() == 0, "Nonempty fixture state")
        now = int(rpc(name, "eth_getBlockByNumber", ["latest", False])["timestamp"], 16)
        send("approve", data("approve(address,address,uint160,uint48)",
             addr(token)+addr(spender)+word(100)+word(now+600)), spender, token, 100, now)
        require(allowance() == [100, now+600, 0], "Approval state mismatch")
        send("invalidate", data("invalidateNonces(address,address,uint48)",
             addr(token)+addr(spender)+word(7)), spender, token)
        require(allowance() == [100, now+600, 7], "Sequential nonce mismatch")
        send("revoke", data("approve(address,address,uint160,uint48)",
             addr(token)+addr(spender)+word(0)+word(0)), spender, token)
        after = allowance()
        require(after[0] == 0 and after[2] == 7, "Revocation changed nonce or left amount")
        send("invalidate-bit", data("invalidateUnorderedNonces(uint256,uint256)",
             word(1)+word(1 << 255)), 511)
        require(bitmap() == 1 << 255, "Unordered nonce mismatch")
        print("isolated Permit2 lifecycle PASS", flush=True)

        # Independent isolated V4 position/swap execution. Runtime copies
        # intentionally omit original deployment storage; use only synthetic
        # tokens, pool and approvals on the network-disabled test chain.
        for label, contract in (("v4-manager", V4_MANAGER), ("v4-positions", V4_POSITIONS),
                                ("v4-router", V4_ROUTER), ("v4-state", STATE_VIEW)):
            rpc(name, "anvil_setCode", [contract, observed[label]])
            require(rpc(name, "eth_getCode", [contract, "latest"]) == observed[label],
                    f"{label} isolated runtime mismatch")

        def local_send(contract, wire, label, *, gas="0x500000"):
            require(rpc(name, "eth_chainId", []) == "0x14a34", "Isolation chain changed")
            tx = {"from": owner, "data": wire, "gas": gas}
            if contract is not None:
                tx["to"] = contract
            # Preflight against the local state only, to diagnose any mismatch.
            rpc(name, "eth_call", [tx, "latest"])
            txid = rpc(name, "eth_sendTransaction", [tx])
            rpc(name, "evm_mine", [])
            receipt = rpc(name, "eth_getTransactionReceipt", [txid])
            require(receipt["status"] == "0x1", f"{label} reverted")
            print("isolated", label, "gas", int(receipt["gasUsed"], 16), flush=True)
            return receipt

        # Reuse the repository's independently compiled ERC20 fixture and
        # verify its existing artifact provenance through the established loader.
        import hashlib
        fixture_path = ROOT / "tests" / "fixtures" / "contracts" / "OpenZeppelinERC20Fixture.json"
        fixture = json.loads(fixture_path.read_text(encoding="utf-8"))
        require(hashlib.sha256(raw(fixture["bytecode"])).hexdigest() ==
                fixture["creationBytecodeSha256"] and
                hashlib.sha256(fixture_path.with_suffix(".sol").read_bytes()).hexdigest() ==
                fixture["sourceSha256"], "ERC20 fixture provenance mismatch")
        tokens = sorted(local_send(None, fixture["bytecode"], "fixture-token")["contractAddress"]
                        for _ in range(2))
        token0, token1 = tokens
        require(token0 != token1, "Duplicate fixture token")

        def balance(token):
            result = rpc(name, "eth_call", [{"to": token, "data": data("balanceOf(address)",
                         addr(owner))}, "latest"])
            return words(result)[0]

        for token in tokens:
            require(balance(token) == 1000, "Unexpected fixture supply")
            local_send(token, data("approve(address,uint256)", addr(PERMIT2)+word(900)),
                       "fixture-token-approval")
            for approved_spender in (V4_POSITIONS, V4_ROUTER):
                stamp = int(rpc(name, "eth_getBlockByNumber", ["latest", False])["timestamp"], 16)
                send("approve", data("approve(address,address,uint160,uint48)",
                    addr(token)+addr(approved_spender)+word(500)+word(stamp+600)),
                    approved_spender, token, 500, stamp)
        key = addr(token0)+addr(token1)+word(500)+word(10)+addr(ZERO)
        pool_id = hexdata(keccak256(key))
        local_send(V4_MANAGER, data("initialize((address,address,uint24,int24,address),uint160)",
                                   key+word(1 << 96)), "v4-initialize")

        def position_liquidity(token_id):
            wire = sdk(executable, "v4-liquidity", V4_POSITIONS, token_id)
            require(wire == data("getPositionLiquidity(uint256)", word(token_id)),
                    "Position read ABI mismatch")
            result = rpc(name, "eth_call", [{"to": V4_POSITIONS, "data": wire}, "latest"])
            w = words(result)
            require(len(w) == 1, "Position liquidity shape")
            decoded(executable, "liquidity", result, w)
            return w[0]

        def v4_send(mode, target):
            stamp = int(rpc(name, "eth_getBlockByNumber", ["latest", False])["timestamp"], 16)
            return local_send(target, sdk(executable, mode, target,
                              token0, token1, owner, stamp), mode)

        def reconcile(receipt, before, after, amount):
            topic = hexdata(keccak256(b"Transfer(address,address,uint256)"))
            arguments = []
            for entry in receipt["logs"]:
                if entry["topics"] and entry["topics"][0] == topic:
                    require(len(entry["topics"]) == 3 and len(raw(entry["data"])) == 32,
                            "Unexpected non-ERC20 Transfer during swap")
                    arguments.extend([int(entry["logIndex"], 16), entry["address"],
                                      *entry["topics"], entry["data"]])
            require(arguments, "Missing swap transfer logs")
            result = sdk(executable, "effects", token0, token1, owner, amount, 1,
                         before[0], after[0], before[1], after[1], *arguments)
            require(result == f"{amount} 0 0 {after[1]-before[1]}",
                    "SDK gross transfer reconciliation mismatch")
            print("isolated gross effects", result, flush=True)

        # Runtime-only injection does not initialize nextTokenId (normally 1).
        # Create two positions and qualify the observed token ID 1 explicitly.
        for _ in range(2):
            v4_send("v4-mint", V4_POSITIONS)
        require(position_liquidity(1) == 100000, "Mint liquidity mismatch")
        nft_owner = rpc(name, "eth_call", [{"to": V4_POSITIONS,
                         "data": data("ownerOf(uint256)", word(1))}, "latest"])
        require(raw(nft_owner) == addr(owner), "Mint owner mismatch")
        v4_send("v4-increase", V4_POSITIONS)
        require(position_liquidity(1) == 110000, "Increased liquidity mismatch")
        before = [balance(token) for token in tokens]
        receipt = v4_send("v4-swap", V4_ROUTER)
        after = [balance(token) for token in tokens]
        reconcile(receipt, before, after, 10)
        require(before[0]-after[0] == 10 and after[1]-before[1] >= 1,
                "Swap debit/output mismatch")
        print("isolated v4-swap effects", before[0]-after[0], after[1]-before[1], flush=True)
        v4_send("v4-collect", V4_POSITIONS)
        v4_send("v4-decrease", V4_POSITIONS)
        require(position_liquidity(1) == 100000, "Decreased liquidity mismatch")
        slot_wire = sdk(executable, "slot", STATE_VIEW, pool_id)
        result = rpc(name, "eth_call", [{"to": STATE_VIEW, "data": slot_wire}, "latest"])
        slot_words = words(result)
        tick = slot_words[1] - (1 << 256) if slot_words[1] >= 1 << 255 else slot_words[1]
        decoded(executable, "slot", result, [slot_words[0], tick, slot_words[2], slot_words[3]])
        print("isolated V4 ERC20 position/swap lifecycle PASS", flush=True)

        # V3 actual factory, position manager and Router02 code; emulate the
        # original constructor's 500/10 fee tier in fresh test-only storage.
        for label, contract in (("v3-factory", V3_FACTORY), ("v3-positions", V3_POSITIONS),
                                ("v3-router", V3_ROUTER)):
            rpc(name, "anvil_setCode", [contract, observed[label]])
            require(rpc(name, "eth_getCode", [contract, "latest"]) == observed[label],
                    f"{label} isolated runtime mismatch")
        def call_local(contract, signature, arguments=b""):
            return rpc(name, "eth_call", [{"to": contract, "data": data(signature, arguments)},
                                          "latest"])
        # v1.0.0 Factory: three Parameters slots, owner slot, fee mapping slot 4.
        fee_slot = hexdata(keccak256(word(500)+word(4)))
        rpc(name, "anvil_setStorageAt", [V3_FACTORY, fee_slot, hexdata(word(10))])
        require(words(call_local(V3_FACTORY, "feeAmountTickSpacing(uint24)", word(500))) == [10],
                "V3 constructor fee seed mismatch")
        local_send(V3_FACTORY, data("createPool(address,address,uint24)",
                   addr(token0)+addr(token1)+word(500)), "v3-create-pool", gas="0x1000000")
        v3_pool = hexdata(raw(call_local(V3_FACTORY, "getPool(address,address,uint24)",
                          addr(token0)+addr(token1)+word(500)))[12:])
        require(v3_pool != ZERO, "V3 pool missing")
        local_send(v3_pool, data("initialize(uint160)", word(1 << 96)), "v3-initialize")
        for token in tokens:
            for approved_spender in (V3_POSITIONS, V3_ROUTER):
                local_send(token, data("approve(address,uint256)", addr(approved_spender)+word(400)),
                           "v3-fixture-approval")

        def v3_position():
            wire = sdk(executable, "v3-position", V3_POSITIONS, 1)
            require(wire == data("positions(uint256)", word(1)), "V3 position calldata")
            result = rpc(name, "eth_call", [{"to": V3_POSITIONS, "data": wire}, "latest"])
            w = words(result)
            require(len(w) == 12 and w[4] == 500, "V3 position shape")
            decoded(executable, "position", result, [token0.lower(), token1.lower(), 500, -10, 10, w[7]])
            return w[7]

        for _ in range(2):
            v4_send("v3-mint", V3_POSITIONS)
        minted = v3_position()
        require(minted > 10000, "V3 mint liquidity missing")
        require(raw(call_local(V3_POSITIONS, "ownerOf(uint256)", word(1))) == addr(owner),
                "V3 owner mismatch")
        v4_send("v3-increase", V3_POSITIONS)
        added = v3_position()
        require(added > minted, "V3 increase mismatch")
        before = [balance(token) for token in tokens]
        receipt = v4_send("v3-swap", V3_ROUTER)
        after = [balance(token) for token in tokens]
        reconcile(receipt, before, after, 10)
        require(before[0]-after[0] == 10 and after[1]-before[1] >= 1, "V3 swap effects")
        print("isolated v3-swap effects", before[0]-after[0], after[1]-before[1], flush=True)
        v4_send("v3-decrease", V3_POSITIONS)
        require(v3_position() == added-10000, "V3 decrease mismatch")
        v4_send("v3-collect", V3_POSITIONS)
        print("isolated V3 ERC20 position/Router02 lifecycle PASS", flush=True)

        # V2 requires >1000 initial geometric-mean liquidity. Seed only
        # independently compiled local fixture tokens (OZ 5.2 balances slot 0,
        # total supply slot 2); use new tokens so prior observations stay intact.
        for label, contract in (("v2-factory", V2_FACTORY), ("v2-router", V2)):
            rpc(name, "anvil_setCode", [contract, observed[label]])
            require(rpc(name, "eth_getCode", [contract, "latest"]) == observed[label],
                    f"{label} isolated runtime mismatch")
        tokens = sorted(local_send(None, fixture["bytecode"], "v2-fixture-token")["contractAddress"]
                        for _ in range(2))
        token0, token1 = tokens
        for token in tokens:
            require(balance(token) == 1000, "Unexpected V2 fixture balance")
            rpc(name, "anvil_setStorageAt", [token, hexdata(keccak256(addr(owner)+word(0))),
                                           hexdata(word(20000))])
            rpc(name, "anvil_setStorageAt", [token, hexdata(word(2)), hexdata(word(20000))])
            require(balance(token) == 20000 and words(call_local(token, "totalSupply()")) == [20000],
                    "V2 synthetic fixture supply mismatch")
            local_send(token, data("approve(address,uint256)", addr(V2)+word(15000)),
                       "v2-fixture-approval")
        v4_send("v2-add", V2)
        pair = hexdata(raw(call_local(V2_FACTORY, "getPair(address,address)",
                       addr(token0)+addr(token1)))[12:])
        require(pair != ZERO and balance(pair) == 9000, "V2 LP mint mismatch")
        before = [balance(token) for token in tokens]
        receipt = v4_send("v2-swap", V2)
        after = [balance(token) for token in tokens]
        reconcile(receipt, before, after, 100)
        require(before[0]-after[0] == 100 and after[1]-before[1] >= 1, "V2 swap effects")
        print("isolated v2-swap effects", before[0]-after[0], after[1]-before[1], flush=True)
        local_send(pair, data("approve(address,uint256)", addr(V2)+word(1000)), "v2-LP-approval")
        v4_send("v2-remove", V2)
        require(balance(pair) == 8000, "V2 LP burn mismatch")
        print("isolated V2 ERC20 liquidity/swap lifecycle PASS", flush=True)

    with_node("onchain-defi-reference-", execute, accounts=2, chain_id=84532)

if __name__ == "__main__":
    require(len(sys.argv) == 3 and sys.argv[1] == "--live-and-isolated",
            "Explicit opt-in required: --live-and-isolated executable")
    isolated(sys.argv[2], live(sys.argv[2]))
