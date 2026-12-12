#!/usr/bin/env python3
"""Compare installed SDK arithmetic with independent EVM opcodes and Python integers."""

import re
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "support"))
from isolated_evm import require, rpc, with_node

# Three 32-byte calldata words: gas, scalar, constant.
# Isthmus: load constant, push 1e6, load gas and scalar, MUL, DIV, ADD, MSTORE(0).
# Jovian: load constant, load gas and scalar, MUL, multiply by 100, ADD, MSTORE(32).
# Return two exact 32-byte words. Inputs are bounded to protocol widths by the harness.
RUNTIME = bytes.fromhex(
    "604035620f4240600035602035020401600052"
    "6040356000356020350260640201602052"
    "60406000f3"
)
CASES = (
    (0, 0, 0),
    (0, 123, 42),
    (999, 0, 42),
    (21001, 1234567, 99),
    (999999, 1, 0),
    (1000000, 1, 0),
    (1000001, 1, 0),
    (21000, 2, 3),
    (2**64 - 1, 2**32 - 1, 2**64 - 1),
)


def deploy(name):
    accounts = rpc(name, "eth_accounts", [])
    require(isinstance(accounts, list) and accounts, "Missing disposable account")
    size = bytes([len(RUNTIME)])
    creation = b"\x60" + size + bytes.fromhex("600c60003960") + size + bytes.fromhex("6000f3")
    require(len(creation) == 12, "Invalid creation prefix")
    tx = rpc(name, "eth_sendTransaction", [{
        "from": accounts[0], "gas": "0x100000", "data": "0x" + (creation + RUNTIME).hex()
    }])
    rpc(name, "evm_mine", [])
    receipt = rpc(name, "eth_getTransactionReceipt", [tx])
    require(isinstance(receipt, dict) and receipt.get("status") == "0x1",
            "Local fee contract deployment failed")
    address = receipt.get("contractAddress")
    require(isinstance(address, str) and re.fullmatch(r"0x[0-9a-fA-F]{40}", address),
            "Invalid local contract address")
    require(rpc(name, "eth_getCode", [address, "latest"]) == "0x" + RUNTIME.hex(),
            "Deployed runtime mismatch")
    return address


def sdk_results(executable):
    output = subprocess.run([executable], check=True, capture_output=True,
                            text=True, timeout=10).stdout.splitlines()
    require(len(output) == len(CASES), "Unexpected SDK case count")
    results = []
    for line, expected in zip(output, CASES, strict=True):
        fields = line.split()
        require(len(fields) == 5, "Malformed SDK row")
        require(tuple(int(value) for value in fields[:3]) == expected, "SDK inputs differ")
        require(all(re.fullmatch(r"0x(?:0|[1-9a-f][0-9a-f]{0,63})", field)
                    for field in fields[3:]), "Noncanonical SDK quantities")
        results.append(tuple(int(value, 16) for value in fields[3:]))
    return results


def verify(name, results):
    require(rpc(name, "eth_chainId", []) == "0x7a69", "Wrong isolated chain")
    address = deploy(name)
    for (gas, scalar, constant), actual in zip(CASES, results, strict=True):
        calldata = b"".join(value.to_bytes(32, "big") for value in (gas, scalar, constant))
        returned = rpc(name, "eth_call", [{"to": address, "data": "0x" + calldata.hex()}, "latest"])
        require(isinstance(returned, str) and re.fullmatch(r"0x[0-9a-fA-F]{128}", returned),
                "Invalid EVM result width")
        evm = (int(returned[2:66], 16), int(returned[66:], 16))
        reference = (gas * scalar // 1_000_000 + constant, gas * scalar * 100 + constant)
        require(actual == evm == reference,
                f"Fee mismatch for {(gas, scalar, constant)}: SDK={actual} EVM={evm} ref={reference}")
        print(f"gas={gas} scalar={scalar} constant={constant} isthmus={evm[0]} jovian={evm[1]}")
    print(f"Matched {len(CASES) * 2} SDK/EVM/integer results on isolated chain 31337")


def main():
    if len(sys.argv) != 2:
        return 2
    try:
        results = sdk_results(sys.argv[1])
        with_node("onchain-sdk-operator-", lambda name: verify(name, results))
    except (RuntimeError, subprocess.SubprocessError, ValueError) as error:
        print(f"Local EVM fee test failed: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
