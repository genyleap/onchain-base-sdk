"""Reject missing explicit WSS provider prefixes and disabled profile."""
import subprocess
import sys
from pathlib import Path

root = Path(__file__).resolve().parents[1]
build, prefix, compiler = sys.argv[1:4]
other_profiles = [item for profile in sys.argv[4:] for item in ('--profile', profile)]
scratch = Path(build).resolve() / "negative-wss-configurations"


def reject(command, expected):
    result = subprocess.run(command, capture_output=True, text=True, timeout=60)
    output = result.stdout + result.stderr
    if result.returncode == 0 or expected not in output:
        raise SystemExit(f"Expected failure containing {expected!r}:\n{output}")


reject([sys.executable, str(root / "scripts/check-build-architecture.py"),
        str(root / "architecture.json"), build, "--config", "Debug", *other_profiles],
       "Disabled profile target present: onchain_wss")
common = ["-G", "Ninja", "-DCMAKE_BUILD_TYPE=Debug", f"-DCMAKE_CXX_COMPILER={compiler}"]
reject(["cmake", "-S", str(root), "-B", str(scratch / "build-missing-prefix"), *common,
        "-DONCHAIN_ENABLE_EXPERIMENTAL_WSS=ON", "-DONCHAIN_HTTPS_BOOST_PREFIX=",
        "-DONCHAIN_HTTPS_OPENSSL_PREFIX="], "requires explicit Boost and OpenSSL prefixes")
reject(["cmake", "-S", str(root / "tests/consumer/wss"), "-B", str(scratch / "consumer"),
        *common, f"-DCMAKE_PREFIX_PATH={prefix}", "-DOnchainBaseSdk_HTTPS_BOOST_PREFIX=",
        "-DOnchainBaseSdk_HTTPS_OPENSSL_PREFIX="], "OnchainBaseSdk_FOUND")
print("WSS disabled profile and missing prefixes rejected.")
