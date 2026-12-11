"""Reject incorrect profile and component selection against actual built packages."""
import subprocess
import sys
from pathlib import Path

root = Path(__file__).resolve().parents[1]
default_build, enabled_build, default_prefix, enabled_prefix, provider, compiler = sys.argv[1:]
scratch = Path(enabled_build).resolve() / "negative-configurations"


def reject(command, expected):
    result = subprocess.run(command, capture_output=True, text=True, timeout=60)
    output = result.stdout + result.stderr
    if result.returncode == 0 or expected not in output:
        raise SystemExit(f"Expected failure containing {expected!r}:\n{output}")


checker = [sys.executable, str(root / "scripts/check-build-architecture.py"),
           str(root / "architecture.json")]
reject([*checker, enabled_build, "--config", "Debug"], "Disabled profile target present")
reject([*checker, default_build, "--config", "Debug", "--profile", "secp256k1"],
       "Missing compiler scan for onchain_secp256k1")

common = ["-G", "Ninja", "-DCMAKE_BUILD_TYPE=Debug", f"-DCMAKE_CXX_COMPILER={compiler}"]
consumer = str(root / "tests/consumer/secp256k1")
reject(["cmake", "-S", consumer, "-B", str(scratch / "default"), *common,
        f"-DCMAKE_PREFIX_PATH={default_prefix}", f"-DOnchainBaseSdk_SECP256K1_PREFIX={provider}"],
       "OnchainBaseSdk_FOUND")
reject(["cmake", "-S", consumer, "-B", str(scratch / "missing-prefix"), *common,
        f"-DCMAKE_PREFIX_PATH={enabled_prefix}", "-DOnchainBaseSdk_SECP256K1_PREFIX="],
       "OnchainBaseSdk_FOUND")
reject(["cmake", "-S", str(root), "-B", str(scratch / "build-missing-prefix"), *common,
        "-DONCHAIN_ENABLE_EXPERIMENTAL_SECP256K1=ON", "-DONCHAIN_SECP_PREFIX="],
       "requires an explicit installed provider prefix")

print("Optional profile mismatches, missing components and missing explicit prefix rejected.")
