#!/usr/bin/env python3
"""Rebuild deterministic local EVM token fixtures with pinned solcjs and OpenZeppelin."""

from __future__ import annotations

import argparse
import hashlib
import json
import subprocess
import sys
import tempfile
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
CONTRACTS = ROOT / "tests" / "fixtures" / "contracts"
NAMES = (
    "TestERC721",
    "TestERC1155",
    "AcceptingTokenReceiver",
    "RejectingTokenReceiver",
    "OpenZeppelinERC721Fixture",
    "OpenZeppelinERC1155Fixture",
    "OpenZeppelinERC20Fixture",
    "TestX402Authorization",
    "V4ReviewHookFixture",
    "V4DynamicReviewHookFixture",
)
RUNTIME_ONLY_NAMES = {"V4ReviewHookFixture", "V4DynamicReviewHookFixture"}
OPENZEPPELIN_NAMES = {
    "OpenZeppelinERC20Fixture",
    "OpenZeppelinERC721Fixture",
    "OpenZeppelinERC1155Fixture",
}
OPENZEPPELIN_VERSION = "5.2.0"
OPENZEPPELIN_SOURCES_SHA256 = "ef3e63e6d36a9551c347dd5d54fe32393d4916dcfc209a7db36616abe25efb4b"
SOLC_VERSION = "0.8.30+commit.73712a01.Emscripten.clang"
BASE_SETTINGS = {
    "optimizer": {"enabled": True, "runs": 200},
    "metadata": {"bytecodeHash": "none"},
    "evmVersion": "cancun",
}


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--solcjs",
        required=True,
        type=Path,
        help="path to solc 0.8.30 solc.js from the npm solc package",
    )
    parser.add_argument(
        "--openzeppelin-root",
        type=Path,
        help="root of the pinned @openzeppelin/contracts 5.2.0 npm package (defaults to the package beside solc)",
    )
    parser.add_argument("--check", action="store_true",
                        help="compare rebuilt artifacts without modifying any fixture")
    args = parser.parse_args()
    if not args.solcjs.is_file():
        parser.error(f"solcjs does not exist: {args.solcjs}")
    if args.openzeppelin_root is None:
        args.openzeppelin_root = args.solcjs.resolve().parent.parent / "@openzeppelin" / "contracts"
    if not args.openzeppelin_root.is_dir():
        parser.error(f"OpenZeppelin contracts package does not exist: {args.openzeppelin_root}")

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

        package = json.loads((args.openzeppelin_root / "package.json").read_text(encoding="utf-8"))
        if package.get("version") != OPENZEPPELIN_VERSION:
            raise RuntimeError(
                f"expected @openzeppelin/contracts {OPENZEPPELIN_VERSION}, "
                f"got {package.get('version')}"
            )

        sources = {
            f"{name}.sol": {
                "content": (CONTRACTS / f"{name}.sol").read_text(encoding="utf-8")
            }
            for name in NAMES
        }
        openzeppelin_digest = hashlib.sha256()
        for path in sorted(args.openzeppelin_root.rglob("*.sol")):
            relative = path.relative_to(args.openzeppelin_root).as_posix()
            openzeppelin_digest.update(relative.encode("utf-8"))
            openzeppelin_digest.update(b"\0")
            source = path.read_bytes()
            openzeppelin_digest.update(source)
            openzeppelin_digest.update(b"\0")
            sources[f"@openzeppelin/contracts/{relative}"] = {
                "content": source.decode("utf-8")
            }
        openzeppelin_sources_sha256 = openzeppelin_digest.hexdigest()
        if openzeppelin_sources_sha256 != OPENZEPPELIN_SOURCES_SHA256:
            raise RuntimeError("OpenZeppelin Solidity source digest does not match the pinned fixture input")

        output_selection = {
            f"{name}.sol": {
                name: ["abi", "evm.bytecode.object", "evm.deployedBytecode.object"]
            }
            for name in NAMES
        }
        settings = {
            **BASE_SETTINGS,
            "outputSelection": output_selection,
        }
        standard_input = {
            "language": "Solidity",
            "sources": sources,
            "settings": settings,
        }
        with (
            tempfile.TemporaryFile(mode="w+t", encoding="utf-8") as input_file,
            tempfile.TemporaryFile(mode="w+t", encoding="utf-8") as output_file,
        ):
            json.dump(standard_input, input_file)
            input_file.seek(0)
            process = subprocess.run(
                ["node", str(args.solcjs), "--standard-json"],
                stdin=input_file,
                stdout=output_file,
                stderr=subprocess.PIPE,
                check=False,
                text=True,
                timeout=120,
            )
            output_file.seek(0)
            stdout = output_file.read()
        if process.returncode != 0:
            raise RuntimeError(process.stderr or stdout)
        start = stdout.find("{")
        if start < 0:
            raise RuntimeError(f"solc returned no JSON: {stdout[:1000]!r}")
        output = json.loads(stdout[start:])
        errors = [
            entry for entry in output.get("errors", [])
            if entry.get("severity") == "error"
        ]
        if errors:
            raise RuntimeError(
                "\n".join(entry.get("formattedMessage", str(entry)) for entry in errors)
            )

        mismatches = []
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
                "optimizer": BASE_SETTINGS["optimizer"],
                "evmVersion": BASE_SETTINGS["evmVersion"],
                "abi": contract["abi"],
                "bytecode": "0x" + bytecode,
                "deployedBytecode": "0x" + deployed,
            }
            if name in OPENZEPPELIN_NAMES:
                artifact["openzeppelinVersion"] = OPENZEPPELIN_VERSION
                artifact["openzeppelinSourcesSha256"] = openzeppelin_sources_sha256
            if name in RUNTIME_ONLY_NAMES:
                artifact["runtimeSha256"] = artifact.pop("runtimeBytecodeSha256")
                del artifact["creationBytecodeSha256"]
                del artifact["bytecode"]
            path = CONTRACTS / f"{name}.json"
            if args.check:
                existing = json.loads(path.read_text(encoding="utf-8"))
                if existing != artifact:
                    mismatches.append(name)
                    print(f"{name}: MISMATCH", file=sys.stderr)
                    continue
            else:
                path.write_text(json.dumps(artifact, indent=2) + "\n", encoding="utf-8")
            print(
                f"{name}: ABI entries={len(contract['abi'])}, "
                f"creation={len(bytecode) // 2} bytes, runtime={len(deployed) // 2} bytes"
                + (" PASS" if args.check else "")
            )
        if args.check:
            print(f"Fixture reproduction {len(NAMES)-len(mismatches)}/{len(NAMES)}", flush=True)
            if mismatches:
                raise RuntimeError("Fixture reproduction mismatch: " + ", ".join(mismatches))
    except (OSError, json.JSONDecodeError, subprocess.SubprocessError, RuntimeError) as error:
        print(f"compile_test_contract_fixtures: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
