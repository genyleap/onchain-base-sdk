#!/usr/bin/env python3
"""Explicit read-only Base historical type-2 fee reconciliation.

Reconstruct historical type-2 bytes and verify their hash, then compute
Fjord L1 fees from a bounded level-1 FastLZ length counter. Operator
formula is explicit; zero parameters cannot distinguish formulas.
No transaction submission, replay or keys.
"""
import subprocess
import sys

from defi_reference_probe import CHAIN, data, keccak256, public, raw, require, sdk, word, words

L1_BLOCK = "0x4200000000000000000000000000000000000015"
GAS_ORACLE = "0x420000000000000000000000000000000000000f"
# This already-observed finalized block is intentionally fixed.
HEIGHT = "0x4354a3c"
HASH = "0x80409ae406f67e1693fd0bc848d6424169a1dc0fac604e1faf4692c14b012dc3"


def quantity(value):
    require(isinstance(value, str) and value.startswith("0x"), "Malformed quantity")
    result = int(value, 16)
    require(value == hex(result) and 0 <= result < 1 << 256, "Noncanonical quantity")
    return result


def rlp(value):
    if isinstance(value, int):
        require(value >= 0, "Negative RLP integer")
        value = value.to_bytes((value.bit_length() + 7) // 8, "big")
    if isinstance(value, list):
        payload = b"".join(rlp(item) for item in value)
        prefix = 0xc0
    else:
        require(isinstance(value, bytes), "Invalid RLP fixture value")
        if len(value) == 1 and value[0] < 0x80:
            return value
        payload, prefix = value, 0x80
    size = len(payload)
    if size <= 55:
        return bytes([prefix + size]) + payload
    width = (size.bit_length() + 7) // 8
    return bytes([prefix + 55 + width]) + size.to_bytes(width, "big") + payload


def historical_wire(tx):
    # Read-only reconstruction of already published transaction bytes.
    require(tx["type"] == "0x2" and quantity(tx["chainId"]) == CHAIN,
            "Unsupported historical transaction")
    parity = quantity(tx["yParity"])
    require(parity in (0, 1) and quantity(tx["v"]) == parity, "Parity mismatch")
    destination = raw(tx["to"]) if tx["to"] is not None else b""
    require(len(destination) in (0, 20), "Destination width")
    access = []
    for entry in tx["accessList"]:
        account = raw(entry["address"])
        keys = [raw(key) for key in entry["storageKeys"]]
        require(len(account) == 20 and all(len(key) == 32 for key in keys),
                "Invalid access list")
        access.append([account, keys])
    fields = [quantity(tx[key]) for key in
              ("chainId", "nonce", "maxPriorityFeePerGas", "maxFeePerGas", "gas")]
    # JSON-RPC r/s can be padded DATA; RLP integer payloads are minimal.
    signature = [int(tx[key], 16) for key in ("r", "s")]
    require(all(0 < value < 1 << 256 for value in signature), "Signature width")
    wire = b"\x02" + rlp(fields + [destination, quantity(tx["value"]), raw(tx["input"]),
                                    access, parity, *signature])
    require(keccak256(wire) == raw(tx["hash"]), "Historical transaction hash mismatch")
    return wire


def fastlz1_size(wire):
    # Size-only model of the pinned Fjord FastLZ level-1 reference:
    # https://github.com/ariya/FastLZ/blob/344eb4025f9ae866ebf7a2ec48850f7113a97a42/fastlz.c
    # No compressor dependency and no claim for level-2 payloads.
    require(0 < len(wire) < 65536, "Outside bounded FastLZ level-1 scope")
    positions = [0] * 8192

    def key(offset):
        return int.from_bytes(wire[offset:offset+3], "little")

    def bucket(sequence):
        return ((sequence * 2654435769) >> 19) & 8191

    def literals(count):
        return count + (count + 31) // 32

    cursor, anchor, size = 2, 0, 0
    bound, limit = len(wire) - 4, len(wire) - 13
    while cursor < limit:
        sequence = key(cursor)
        slot = bucket(sequence)
        previous = positions[slot]
        positions[slot] = cursor
        if cursor - previous >= 8192 or key(previous) != sequence:
            cursor += 1
            continue
        # The reference search increments before its limit check.
        if cursor + 1 >= limit:
            break
        size += literals(cursor - anchor)
        extra = 0
        while cursor + 3 + extra < bound:
            equal = wire[previous + 3 + extra] == wire[cursor + 3 + extra]
            extra += 1
            if not equal:
                break
        remaining = extra
        while remaining > 262:
            size += 3
            remaining -= 262
        size += 2 if remaining < 7 else 3
        cursor += extra
        for _ in range(2):
            positions[bucket(key(cursor))] = cursor
            cursor += 1
        anchor = cursor
    return size + literals(len(wire) - anchor)


def fjord_fee(compressed_size, base, blob, base_scalar, blob_scalar):
    require(compressed_size > 0 and 0 <= base < 1 << 256 and 0 <= blob < 1 << 256
            and 0 <= base_scalar < 1 << 32 and 0 <= blob_scalar < 1 << 32,
            "Invalid Fjord fee input")
    estimated = max(100_000_000, 836_500 * compressed_size - 42_585_600)
    fee = estimated * (16 * base * base_scalar + blob * blob_scalar) // 10**12
    require(fee < 1 << 256, "Fjord fee overflow")
    return fee


def compare(executable, formula, gas, price, l1, scalar, constant, operator):
    calculated = (gas * scalar * 100 if formula == "jovian"
                  else gas * scalar // 10**6) + constant
    require(operator == calculated, "Operator oracle/formula disagreement")
    l2 = gas * price
    total = l2 + l1 + operator
    result = sdk(executable, "fee-review", formula, gas, price, l1, scalar, constant, operator)
    require(result == f"{l2} {l1} {operator} {total}", "SDK fee breakdown mismatch")
    return total


def l1_synthetic():
    # Fixed canonical RLP boundary vectors and small level-1 literal cases.
    for value, expected in (
        (0, b"\x80"), (127, b"\x7f"), (128, b"\x81\x80"),
        ([], b"\xc0"), ([1, 2], b"\xc2\x01\x02"),
        (bytes(55), b"\xb7" + bytes(55)),
        (bytes(56), b"\xb8\x38" + bytes(56)),
    ):
        require(rlp(value) == expected, "RLP boundary mismatch")
    for payload, expected in (
        (b"a", 2), (bytes(range(32)), 33), (bytes(range(33)), 35),
        (bytes(range(64)), 66),
    ):
        require(fastlz1_size(payload) == expected, "Literal length mismatch")
    # Unit price terms chosen so exact scaled arithmetic is easy to check.
    require(fjord_fee(1, 10**6, 0, 1, 0) == 1600, "Minimum size clamp")
    require(fjord_fee(200, 10**6, 0, 1, 0) == 1995, "Regression rounding")
    require(fjord_fee(200, 0, 10**6, 0, 1) == 124, "Blob-only rounding")
    for arguments in ((0, 0, 0, 0, 0), (1, 0, 0, 1 << 32, 0),
                      (65535, (1 << 256)-1, 0, (1 << 32)-1, 0)):
        try:
            fjord_fee(*arguments)
        except RuntimeError:
            pass
        else:
            raise RuntimeError("Invalid Fjord inputs accepted")
    for payload in (b"", bytes(65536)):
        try:
            fastlz1_size(payload)
        except RuntimeError:
            pass
        else:
            raise RuntimeError("Out-of-scope FastLZ input accepted")
    print("L1 reference boundary cases PASS 19/19", flush=True)


def synthetic(executable):
    for formula, expected in (("isthmus", 26026), ("jovian", 2592714156799)):
        compare(executable, formula, 21001, 100, 99, 1234567, 99, expected)
    for args in (
        ("jovian", 21001, 100, 99, 1234567, 99, 26026),
        ("isthmus", 21001, 100, 99, 1 << 32, 99, 99),
        ("jovian", 2, (1 << 256)-1, 0, 0, 0, 0),
        ("jovian", 1, (1 << 256)-1, 1, 0, 0, 0),
    ):
        result = subprocess.run([executable, "fee-review", *map(str, args)],
                                capture_output=True, text=True, timeout=10)
        require(result.returncode in (2, 3, 4), "Invalid fee inputs accepted")
    print("Fee review synthetic cases PASS 6/6", flush=True)


def historical(executable):
    require(public("eth_chainId", []) == hex(CHAIN), "Wrong chain")
    finalized = public("eth_getBlockByNumber", ["finalized", False])
    require(quantity(finalized["number"]) >= quantity(HEIGHT), "Fixture is not finalized")
    block = public("eth_getBlockByNumber", [HEIGHT, False])
    require(block["hash"] == HASH and block["number"] == HEIGHT, "Historical block mismatch")
    anchor = {"blockHash": HASH, "requireCanonical": True}

    def getter(destination, signature, arguments=b""):
        result = words(public("eth_call", [{"to": destination,
                       "data": data(signature, arguments)}, anchor]))
        require(len(result) == 1, "Noncanonical oracle word")
        return result[0]

    scalar = getter(L1_BLOCK, "operatorFeeScalar()")
    constant = getter(L1_BLOCK, "operatorFeeConstant()")
    require(scalar < 1 << 32 and constant < 1 << 64, "Operator parameter width")
    l1_params = tuple(getter(L1_BLOCK, signature) for signature in
                      ("basefee()", "blobBaseFee()", "baseFeeScalar()", "blobBaseFeeScalar()"))
    base_fee = quantity(block["baseFeePerGas"])
    print("Anchor", HEIGHT, HASH, "scalar", scalar, "constant", constant, flush=True)
    count = 0
    for index, txid in enumerate(block["transactions"][:8]):
        tx = public("eth_getTransactionByBlockHashAndIndex", [HASH, hex(index)])
        require(tx["hash"] == txid and tx["blockHash"] == HASH and
                tx["blockNumber"] == HEIGHT and quantity(tx["transactionIndex"]) == index,
                "Transaction identity mismatch")
        if tx["type"] != "0x2":
            continue
        receipt = public("eth_getTransactionReceipt", [txid])
        require(receipt["transactionHash"] == txid and receipt["blockHash"] == HASH and
                receipt["blockNumber"] == HEIGHT and receipt["type"] == "0x2" and
                quantity(receipt["transactionIndex"]) == index and
                receipt["status"] in ("0x0", "0x1"), "Receipt identity mismatch")
        gas = quantity(receipt["gasUsed"])
        price = quantity(receipt["effectiveGasPrice"])
        require(tuple(quantity(receipt[key]) for key in
                      ("l1GasPrice", "l1BlobBaseFee", "l1BaseFeeScalar", "l1BlobBaseFeeScalar"))
                == l1_params, "L1 receipt/state parameter mismatch")
        wire = historical_wire(tx)
        compressed = fastlz1_size(wire)
        l1 = fjord_fee(compressed, *l1_params)
        require(l1 == quantity(receipt["l1Fee"]),
                f"L1 fee mismatch: compressed={compressed}, calculated={l1}, reported={receipt['l1Fee']}")
        print("Fjord L1 PASS", index, "wire bytes", len(wire), "compressed bytes", compressed,
              "fee", l1, flush=True)
        require(0 < gas <= quantity(tx["gas"]) and
                price == min(quantity(tx["maxFeePerGas"]),
                             base_fee + quantity(tx["maxPriorityFeePerGas"])),
                "Execution fee input mismatch")
        pair = ("operatorFeeScalar" in receipt, "operatorFeeConstant" in receipt)
        if pair == (True, True):
            require(quantity(receipt["operatorFeeScalar"]) == scalar and
                    quantity(receipt["operatorFeeConstant"]) == constant, "Receipt parameter mismatch")
        else:
            require(pair == (False, False) and scalar == constant == 0,
                    "Missing or incomplete operator parameters")
        operator = getter(GAS_ORACLE, "getOperatorFee(uint256)", word(gas))
        total = compare(executable, "jovian", gas, price, l1, scalar, constant, operator)
        print("Receipt", index, txid, "gas", gas, "price", price,
              "L2", gas * price, "L1-recomputed", l1, "operator", operator,
              "total", total, "PASS", flush=True)
        count += 1
    # The first eight indices of this fixed block contain two type-2
    # transactions; deposits and legacy transactions are outside scope.
    require(count == 2, "Unexpected bounded type-2 receipt sample")
    require(public("eth_getBlockByNumber", [HEIGHT, False])["hash"] == HASH, "Anchor changed")
    print("Historical receipt fee reconciliation PASS 2/2; L1 recomputed",
          flush=True)
    if scalar == constant == 0:
        print("Zero operator parameters do not distinguish active formulas", flush=True)


if __name__ == "__main__":
    require(len(sys.argv) == 3 and sys.argv[1] == "--read-only",
            "Explicit --read-only executable required")
    l1_synthetic()
    synthetic(sys.argv[2])
    historical(sys.argv[2])
