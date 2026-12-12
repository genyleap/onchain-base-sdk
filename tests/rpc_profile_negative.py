"""Exercise optional RpcCodec selection and disabled-profile checks."""
import subprocess
import sys
from pathlib import Path

root = Path(__file__).resolve().parents[1]
enabled_build, prefix, compiler = sys.argv[1:]
scratch = Path(enabled_build).resolve() / "negative-rpc-configurations"


def reject(command, expected):
    result = subprocess.run(command, capture_output=True, text=True, timeout=60)
    output = result.stdout + result.stderr
    if result.returncode == 0 or expected not in output:
        raise SystemExit(f"Expected failure containing {expected!r}:\n{output}")


reject([sys.executable, str(root / "scripts/check-build-architecture.py"),
        str(root / "architecture.json"), enabled_build, "--config", "Debug"],
       "Disabled profile target present: onchain_events_rpc")
common = ["-G", "Ninja", "-DCMAKE_BUILD_TYPE=Debug", f"-DCMAKE_CXX_COMPILER={compiler}"]
reject(["cmake", "-S", str(root), "-B", str(scratch / "build-missing-prefix"), *common,
        "-DONCHAIN_ENABLE_EXPERIMENTAL_RPC=ON", "-DONCHAIN_BOOST_JSON_PREFIX="],
       "requires an explicit installed Boost prefix")
reject(["cmake", "-S", str(root / "tests/consumer/rpc"), "-B", str(scratch / "consumer"), *common,
        f"-DCMAKE_PREFIX_PATH={prefix}", "-DOnchainBaseSdk_BOOST_JSON_PREFIX="],
       "OnchainBaseSdk_FOUND")
print("RPC disabled-profile mismatch and missing explicit prefixes rejected.")
