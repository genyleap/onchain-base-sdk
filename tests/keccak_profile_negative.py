"""Verify Keccak optional component and profile mismatches on built packages."""
import subprocess
import sys
from pathlib import Path

root = Path(__file__).resolve().parents[1]
default_build, secp_build, keccak_build, combined_build, default_prefix, combined_prefix, provider, compiler = sys.argv[1:]
scratch = Path(combined_build).resolve() / "negative-keccak-configurations"


def reject(command, expected):
    result = subprocess.run(command, capture_output=True, text=True, timeout=60)
    output = result.stdout + result.stderr
    if result.returncode == 0 or expected not in output:
        raise SystemExit(f"Expected failure containing {expected!r}:\n{output}")


checker = [sys.executable, str(root / "scripts/check-build-architecture.py"),
           str(root / "architecture.json")]
reject([*checker, combined_build, "--config", "Debug", "--profile", "secp256k1"],
       "Disabled profile target present: onchain_keccak")
reject([*checker, combined_build, "--config", "Debug", "--profile", "keccak"],
       "Disabled profile target present: onchain_secp256k1")
reject([*checker, default_build, "--config", "Debug", "--profile", "keccak"],
       "Missing compiler scan for onchain_keccak")
reject([*checker, secp_build, "--config", "Debug", "--profile", "secp256k1", "--profile", "keccak"],
       "Missing compiler scan for onchain_keccak")
reject([*checker, keccak_build, "--config", "Debug", "--profile", "secp256k1", "--profile", "keccak"],
       "Missing compiler scan for onchain_secp256k1")

common = ["-G", "Ninja", "-DCMAKE_BUILD_TYPE=Debug", f"-DCMAKE_CXX_COMPILER={compiler}"]
consumer = str(root / "tests/consumer/keccak")
reject(["cmake", "-S", consumer, "-B", str(scratch / "default"), *common,
        f"-DCMAKE_PREFIX_PATH={default_prefix}", f"-DOnchainBaseSdk_KECCAK_PREFIX={provider}"],
       "OnchainBaseSdk_FOUND")
reject(["cmake", "-S", consumer, "-B", str(scratch / "missing-prefix"), *common,
        f"-DCMAKE_PREFIX_PATH={combined_prefix}", "-DOnchainBaseSdk_KECCAK_PREFIX="],
       "OnchainBaseSdk_FOUND")
reject(["cmake", "-S", str(root), "-B", str(scratch / "build-missing-prefix"), *common,
        "-DONCHAIN_ENABLE_EXPERIMENTAL_KECCAK=ON", "-DONCHAIN_KECCAK_PREFIX="],
       "requires an explicit installed provider prefix")

print("Keccak profile mismatches, absent component and missing explicit prefix rejected.")
