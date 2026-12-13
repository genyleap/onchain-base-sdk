#!/usr/bin/env python3
"""Independent read-only EVM oracle for the expired x402 public test vector."""

import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "support"))
from isolated_evm import require, rpc, with_node

# Fixed test-only bytecode: copy calldata, KECCAK256, return one ABI word.
# eth_call state override is ephemeral. No deployment, transaction or signer.
HASH_RUNTIME = "0x3660006000373660002060005260206000f3"
ORACLE = "0x0000000000000000000000000000000000001000"
RECOVERY = "0x0000000000000000000000000000000000000001"
CHAIN = 84532
PAYER = bytes.fromhex("c681fe3625bd62461e1140977ef9e0030920af1a")
TOKEN = bytes.fromhex("0000000000000000000000000000000000000011")
RECIPIENT = bytes.fromhex("0000000000000000000000000000000000000022")
# Existing expired offline fixture, not a live payment authorization.
COMPACT = bytes.fromhex(
    "d6e25b5a43767b3a10e35174857d1e148df2eba402bc580ba14702c61fbeea55"
    "09a08b2ed31f9585f8269b09e01d934168756ec66bb8aab4f5b6704e452243a9"
)
DOMAIN = bytes.fromhex("baad5974b639d841acde14362d8fc69838e59541debe3d6c10f3191198fe3098")
STRUCT = bytes.fromhex("8aff5098bd3bb9f04f538d228357962fba5e34e2302cf3c3513c44ddd689c44e")
DIGEST = bytes.fromhex("93be9b89d1de8b320e64cb9a40318991f0f6c18daf139586820f739305e6ab4d")


def word(value):
    return value.to_bytes(32, "big") if isinstance(value, int) else value.rjust(32, b"\0")


def check_node(name):
    require(rpc(name, "eth_chainId", []) == hex(CHAIN), "Wrong isolated chain")
    height = rpc(name, "eth_blockNumber", [])
    require(rpc(name, "eth_getCode", [ORACLE, "latest"]) == "0x",
            "Oracle address must be empty")

    def call(address, data, override=None):
        args = [{"to": address, "data": "0x" + data.hex()}, "latest"]
        if override is not None:
            args.append(override)
        result = rpc(name, "eth_call", args)
        require(isinstance(result, str) and result.startswith("0x"), "Invalid EVM result")
        return bytes.fromhex(result[2:])

    def keccak(data):
        result = call(ORACLE, data, {ORACLE: {"code": HASH_RUNTIME}})
        require(len(result) == 32, "Invalid EVM hash width")
        return result

    require(keccak(b"").hex() ==
            "c5d2460186f7233c927e7db2dcc703c0e500b653ca82273b7bfad8045d85a470",
            "Independent EVM hash primitive mismatch")
    domain = keccak(b"".join((
        keccak(b"EIP712Domain(string name,string version,uint256 chainId,address verifyingContract)"),
        keccak(b"Fixture Token"), keccak(b"1"), word(CHAIN), word(TOKEN))))
    type_hash = keccak(
        b"TransferWithAuthorization(address from,address to,uint256 value,uint256 validAfter,uint256 validBefore,bytes32 nonce)")

    def digest(amount):
        structure = keccak(b"".join((
            type_hash, word(PAYER), word(RECIPIENT), word(amount),
            word(970), word(1060), word(1))))
        return structure, keccak(b"\x19\x01" + domain + structure)

    structure, signed_digest = digest(10000)
    require((domain, structure, signed_digest) == (DOMAIN, STRUCT, DIGEST),
            "SDK/EVM fixture hash mismatch")

    def recover(hash_value, parity):
        return call(RECOVERY, hash_value + word(27 + parity) + COMPACT)

    require(recover(signed_digest, 0) == word(PAYER), "EVM recovery mismatch")
    require(recover(signed_digest, 1) != word(PAYER), "Wrong parity matched")
    _, changed_digest = digest(9999)
    require(changed_digest != signed_digest and recover(changed_digest, 0) != word(PAYER),
            "Changed amount matched")
    require(rpc(name, "eth_blockNumber", []) == height and
            rpc(name, "eth_getCode", [ORACLE, "latest"]) == "0x",
            "Read-only execution unexpectedly changed chain state")
    print("Isolated Base-identity EVM: domain, struct hash, digest, recovery and negative cases matched.")


def main():
    if len(sys.argv) != 2:
        return 2
    try:
        for case in ("valid", "signature"):
            subprocess.run([sys.argv[1], case], check=True, timeout=15)
        with_node("onchain-sdk-x402-read-", check_node, chain_id=CHAIN)
    except (RuntimeError, subprocess.SubprocessError, ValueError) as error:
        print(f"Local x402 EVM test failed: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
