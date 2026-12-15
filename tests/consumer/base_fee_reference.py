#!/usr/bin/env python3
"""Explicit read-only Base historical type-2 fee reconciliation.

L1 data fee is a receipt observation, not an independently recomputed
FastLZ charge. Operator formula is explicit; zero parameters cannot
distinguish formulas. No transaction submission, replay or keys.
"""
import subprocess
import sys

from defi_reference_probe import CHAIN, data, public, require, sdk, word, words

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


def compare(executable, formula, gas, price, l1, scalar, constant, operator):
    calculated = (gas * scalar * 100 if formula == "jovian"
                  else gas * scalar // 10**6) + constant
    require(operator == calculated, "Operator oracle/formula disagreement")
    l2 = gas * price
    total = l2 + l1 + operator
    result = sdk(executable, "fee-review", formula, gas, price, l1, scalar, constant, operator)
    require(result == f"{l2} {l1} {operator} {total}", "SDK fee breakdown mismatch")
    return total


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
        l1 = quantity(receipt["l1Fee"])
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
              "L2", gas * price, "L1-reported", l1, "operator", operator,
              "total", total, "PASS", flush=True)
        count += 1
    # The first eight indices of this fixed block contain two type-2
    # transactions; deposits and legacy transactions are outside scope.
    require(count == 2, "Unexpected bounded type-2 receipt sample")
    require(public("eth_getBlockByNumber", [HEIGHT, False])["hash"] == HASH, "Anchor changed")
    print("Historical receipt fee reconciliation PASS 2/2; L1 receipt-attested only",
          flush=True)
    if scalar == constant == 0:
        print("Zero operator parameters do not distinguish active formulas", flush=True)


if __name__ == "__main__":
    require(len(sys.argv) == 3 and sys.argv[1] == "--read-only",
            "Explicit --read-only executable required")
    synthetic(sys.argv[2])
    historical(sys.argv[2])
