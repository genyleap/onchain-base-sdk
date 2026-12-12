#!/usr/bin/env python3
"""Rebuild the checked-in, deterministic local EVM token fixtures with solcjs 0.8.30."""

from __future__ import annotations

import argparse
import hashlib
import json
import subprocess
import sys
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
CONTRACTS = ROOT / "tests" / "fixtures" / "contracts"
NAMES = ("TestERC721", "TestERC1155", "AcceptingTokenReceiver", "RejectingTokenReceiver")
SOLC_VERSION = "0.8.30+commit.73712a01.Emscripten.clang"
SETTINGS = {
    "optimizer": {"enabled": True, "runs": 200},
    "metadata": {"bytecodeHash": "none"},
    "evmVersion": "cancun",
    "outputSelection": {
        "*": {
            "*": ["abi", "evm.bytecode.object", "evm.deployedBytecode.object"]
        }
    },
}


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--solcjs",
        required=True,
        type=Path,
        help="path to solc 0.8.30 solc.js from the npm solc package",
    )
    args = parser.parse_args()
    if not args.solcjs.is_file():
        parser.error(f"solcjs does not exist: {args.solcjs}")

    try:
        version = subprocess.run(
            ["node", str(args.solcjs), "--version"],
            check=True,
            capture_output=True,
            text=True,
            timeout=15,
        ).stdout.strip()
        if version != SOLC_VERSION:
            raise RuntimeError(f"expected solc {SOLC_VERSION}, got {version}")

        sources = {
            f"{name}.sol": {
                "content": (CONTRACTS / f"{name}.sol").read_text(encoding="utf-8")
            }
            for name in NAMES
        }
        standard_input = {
            "language": "Solidity",
            "sources": sources,
            "settings": SETTINGS,
        }
        process = subprocess.run(
            ["node", str(args.solcjs), "--standard-json"],
            input=json.dumps(standard_input),
            check=False,
            capture_output=True,
            text=True,
            timeout=60,
        )
        if process.returncode != 0:
            raise RuntimeError(process.stderr or process.stdout)
        start = process.stdout.find("{")
        if start < 0:
            raise RuntimeError(f"solc returned no JSON: {process.stdout[:1000]!r}")
        output = json.loads(process.stdout[start:])
        errors = [
            entry for entry in output.get("errors", [])
            if entry.get("severity") == "error"
        ]
        if errors:
            raise RuntimeError(
                "\n".join(entry.get("formattedMessage", str(entry)) for entry in errors)
            )

        for name in NAMES:
            source_name = f"{name}.sol"
            contract = output["contracts"][source_name][name]
            bytecode = contract["evm"]["bytecode"]["object"]
            deployed = contract["evm"]["deployedBytecode"]["object"]
            if not bytecode or not deployed:
                raise RuntimeError(f"{name}: compiler emitted empty bytecode")
            source = sources[source_name]["content"].encode("utf-8")
            artifact = {
                "contractName": name,
                "compiler": "solc 0.8.30+commit.73712a01",
                "sourceSha256": hashlib.sha256(source).hexdigest(),
                "creationBytecodeSha256": hashlib.sha256(bytes.fromhex(bytecode)).hexdigest(),
                "runtimeBytecodeSha256": hashlib.sha256(bytes.fromhex(deployed)).hexdigest(),
                "optimizer": SETTINGS["optimizer"],
                "evmVersion": SETTINGS["evmVersion"],
                "abi": contract["abi"],
                "bytecode": "0x" + bytecode,
                "deployedBytecode": "0x" + deployed,
            }
            path = CONTRACTS / f"{name}.json"
            path.write_text(json.dumps(artifact, indent=2) + "\n", encoding="utf-8")
            print(
                f"{name}: ABI entries={len(contract['abi'])}, "
                f"creation={len(bytecode) // 2} bytes, runtime={len(deployed) // 2} bytes"
            )
    except (OSError, json.JSONDecodeError, subprocess.SubprocessError, RuntimeError) as error:
        print(f"compile_test_contract_fixtures: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
