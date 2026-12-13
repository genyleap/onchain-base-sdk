"""Exercise optional RpcCodec selection and disabled-profile checks."""
import json
import subprocess
import sys
from pathlib import Path

root = Path(__file__).resolve().parents[1]
enabled_build, prefix, compiler = sys.argv[1:]
enabled_build = str(Path(enabled_build).resolve())
prefix = str(Path(prefix).resolve())
scratch = Path(enabled_build) / "negative-rpc-configurations"


def reject(command, expected, required=()):
    result = subprocess.run(command, capture_output=True, text=True, timeout=60)
    output = result.stdout + result.stderr
    matched = (expected in output if isinstance(expected, str)
               else any(message in output.splitlines() for message in expected))
    if result.returncode == 0 or not matched or not all(item in output for item in required):
        raise SystemExit(f"Expected failure containing {expected!r}:\n{output}")


rpc_targets = json.loads((root / "architecture.json").read_text())["optional_profiles"]["rpc"]
reject([sys.executable, str(root / "scripts/check-build-architecture.py"),
        str(root / "architecture.json"), enabled_build, "--config", "Debug"],
       tuple(f"NOT VERIFIED: Disabled profile target present: {target}" for target in rpc_targets))
common = ["-G", "Ninja", "-DCMAKE_BUILD_TYPE=Debug", f"-DCMAKE_CXX_COMPILER={compiler}"]
reject(["cmake", "-S", str(root), "-B", str(scratch / "build-missing-prefix"), *common,
        "-DONCHAIN_ENABLE_EXPERIMENTAL_RPC=ON", "-DONCHAIN_BOOST_JSON_PREFIX="],
       "requires an explicit installed Boost prefix")
reject(["cmake", "-S", str(root / "tests/consumer/rpc"), "-B", str(scratch / "consumer"), *common,
        f"-DCMAKE_PREFIX_PATH={prefix}", "-DOnchainBaseSdk_BOOST_JSON_PREFIX="],
       "OnchainBaseSdk_FOUND", ("Found package configuration file:", prefix))
reject(["cmake", "-S", str(root / "tests/consumer/x402-json"),
        "-B", str(scratch / "x402-consumer"), *common,
        f"-DCMAKE_PREFIX_PATH={prefix}", "-DOnchainBaseSdk_BOOST_JSON_PREFIX="],
       "OnchainBaseSdk_FOUND", ("Found package configuration file:", prefix))
print("RPC/JSON disabled-profile mismatch and missing explicit prefixes rejected.")
