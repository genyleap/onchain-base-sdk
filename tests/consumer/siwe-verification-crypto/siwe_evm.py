#!/usr/bin/env python3
"""Independent read-only EVM check of the expired synthetic SIWE vector."""

import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "support"))
from isolated_evm import require, rpc, with_node

# Independent fixed vector, matching tests/support/siwe_fixture.hpp.
# No key material, signing, deployment or state-changing requests.
ADDRESS = "EF5efa8a961E92B458C2Efb46D166aFae365C6F8"
MESSAGE = (
    "example.invalid wants you to sign in with your Ethereum account:\n"
    "0xEF5efa8a961E92B458C2Efb46D166aFae365C6F8\n\n\n"
    "URI: https://example.invalid/login\n"
    "Version: 1\n"
    "Chain ID: 84532\n"
    "Nonce: Fixture123\n"
    "Issued At: 2024-02-29T00:00:00Z\n"
    "Expiration Time: 2024-02-29T00:05:00Z"
).encode("ascii")
DIGEST = bytes.fromhex("06f88d63538c8f906d75ab8de9478161cd7e32ab92b175041a84dfa350098552")
CHECKSUM = bytes.fromhex("9a9100b1203d59d3afdff279394c11b511c6d287a1e98eee804d812d6070c3d2")
COMPACT = bytes.fromhex(
    "560c692a942b428ca264a8f35e62e8319f485300d857b0093bdae429117e35123a"
    "6dbb1180ba7bad40bc86fa4085db6c2ef14706fe8a4d8e538895641c99c37d"
)
ORACLE = "0x0000000000000000000000000000000000001000"
RECOVERY = "0x0000000000000000000000000000000000000001"
HASH_RUNTIME = "0x3660006000373660002060005260206000f3"


def check_node(name):
    require(rpc(name, "eth_chainId", []) == hex(84532), "Wrong isolated chain")
    height = rpc(name, "eth_blockNumber", [])
    require(rpc(name, "eth_getCode", [ORACLE, "latest"]) == "0x",
            "Hash oracle address occupied")

    def call(address, data, override=None):
        args = [{"to": address, "data": "0x" + data.hex()}, "latest"]
        if override is not None:
            args.append(override)
        result = rpc(name, "eth_call", args)
        require(isinstance(result, str) and result.startswith("0x"), "Invalid oracle response")
        return bytes.fromhex(result[2:])

    def keccak(data):
        result = call(ORACLE, data, {ORACLE: {"code": HASH_RUNTIME}})
        require(len(result) == 32, "Invalid hash width")
        return result

    def checksum(address):
        lower = address.lower()
        digest = keccak(lower.encode("ascii"))
        encoded = "".join(
            char.upper() if int(nibble, 16) >= 8 else char
            for char, nibble in zip(lower, digest.hex(), strict=False)
        )
        return encoded, digest

    require(keccak(b"").hex() ==
            "c5d2460186f7233c927e7db2dcc703c0e500b653ca82273b7bfad8045d85a470",
            "Hash primitive mismatch")
    require(checksum(ADDRESS) == (ADDRESS, CHECKSUM), "ERC-55 fixture mismatch")
    require(checksum("5aaeb6053f3e94c9b9a09f33669435e7ef1beaed")[0] ==
            "5aAeb6053F3E94C9b9A09f33669435E7Ef1BeAed", "ERC-55 reference mismatch")

    def signed_digest(message):
        return keccak(b"\x19Ethereum Signed Message:\n" +
                      str(len(message)).encode("ascii") + message)

    def recover(digest, parity):
        return call(RECOVERY, digest + (27 + parity).to_bytes(32, "big") + COMPACT)

    expected = bytes.fromhex(ADDRESS).rjust(32, b"\0")
    require(len(MESSAGE) == 259 and signed_digest(MESSAGE) == DIGEST,
            "ERC-191 fixture mismatch")
    require(recover(DIGEST, 1) == expected, "Recovered account mismatch")
    require(recover(DIGEST, 0) != expected, "Wrong parity matched")
    for changed in (b"https://" + MESSAGE,
                    MESSAGE.replace(b"Fixture123", b"Fixture124")):
        digest = signed_digest(changed)
        require(digest != DIGEST and recover(digest, 1) != expected,
                "Modified message matched")
    require(rpc(name, "eth_blockNumber", []) == height and
            rpc(name, "eth_getCode", [ORACLE, "latest"]) == "0x",
            "Read-only oracle changed chain state")
    print("Isolated SIWE oracle: ERC-55, ERC-191, ECRECOVER and negative cases matched.")


def main():
    if len(sys.argv) != 2:
        return 2
    try:
        for case in ("valid", "mutation"):
            subprocess.run([sys.argv[1], case], check=True, timeout=15)
        with_node("onchain-sdk-siwe-read-", check_node, accounts=0, chain_id=84532)
    except (RuntimeError, subprocess.SubprocessError, ValueError) as error:
        print(f"Local SIWE EVM test failed: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
