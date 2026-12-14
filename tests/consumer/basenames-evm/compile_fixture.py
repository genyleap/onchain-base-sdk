"""Reproduce the synthetic read-only contract artifacts using pinned solcjs."""
import hashlib
import json
from pathlib import Path
import subprocess
import sys

SOURCE = Path(__file__).resolve().parents[2] / "fixtures/contracts/TestBasenames.sol"
NAMES = ("TestBasenamesRegistry", "TestBasenamesReverse", "TestBasenamesForward",
         "TestStandaloneReverseRegistrar")
VERSION = "0.8.30+commit.73712a01.Emscripten.clang"


def compile_fixture(compiler):
    version = subprocess.check_output(["node", compiler, "--version"], text=True, timeout=15).strip()
    if version != VERSION:
        raise RuntimeError("Unexpected compiler version")
    source = SOURCE.read_bytes()
    settings = {"optimizer": {"enabled": True, "runs": 200},
                "metadata": {"bytecodeHash": "none"}, "evmVersion": "cancun",
                "outputSelection": {"*": {"*": ["evm.deployedBytecode.object", "abi"]}}}
    request = {"language": "Solidity", "sources": {SOURCE.name: {"content": source.decode()}},
               "settings": settings}
    output = subprocess.run(["node", compiler, "--standard-json"], input=json.dumps(request),
                            capture_output=True, text=True, check=True, timeout=60).stdout
    result = json.loads(output[output.index("{"):])
    if any(e["severity"] == "error" for e in result.get("errors", [])):
        raise RuntimeError(result["errors"])
    contracts = {}
    for name in NAMES:
        item = result["contracts"][SOURCE.name][name]
        runtime = item["evm"]["deployedBytecode"]["object"]
        if not runtime:
            raise RuntimeError("Missing runtime")
        contracts[name] = {"abi": item["abi"], "runtime": "0x" + runtime,
                           "runtimeSha256": hashlib.sha256(bytes.fromhex(runtime)).hexdigest()}
    return {"compiler": VERSION, "sourceSha256": hashlib.sha256(source).hexdigest(),
            "settings": settings, "contracts": contracts}


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit(2)
    print(json.dumps(compile_fixture(sys.argv[1]), indent=2) + "\n", end="")
