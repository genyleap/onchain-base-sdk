#!/usr/bin/env python3
"""Opt-in isolated payable V4 qualification using pinned observed runtime identities."""
import hashlib
import json
import sys

from defi_reference_probe import (
    ROOT, V4_MANAGER, V4_POSITIONS, V4_ROUTER, STATE_VIEW, PERMIT2, ZERO,
    CHAIN, addr, data, decoded, hexdata, keccak256, public, raw, sdk, word, words,
)
from isolated_evm import require, rpc, with_node

RUNTIMES = {
    PERMIT2: "a67739abc3ede9dbdc0491636c67d6a14ac07fab9030c3f509b1eb7b11dff8ed",
    V4_MANAGER: "83b2af6e9f3158defc2811cbcb0db71ecf8b2ba2abea39c39e370ac5c6f43eb6",
    V4_POSITIONS: "243f9e091ddf11c7c04e28059fdbbf1bab82b72d414fafb8e096c097aaeb622a",
    V4_ROUTER: "816c75fe7f6ccf8fe8b14825091e8dff301fe7ffd4b962f89b2981a747facc08",
    STATE_VIEW: "bbd5859677ef5491143133e8ed2b8faa0272f6fc2cbae94c53e79cc8c0538545",
}


def runtimes():
    require(public("eth_chainId", []) == hex(CHAIN), "Wrong public chain")
    block = public("eth_getBlockByNumber", ["finalized", False])
    anchor = {"blockHash": block["hash"], "requireCanonical": True}
    observed = {}
    for address, digest in RUNTIMES.items():
        code = public("eth_getCode", [address, anchor])
        require(raw(code) and keccak256(raw(code)).hex() == digest, "Runtime identity changed")
        observed[address] = code
    require(public("eth_getBlockByNumber", [block["number"], False])["hash"] == block["hash"],
            "Block changed")
    print("Pinned V4 runtime identities match", block["number"], block["hash"], flush=True)
    return observed


def lifecycle(executable, observed):
    def execute(name):
        owner, _ = rpc(name, "eth_accounts", [])
        for address, code in observed.items():
            rpc(name, "anvil_setCode", [address, code])
            require(rpc(name, "eth_getCode", [address, "latest"]) == code, "Runtime mismatch")

        def call(to, signature, arguments=b""):
            return rpc(name, "eth_call", [{"to": to, "data": data(signature, arguments)}, "latest"])

        def balance(address):
            return int(rpc(name, "eth_getBalance", [address, "latest"]), 16)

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
            return receipt

        path = ROOT / "tests/fixtures/contracts/OpenZeppelinERC20Fixture.json"
        fixture = json.loads(path.read_text(encoding="utf-8"))
        require(hashlib.sha256(raw(fixture["bytecode"])).hexdigest() ==
                fixture["creationBytecodeSha256"] and
                hashlib.sha256(path.with_suffix(".sol").read_bytes()).hexdigest() ==
                fixture["sourceSha256"], "Token fixture mismatch")
        token = send(None, fixture["bytecode"], "fixture")["contractAddress"]

        def token_balance(address):
            return words(call(token, "balanceOf(address)", addr(address)))[0]

        def timestamp():
            return int(rpc(name, "eth_getBlockByNumber", ["latest", False])["timestamp"], 16)

        send(token, data("approve(address,uint256)", addr(PERMIT2)+word(900)), "token approval")
        for spender in (V4_POSITIONS, V4_ROUTER):
            stamp = timestamp()
            wire = sdk(executable, "approve", PERMIT2, spender, token, 500, stamp)
            require(wire == data("approve(address,address,uint160,uint48)",
                    addr(token)+addr(spender)+word(500)+word(stamp+600)), "Approval ABI")
            send(PERMIT2, wire, "permit2 approval")
        key = addr(ZERO)+addr(token)+word(500)+word(10)+addr(ZERO)
        send(V4_MANAGER, data("initialize((address,address,uint24,int24,address),uint160)",
                             key+word(1 << 96)), "native pool initialize")

        def liquidity():
            wire = sdk(executable, "v4-liquidity", V4_POSITIONS, 1)
            result = rpc(name, "eth_call", [{"to": V4_POSITIONS, "data": wire}, "latest"])
            values = words(result)
            decoded(executable, "liquidity", result, values)
            return values[0]

        def funded(mode, target, expected_value):
            # This fixture alone owns the funding domain. Never test sweeping
            # third-party funds; require empty target balance before and after.
            require(balance(target) == 0, "Funding domain not empty")
            value, wire = sdk(executable, mode, target, ZERO, token, owner, timestamp()).splitlines()
            require(int(value) == expected_value, "SDK msg.value mismatch")
            old_owner, old_manager, old_token = balance(owner), balance(V4_MANAGER), token_balance(owner)
            receipt = send(target, wire, mode, int(value))
            gas = int(receipt["gasUsed"], 16)*int(receipt["effectiveGasPrice"], 16)
            paid = old_owner - balance(owner) - gas
            require(0 < paid <= expected_value and balance(target) == 0 and
                    balance(V4_MANAGER)-old_manager == paid, "Native settlement/refund mismatch")
            change = token_balance(owner)-old_token
            print(mode, "value", value, "paid", paid, "refund", int(value)-paid,
                  "token-change", change, flush=True)
            return paid, change

        for _ in range(2):
            paid, change = funded("native-mint", V4_POSITIONS, 100)
            require(paid == 50 and change == -50, "Native mint principal")
        require(liquidity() == 100000, "Mint liquidity")
        require(raw(call(V4_POSITIONS, "ownerOf(uint256)", word(1))) == addr(owner), "Owner")
        paid, change = funded("native-increase", V4_POSITIONS, 20)
        require(paid == 5 and change == -5 and liquidity() == 110000, "Native increase")
        paid, change = funded("native-swap-in", V4_ROUTER, 10)
        require(paid == 10 and change >= 1, "Exact-input swap")
        paid, change = funded("native-swap-out", V4_ROUTER, 20)
        require(paid < 20 and change == 5, "Exact-output/refund")
        old_owner, old_manager, old_token = balance(owner), balance(V4_MANAGER), token_balance(owner)
        wire = sdk(executable, "v4-decrease", V4_POSITIONS, ZERO, token, owner, timestamp())
        receipt = send(V4_POSITIONS, wire, "native decrease")
        gas = int(receipt["gasUsed"], 16)*int(receipt["effectiveGasPrice"], 16)
        native_credit = balance(owner)-old_owner+gas
        require(native_credit >= 1 and old_manager-balance(V4_MANAGER) == native_credit and
                token_balance(owner)-old_token >= 1 and liquidity() == 100000,
                "Native withdrawal settlement mismatch")
        print("native decrease credit", native_credit, "token", token_balance(owner)-old_token, flush=True)
        wire = sdk(executable, "v4-collect", V4_POSITIONS, ZERO, token, owner, timestamp())
        send(V4_POSITIONS, wire, "native collect")
        require(balance(V4_POSITIONS) == 0 and balance(V4_ROUTER) == 0 and liquidity() == 100000,
                "Native final domain/liquidity mismatch")
        print("Isolated V4 native lifecycle PASS", flush=True)

    with_node("onchain-v4-native-", execute, accounts=2, chain_id=84532)


if __name__ == "__main__":
    require(len(sys.argv) == 3 and sys.argv[1] == "--isolated",
            "Explicit opt-in required: --isolated executable")
    lifecycle(sys.argv[2], runtimes())
