"""Verify an explicitly provisioned OpenSSL < 3.5 is rejected, not silently replaced.

Run with a complete installed SDK exposing both HTTPS and WSS. This test
configures only; it neither installs dependencies nor loads the old runtime.
"""
import argparse
from pathlib import Path
import subprocess
import tempfile


def reject(command, expected):
    result = subprocess.run(command, capture_output=True, text=True, timeout=90)
    output = result.stdout + result.stderr
    if result.returncode == 0 or expected not in output:
        raise SystemExit(f"Expected rejection containing {expected!r}:\n{output}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sdk-prefix", required=True, type=Path)
    parser.add_argument("--boost-prefix", required=True, type=Path)
    parser.add_argument("--old-openssl-prefix", required=True, type=Path)
    parser.add_argument("--compiler", required=True)
    parser.add_argument("--work", required=True, type=Path)
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[1]
    sdk = args.sdk_prefix.resolve(strict=True)
    boost = args.boost_prefix.resolve(strict=True)
    old = args.old_openssl_prefix.resolve(strict=True)
    work = args.work.resolve(strict=True)
    common = ["-G", "Ninja", "-DCMAKE_BUILD_TYPE=Debug",
              f"-DCMAKE_CXX_COMPILER={args.compiler}"]
    with tempfile.TemporaryDirectory(prefix="openssl-floor-", dir=work) as temporary:
        scratch = Path(temporary)
        for component in ("https", "wss"):
            reject(["cmake", "-S", str(root), "-B", str(scratch / f"source-{component}"),
                    *common, f"-DONCHAIN_ENABLE_EXPERIMENTAL_{component.upper()}=ON",
                    f"-DONCHAIN_HTTPS_BOOST_PREFIX={boost}",
                    f"-DONCHAIN_HTTPS_OPENSSL_PREFIX={old}"],
                   "required is at least \"3.5\"")
            reject(["cmake", "-S", str(root / "tests/consumer" / component),
                    "-B", str(scratch / f"installed-{component}"), *common,
                    f"-DCMAKE_PREFIX_PATH={sdk}", f"-DOnchainBaseSdk_HTTPS_BOOST_PREFIX={boost}",
                    f"-DOnchainBaseSdk_HTTPS_OPENSSL_PREFIX={old}"],
                   "HTTPS/WSS requires OpenSSL 3.5 or newer")
            print(f"{component}: source and installed OpenSSL version-floor rejection PASS")


if __name__ == "__main__":
    main()
