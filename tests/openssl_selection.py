"""Configure-only regression for parent projects with existing OpenSSL targets.

Use two locally installed, explicitly selected providers. No old library
is executed. The fixture never modifies the host or the SDK installation.
"""
import argparse
from pathlib import Path
import subprocess
import tempfile


PROJECT = """
cmake_minimum_required(VERSION 4.5)
project(OnchainOpenSSLSelectionFixture LANGUAGES CXX)
set(OPENSSL_ROOT_DIR "${PRELOAD_PREFIX}")
find_package(OpenSSL REQUIRED MODULE COMPONENTS SSL Crypto)
if(EXPECT_MISMATCH AND NOT OpenSSL_VERSION VERSION_LESS "3.5")
    message(FATAL_ERROR "Fixture requires an old preload")
endif()
if(NOT EXPECT_MISMATCH AND OpenSSL_VERSION VERSION_LESS "3.5")
    message(FATAL_ERROR "Fixture requires a compatible preload")
endif()
# In this Linux fixture, supply the independently selected new provider
# explicitly instead of relying on any previous CMake discovery cache.
set(OPENSSL_INCLUDE_DIR "${SELECTED_PREFIX}/include" CACHE PATH "" FORCE)
set(OPENSSL_SSL_LIBRARY "${SELECTED_PREFIX}/lib/libssl.so" CACHE FILEPATH "" FORCE)
set(OPENSSL_CRYPTO_LIBRARY "${SELECTED_PREFIX}/lib/libcrypto.so" CACHE FILEPATH "" FORCE)
set(OPENSSL_ROOT_DIR "${SELECTED_PREFIX}")
find_package(OpenSSL 3.5 REQUIRED MODULE COMPONENTS SSL Crypto)
if(TEST_SOURCE)
    set(BUILD_TESTING OFF CACHE BOOL "" FORCE)
    set(ONCHAIN_ENABLE_EXPERIMENTAL_HTTPS ON CACHE BOOL "" FORCE)
    set(ONCHAIN_ENABLE_EXPERIMENTAL_WSS ON CACHE BOOL "" FORCE)
    set(ONCHAIN_HTTPS_BOOST_PREFIX "${BOOST_PREFIX}" CACHE PATH "" FORCE)
    set(ONCHAIN_HTTPS_OPENSSL_PREFIX "${SELECTED_PREFIX}" CACHE PATH "" FORCE)
    add_subdirectory("${SDK_SOURCE}" sdk)
else()
    set(OnchainBaseSdk_HTTPS_BOOST_PREFIX "${BOOST_PREFIX}")
    set(OnchainBaseSdk_HTTPS_OPENSSL_PREFIX "${SELECTED_PREFIX}")
    find_package(OnchainBaseSdk 0.1.0 EXACT CONFIG REQUIRED COMPONENTS Https Wss)
endif()
if(NOT TARGET OnchainBaseSdk::Https OR NOT TARGET OnchainBaseSdk::Wss)
    message(FATAL_ERROR "Expected both network targets")
endif()
"""


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("sdk-prefix", "boost-prefix", "old-openssl-prefix",
                 "new-openssl-prefix", "work"):
        parser.add_argument("--" + name, required=True, type=Path)
    parser.add_argument("--compiler", required=True)
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[1]
    selected = args.new_openssl_prefix.resolve(strict=True)
    old = args.old_openssl_prefix.resolve(strict=True)
    if selected == old:
        raise SystemExit("Select two distinct provider prefixes")
    for file in ("include/openssl/opensslv.h", "lib/libssl.so", "lib/libcrypto.so"):
        if not (selected / file).is_file():
            raise SystemExit("Fixture requires a Linux provider with include/ and lib/: " + file)
    with tempfile.TemporaryDirectory(prefix="openssl-selection-", dir=args.work.resolve(strict=True)) as tmp:
        scratch = Path(tmp)
        (scratch / "CMakeLists.txt").write_text(PROJECT, encoding="utf-8")
        for source in (True, False):
            for mismatch in (False, True):
                label = ("source" if source else "installed") + ("-mismatch" if mismatch else "-match")
                command = ["cmake", "-S", str(scratch), "-B", str(scratch / label),
                           "-G", "Ninja", "-DCMAKE_BUILD_TYPE=Debug",
                           f"-DCMAKE_CXX_COMPILER={args.compiler}",
                           f"-DCMAKE_PREFIX_PATH={args.sdk_prefix.resolve(strict=True)}",
                           f"-DSDK_SOURCE={root}", f"-DBOOST_PREFIX={args.boost_prefix.resolve(strict=True)}",
                           f"-DPRELOAD_PREFIX={old if mismatch else selected}",
                           f"-DSELECTED_PREFIX={selected}", f"-DTEST_SOURCE={'ON' if source else 'OFF'}",
                           f"-DEXPECT_MISMATCH={'ON' if mismatch else 'OFF'}"]
                result = subprocess.run(command, capture_output=True, text=True, timeout=90)
                output = result.stdout + result.stderr
                diagnostic = "OpenSSL imported targets do not match the explicit provider"
                if mismatch:
                    if result.returncode == 0 or diagnostic not in " ".join(output.split()):
                        raise SystemExit(f"{label}: expected causal rejection:\n{output}")
                elif result.returncode != 0:
                    raise SystemExit(f"{label}: expected successful configure:\n{output}")
                print(f"{label}: PASS")


if __name__ == "__main__":
    main()
