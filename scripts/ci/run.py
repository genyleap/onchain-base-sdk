"""Reproducible CI entry points. No implicit system provisioning or release."""
import argparse
import json
import os
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
LOCK = json.loads((ROOT / "dependencies.json").read_text(encoding="utf-8"))
PROVIDERS = {p["name"]: p for p in LOCK["providers"]}


def run(*args, env=None):
    print("+", " ".join(map(str, args)), flush=True)
    subprocess.run(list(map(str, args)), cwd=ROOT, env=env, check=True)


def capture(*args, env=None):
    return subprocess.check_output(list(map(str, args)), cwd=ROOT, env=env,
                                   text=True).strip()


def checkout(name, dest):
    entry = PROVIDERS[name]
    if not dest.exists():
        run("git", "clone", "--depth", "1", "--branch", entry["tag"],
            entry["source"], dest)
    if (capture("git", "-C", dest, "rev-parse", "HEAD") != entry["commit"] or
            capture("git", "-C", dest, "rev-parse", "refs/tags/" + entry["tag"]) != entry["tagObject"] or
            capture("git", "-C", dest, "status", "--porcelain")):
        raise SystemExit(f"Source pin/cleanliness mismatch: {name}")
    return entry


def configure(source, build, compiler, *options):
    run("cmake", "-E", "make_directory", build / ".cmake/api/v1/query")
    run("cmake", "-E", "touch", build / ".cmake/api/v1/query/codemodel-v2")
    run("cmake", "-S", source, "-B", build, "-G", "Ninja",
        "-DCMAKE_BUILD_TYPE=Debug", f"-DCMAKE_CXX_COMPILER={compiler}", *options)


def test(build, env=None):
    run("ctest", "--test-dir", build, "--output-on-failure", "--timeout", "120",
        "--no-tests=error", env=env)


def build_and_test(build, env=None):
    run("cmake", "--build", build, "--parallel", "2")
    test(build, env)


def baseline(work, compiler):
    build, prefix = work / "sdk", work / "prefix"
    configure(ROOT, build, compiler)
    build_and_test(build)
    run(sys.executable, "scripts/check-architecture.py", "architecture.json")
    run(sys.executable, "scripts/check-build-architecture.py", "architecture.json", build, "--config", "Debug")
    run(sys.executable, "tests/architecture_negative.py", build)
    run("cmake", "--install", build, "--prefix", prefix)
    consumer = work / "consumer"
    configure(ROOT / "tests/consumer", consumer, compiler, f"-DCMAKE_PREFIX_PATH={prefix}")
    build_and_test(consumer)


def native_platform(work, compiler, system, arch, profile):
    # The workspace must be fresh; no stale prefix or cached execution result.
    configure(ROOT / "tests/fixtures/native-platform", work / "platform-probe",
              compiler, f"-DONCHAIN_EXPECTED_SYSTEM={system}",
              f"-DONCHAIN_EXPECTED_ARCH={arch}")
    if profile == "preflight":
        print("Native process probe only; SDK platform qualification NOT VERIFIED")
        return
    if profile == "journal-native":
        journal_diagnostics(work, compiler, sanitizers=False)
    else:
        baseline(work, compiler)
    print(f"Native {system}/{arch} {profile}: build, tests and installed consumer PASS")


def journal_diagnostics(work, compiler, sanitizers=True):
    build, prefix = work / "sdk", work / "prefix"
    env = (dict(os.environ, ASAN_OPTIONS="detect_leaks=1:halt_on_error=1",
                UBSAN_OPTIONS="halt_on_error=1") if sanitizers else None)
    configure(ROOT, build, compiler, "-DONCHAIN_ENABLE_JOURNAL=ON",
              f"-DONCHAIN_ENABLE_SANITIZERS={'ON' if sanitizers else 'OFF'}")
    build_and_test(build, env)
    run(sys.executable, "scripts/check-build-architecture.py", "architecture.json", build,
        "--config", "Debug", "--profile", "journal")
    run(sys.executable, "scripts/check-architecture.py", "architecture.json")
    run(sys.executable, "tests/architecture_negative.py", build, "--profile", "journal")
    run("cmake", "--install", build, "--prefix", prefix)
    if list(prefix.rglob("journal_backend.cppm")):
        raise SystemExit("Private journal partition escaped into the installed package")
    configure(ROOT / "tests/consumer/journal", work / "journal-consumer", compiler,
              f"-DCMAKE_PREFIX_PATH={prefix}")
    build_and_test(work / "journal-consumer", env)
    configure(ROOT / "tests/consumer", work / "ordinary-consumer", compiler,
              f"-DCMAKE_PREFIX_PATH={prefix}")
    build_and_test(work / "ordinary-consumer", env)


def journal_rpc_diagnostics(work, compiler, boost_prefix):
    if not boost_prefix:
        raise SystemExit("Journal RPC diagnostics require an explicit installed Boost prefix")
    build, prefix = work / "sdk", work / "prefix"
    env = dict(os.environ, ASAN_OPTIONS="detect_leaks=1:halt_on_error=1",
               UBSAN_OPTIONS="halt_on_error=1")
    configure(ROOT, build, compiler, "-DONCHAIN_ENABLE_JOURNAL=ON",
              "-DONCHAIN_ENABLE_EXPERIMENTAL_RPC=ON",
              f"-DONCHAIN_BOOST_JSON_PREFIX={boost_prefix}",
              "-DONCHAIN_ENABLE_SANITIZERS=ON")
    build_and_test(build, env)
    run(sys.executable, "scripts/check-build-architecture.py", "architecture.json", build,
        "--config", "Debug", "--profile", "journal", "--profile", "rpc",
        "--profile", "journal_rpc")
    run("cmake", "--install", build, "--prefix", prefix)
    configure(ROOT / "tests/consumer/journal-rpc", work / "consumer", compiler,
              f"-DCMAKE_PREFIX_PATH={prefix}", f"-DOnchainBaseSdk_BOOST_JSON_PREFIX={boost_prefix}")
    build_and_test(work / "consumer", env)


def provenance(work):
    # Independently approved PUBLIC keys must be supplied by the repository owner.
    # The hosted verification status is not substituted for GPG verification.
    home = work / "gnupg"
    home.mkdir(mode=0o700, exist_ok=False)
    env = dict(os.environ, GNUPGHOME=str(home))
    for name, variable, fingerprint in (
        ("libsecp256k1", "SECP256K1_TRUSTED_PUBLIC_KEY", "6A8F9C266528E25AEB1D7731C2371D91CB716EA7"),
        ("ethash::keccak", "ETHASH_TRUSTED_PUBLIC_KEY", "99F3A1AAEDC023D324471CC97A0C037434FE77EF"),
    ):
        key = os.environ.get(variable)
        if not key:
            raise SystemExit(f"Missing independently approved public key: {variable}")
        # Do not print key material or interpolate it into a shell command.
        subprocess.run(["gpg", "--batch", "--import"], input=key, text=True,
                       env=env, check=True)
        source = work / ("secp" if name == "libsecp256k1" else "ethash")
        entry = checkout(name, source)
        result = subprocess.run(["git", "-C", str(source), "verify-tag", "--raw", entry["tag"]],
                                env=env, capture_output=True, text=True, check=True)
        valid = [line.split()[2] for line in result.stderr.splitlines()
                 if line.startswith("[GNUPG:] VALIDSIG ")]
        if valid != [fingerprint]:
            raise SystemExit(f"Unexpected verified signing fingerprint: {name}")
        print(f"Independent signature check PASS: {name} {fingerprint}")


def security(work, compiler, c_compiler):
    secp_source, keccak_source = work / "secp", work / "ethash"
    checkout("libsecp256k1", secp_source)
    checkout("ethash::keccak", keccak_source)
    flags = "-fsanitize=address,undefined -fno-omit-frame-pointer"
    native = ["-DCMAKE_BUILD_TYPE=RelWithDebInfo", f"-DCMAKE_C_COMPILER={c_compiler}",
              "-DCMAKE_POSITION_INDEPENDENT_CODE=ON", "-DBUILD_SHARED_LIBS=OFF",
              f"-DCMAKE_C_FLAGS={flags}", "-DCMAKE_EXE_LINKER_FLAGS=-fsanitize=address,undefined"]
    secp_build, secp_prefix = work / "secp-build", work / "secp-prefix"
    run("cmake", "-S", secp_source, "-B", secp_build, "-G", "Ninja", *native,
        "-DSECP256K1_INSTALL=ON", "-DSECP256K1_ENABLE_MODULE_RECOVERY=ON",
        *[f"-DSECP256K1_ENABLE_MODULE_{module}=OFF" for module in
          ("ECDH", "EXTRAKEYS", "SCHNORRSIG", "MUSIG", "ELLSWIFT", "SILENTPAYMENTS")],
        "-DSECP256K1_BUILD_BENCHMARK=OFF", "-DSECP256K1_BUILD_TESTS=OFF",
        "-DSECP256K1_BUILD_EXHAUSTIVE_TESTS=OFF", "-DSECP256K1_BUILD_CTIME_TESTS=OFF")
    run("cmake", "--build", secp_build, "--parallel", "2")
    run("cmake", "--install", secp_build, "--prefix", secp_prefix)
    keccak_build, keccak_prefix = work / "keccak-build", work / "keccak-prefix"
    run("cmake", "-S", keccak_source, "-B", keccak_build, "-G", "Ninja", *native,
        f"-DCMAKE_CXX_COMPILER={compiler}", "-DETHASH_BUILD_ETHASH=OFF",
        "-DETHASH_TESTING=OFF", "-DETHASH_INSTALL_CMAKE_CONFIG=ON")
    run("cmake", "--build", keccak_build, "--parallel", "2")
    run("cmake", "--install", keccak_build, "--prefix", keccak_prefix)
    options = ["-DONCHAIN_ENABLE_EXPERIMENTAL_SECP256K1=ON", f"-DONCHAIN_SECP_PREFIX={secp_prefix}",
               "-DONCHAIN_ENABLE_EXPERIMENTAL_KECCAK=ON", f"-DONCHAIN_KECCAK_PREFIX={keccak_prefix}"]
    env = dict(os.environ, ASAN_OPTIONS="detect_leaks=1:halt_on_error=1",
               UBSAN_OPTIONS="halt_on_error=1")
    build, prefix = work / "sdk", work / "prefix"
    configure(ROOT, build, compiler, *options, "-DONCHAIN_ENABLE_SANITIZERS=ON")
    build_and_test(build, env)
    run(sys.executable, "scripts/check-build-architecture.py", "architecture.json", build,
        "--config", "Debug", "--profile", "secp256k1", "--profile", "keccak",
        "--profile", "x402_crypto", "--profile", "siwe_crypto")
    run("cmake", "--install", build, "--prefix", prefix)
    replay = work / "replay"
    configure(ROOT / "tests/providers/upstream-keccak", replay, compiler,
              f"-DETHASH_SOURCE={keccak_source}", f"-DCMAKE_PREFIX_PATH={prefix}",
              f"-DOnchainBaseSdk_KECCAK_PREFIX={keccak_prefix}", "-DREPLAY_SANITIZERS=ON")
    build_and_test(replay, env)
    consumer = work / "crypto-consumer"
    configure(ROOT / "tests/consumer/crypto", consumer, compiler,
              f"-DCMAKE_PREFIX_PATH={prefix}", f"-DOnchainBaseSdk_SECP256K1_PREFIX={secp_prefix}",
              f"-DOnchainBaseSdk_KECCAK_PREFIX={keccak_prefix}")
    build_and_test(consumer, env)
    fuzz = work / "fuzz"
    configure(ROOT / "tests/fuzz", fuzz, compiler, *options)
    build_and_test(fuzz, env)


def rpc_diagnostics(work, compiler, boost_prefix):
    if not boost_prefix:
        raise SystemExit("RPC diagnostics require an explicit installed Boost prefix")
    options = ["-DONCHAIN_ENABLE_EXPERIMENTAL_RPC=ON",
               f"-DONCHAIN_BOOST_JSON_PREFIX={boost_prefix}"]
    env = dict(os.environ, ASAN_OPTIONS="detect_leaks=1:halt_on_error=1",
               UBSAN_OPTIONS="halt_on_error=1")
    build, prefix = work / "sdk", work / "prefix"
    configure(ROOT, build, compiler, *options, "-DONCHAIN_ENABLE_SANITIZERS=ON")
    build_and_test(build, env)
    run(sys.executable, "scripts/check-build-architecture.py", "architecture.json", build,
        "--config", "Debug", "--profile", "rpc")
    run(sys.executable, "tests/architecture_negative.py", build, "--profile", "rpc")
    run("cmake", "--install", build, "--prefix", prefix)
    run(sys.executable, "tests/rpc_profile_negative.py", build, prefix, compiler)
    consumer = work / "rpc-consumer"
    configure(ROOT / "tests/consumer/rpc", consumer, compiler,
              f"-DCMAKE_PREFIX_PATH={prefix}", f"-DOnchainBaseSdk_BOOST_JSON_PREFIX={boost_prefix}")
    build_and_test(consumer, env)
    client = work / "rpc-client-consumer"
    configure(ROOT / "tests/consumer/rpc-client", client, compiler,
              f"-DCMAKE_PREFIX_PATH={prefix}", f"-DOnchainBaseSdk_BOOST_JSON_PREFIX={boost_prefix}")
    build_and_test(client, env)
    ordinary = work / "ordinary-consumer"
    configure(ROOT / "tests/consumer", ordinary, compiler, f"-DCMAKE_PREFIX_PATH={prefix}")
    build_and_test(ordinary, env)
    fuzz = work / "fuzz"
    configure(ROOT / "tests/fuzz", fuzz, compiler, *options)
    run("cmake", "--build", fuzz, "--target", "fuzz_rpc", "--parallel", "2")
    run("ctest", "--test-dir", fuzz, "-R", "^fuzz.rpc$", "--output-on-failure",
        "--timeout", "120", "--no-tests=error", env=env)


def https_diagnostics(work, compiler, boost_prefix, openssl_prefix):
    if not boost_prefix or not openssl_prefix:
        raise SystemExit("HTTPS diagnostics require explicit installed provider prefixes")
    options = ["-DONCHAIN_ENABLE_EXPERIMENTAL_HTTPS=ON",
               "-DONCHAIN_ENABLE_EXPERIMENTAL_WSS=ON",
               f"-DONCHAIN_HTTPS_BOOST_PREFIX={boost_prefix}",
               f"-DONCHAIN_HTTPS_OPENSSL_PREFIX={openssl_prefix}",
               "-DONCHAIN_ENABLE_EXPERIMENTAL_RPC=ON",
               f"-DONCHAIN_BOOST_JSON_PREFIX={boost_prefix}"]
    env = dict(os.environ, ASAN_OPTIONS="detect_leaks=1:halt_on_error=1",
               UBSAN_OPTIONS="halt_on_error=1")
    build, prefix = work / "sdk", work / "prefix"
    configure(ROOT, build, compiler, *options, "-DONCHAIN_ENABLE_SANITIZERS=ON")
    build_and_test(build, env)
    run(sys.executable, "scripts/check-build-architecture.py", "architecture.json", build,
        "--config", "Debug", "--profile", "https", "--profile", "rpc", "--profile", "rpc_https",
        "--profile", "wss", "--profile", "rpc_wss")
    run(sys.executable, "tests/architecture_negative.py", build,
        "--profile", "https", "--profile", "rpc", "--profile", "rpc_https", "--profile", "wss", "--profile", "rpc_wss")
    run("cmake", "--install", build, "--prefix", prefix)
    run(sys.executable, "tests/https_profile_negative.py", build, prefix, compiler)
    run(sys.executable, "tests/wss_profile_negative.py", build, prefix, compiler,
        "https", "rpc", "rpc_https", "rpc_wss")
    consumer = work / "https-consumer"
    configure(ROOT / "tests/consumer/https", consumer, compiler,
              f"-DCMAKE_PREFIX_PATH={prefix}",
              f"-DOnchainBaseSdk_HTTPS_BOOST_PREFIX={boost_prefix}",
              f"-DOnchainBaseSdk_HTTPS_OPENSSL_PREFIX={openssl_prefix}")
    build_and_test(consumer, env)
    wss = work / "wss-consumer"
    configure(ROOT / "tests/consumer/wss", wss, compiler,
              f"-DCMAKE_PREFIX_PATH={prefix}",
              f"-DOnchainBaseSdk_HTTPS_BOOST_PREFIX={boost_prefix}",
              f"-DOnchainBaseSdk_HTTPS_OPENSSL_PREFIX={openssl_prefix}")
    build_and_test(wss, env)
    rpc_wss = work / "rpc-wss-consumer"
    configure(ROOT / "tests/consumer/rpc-wss", rpc_wss, compiler,
              f"-DCMAKE_PREFIX_PATH={prefix}",
              f"-DOnchainBaseSdk_BOOST_JSON_PREFIX={boost_prefix}",
              f"-DOnchainBaseSdk_HTTPS_BOOST_PREFIX={boost_prefix}",
              f"-DOnchainBaseSdk_HTTPS_OPENSSL_PREFIX={openssl_prefix}")
    build_and_test(rpc_wss, env)
    events_wss = work / "events-wss-consumer"
    configure(ROOT / "tests/consumer/events-wss", events_wss, compiler,
              f"-DCMAKE_PREFIX_PATH={prefix}",
              f"-DOnchainBaseSdk_BOOST_JSON_PREFIX={boost_prefix}",
              f"-DOnchainBaseSdk_HTTPS_BOOST_PREFIX={boost_prefix}",
              f"-DOnchainBaseSdk_HTTPS_OPENSSL_PREFIX={openssl_prefix}",
              "-DONCHAIN_FIXTURE_SANITIZERS=ON")
    build_and_test(events_wss, env)
    integration = work / "rpc-https-consumer"
    configure(ROOT / "tests/consumer/rpc-https", integration, compiler,
              f"-DCMAKE_PREFIX_PATH={prefix}",
              f"-DOnchainBaseSdk_BOOST_JSON_PREFIX={boost_prefix}",
              f"-DOnchainBaseSdk_HTTPS_BOOST_PREFIX={boost_prefix}",
              f"-DOnchainBaseSdk_HTTPS_OPENSSL_PREFIX={openssl_prefix}")
    build_and_test(integration, env)
    sepolia = work / "base-sepolia-consumer"
    configure(ROOT / "tests/consumer/base-sepolia", sepolia, compiler,
              f"-DCMAKE_PREFIX_PATH={prefix}",
              f"-DOnchainBaseSdk_BOOST_JSON_PREFIX={boost_prefix}",
              f"-DOnchainBaseSdk_HTTPS_BOOST_PREFIX={boost_prefix}",
              f"-DOnchainBaseSdk_HTTPS_OPENSSL_PREFIX={openssl_prefix}",
              "-DONCHAIN_RUN_LIVE_SEPOLIA=OFF")
    build_and_test(sepolia, env)
    sepolia_events = work / "base-sepolia-events-consumer"
    configure(ROOT / "tests/consumer/base-sepolia-events", sepolia_events, compiler,
              f"-DCMAKE_PREFIX_PATH={prefix}",
              f"-DOnchainBaseSdk_BOOST_JSON_PREFIX={boost_prefix}",
              f"-DOnchainBaseSdk_HTTPS_BOOST_PREFIX={boost_prefix}",
              f"-DOnchainBaseSdk_HTTPS_OPENSSL_PREFIX={openssl_prefix}",
              "-DONCHAIN_RUN_LIVE_SEPOLIA=OFF")
    build_and_test(sepolia_events, env)
    ordinary = work / "ordinary-consumer"
    configure(ROOT / "tests/consumer", ordinary, compiler, f"-DCMAKE_PREFIX_PATH={prefix}")
    build_and_test(ordinary, env)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("mode", choices=["baseline", "security", "provenance", "rpc", "https", "journal", "journal-native", "journal-rpc", "native-platform"])
    parser.add_argument("--target-system", choices=["Linux", "Darwin", "Windows"])
    parser.add_argument("--target-arch", choices=["x86_64", "arm64"])
    parser.add_argument("--platform-profile", choices=["preflight", "baseline", "journal-native"],
                        default="baseline")
    parser.add_argument("--work", type=Path, required=True)
    parser.add_argument("--cxx", default=os.environ.get("CXX", "clang++"))
    parser.add_argument("--cc", default=os.environ.get("CC", "clang"))
    parser.add_argument("--boost-prefix", type=Path)
    parser.add_argument("--openssl-prefix", type=Path)
    args = parser.parse_args()
    work = args.work.resolve()
    if args.mode == "native-platform":
        if not args.target_system or not args.target_arch:
            parser.error("native-platform requires --target-system and --target-arch")
        if work.exists() and (not work.is_dir() or any(work.iterdir())):
            parser.error("native-platform requires a fresh empty --work directory")
    elif args.target_system or args.target_arch or args.platform_profile != "baseline":
        parser.error("platform arguments require native-platform")
    work.mkdir(parents=True, exist_ok=True)
    if args.mode != "provenance":
        run("cmake", "--version")
        run("ninja", "--version")
        run(args.cxx, "--version")
    if args.mode == "native-platform":
        native_platform(work, args.cxx, args.target_system, args.target_arch,
                        args.platform_profile)
    elif args.mode == "baseline":
        baseline(work, args.cxx)
    elif args.mode == "journal":
        journal_diagnostics(work, args.cxx)
    elif args.mode == "journal-native":
        journal_diagnostics(work, args.cxx, sanitizers=False)
    elif args.mode == "journal-rpc":
        journal_rpc_diagnostics(work, args.cxx, args.boost_prefix)
    elif args.mode == "security":
        security(work, args.cxx, args.cc)
    elif args.mode == "rpc":
        rpc_diagnostics(work, args.cxx, args.boost_prefix)
    elif args.mode == "https":
        https_diagnostics(work, args.cxx, args.boost_prefix, args.openssl_prefix)
    else:
        provenance(work)
