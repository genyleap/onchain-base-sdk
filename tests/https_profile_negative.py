"""Reject incorrect HTTPS architecture/profile and explicit provider selection."""
import argparse
import subprocess
import sys
from pathlib import Path

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("build", type=Path)
parser.add_argument("prefix", type=Path)
parser.add_argument("compiler")
parser.add_argument("other_profiles", nargs="*")
parser.add_argument("--config", choices=["Debug", "Release", "RelWithDebInfo", "MinSizeRel"],
                    default="Debug")
args = parser.parse_args()
other_profiles = [item for profile in args.other_profiles for item in ("--profile", profile)]
build, prefix, compiler = str(args.build.resolve()), str(args.prefix.resolve()), args.compiler
scratch = Path(build) / "negative-https-configurations" / args.config


def reject(command, expected, required=()):
    result = subprocess.run(command, capture_output=True, text=True, timeout=60)
    output = result.stdout + result.stderr
    if result.returncode == 0 or expected not in output or not all(item in output for item in required):
        raise SystemExit(f"Expected failure containing {expected!r}:\n{output}")


reject([sys.executable, str(root / "scripts/check-build-architecture.py"),
        str(root / "architecture.json"), build, "--config", args.config, *other_profiles],
       "Disabled profile target present: onchain_https")
common = ["-G", "Ninja", f"-DCMAKE_BUILD_TYPE={args.config}", f"-DCMAKE_CXX_COMPILER={compiler}"]
reject(["cmake", "-S", str(root), "-B", str(scratch / "build-missing-prefix"), *common,
        "-DONCHAIN_ENABLE_EXPERIMENTAL_HTTPS=ON", "-DONCHAIN_HTTPS_BOOST_PREFIX=",
        "-DONCHAIN_HTTPS_OPENSSL_PREFIX="], "requires explicit Boost and OpenSSL prefixes")
reject(["cmake", "-S", str(root / "tests/consumer/https"),
        "-B", str(scratch / "consumer-missing-prefix"), *common,
        f"-DCMAKE_PREFIX_PATH={prefix}", "-DOnchainBaseSdk_HTTPS_BOOST_PREFIX=",
        "-DOnchainBaseSdk_HTTPS_OPENSSL_PREFIX="], "OnchainBaseSdk_FOUND", ("Found package configuration file:", prefix))
print("HTTPS disabled-profile mismatch and missing explicit prefixes rejected.")
