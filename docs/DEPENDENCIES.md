# Dependency qualification

The core, RLP, ABI and ABI Aggregate remain independently consumable without external runtime dependencies. The candidate lock in [dependencies.json](../dependencies.json) records exact release tag objects and peeled commits observed via git ls-remote on 2026-12-11, not a claim of cryptographic source verification or production approval.

## Selected candidates

- OpenSSL 3.5.10 (Apache-2.0), released 2026-12-01. The 3.5 LTS line is supported until 2030-04-08 and documents KECCAK-256. Use the exact EVP digest name and golden vectors; never substitute SHA3-256 or a KMAC digest. OpenSSL 3.0.13 on this host failed runtime vectors. Source build of the newer version is currently blocked by the restricted Remote Operations command policy (perl and make denied even for version queries). No system install, permission change, or workaround was attempted.
- bitcoin-core/libsecp256k1 0.8.0 (MIT), released 2026-08-03. Official tag/peeled commit matched the lock; clone in the ignored build tree matched the exact commit and tag object. Local git verify-tag returned "No public key" for maintainer fingerprint 6A8F9C266528E25AEB1D7731C2371D91CB716EA7. The source release is a pinned test candidate only until provenance is independently verified. Do not treat a matching SHA or successful tests as proof of authenticity. No untrusted key was imported.

References:
- https://www.openssl-library.org/source/
- https://www.openssl-library.org/news/openssl-3.5-notes/
- https://docs.openssl.org/3.5/man7/EVP_MD-KECCAK/
- https://www.openssl-library.org/source/license/
- https://github.com/bitcoin-core/secp256k1/releases/tag/v0.8.0
- https://github.com/bitcoin-core/secp256k1/blob/v0.8.0/COPYING

## Reproduction (local qualification only)

Obtain the exact source by explicit, authorized action, compare full tag and commit IDs, verify release signature using independently trusted maintainer keys, and review licenses. Build only in an isolated project-owned directory. The secp candidate was configured as a static PIC library with recovery enabled, other optional modules disabled, and upstream tests enabled (constant-time Valgrind tests unavailable). Do not alter system crypto libraries.

```sh
cmake -S build/secp256k1-v0.8.0 -B build/secp256k1-v0.8.0-build -G Ninja \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=/usr/bin/clang-23 \
  -DCMAKE_POSITION_INDEPENDENT_CODE=ON -DBUILD_SHARED_LIBS=OFF \
  -DSECP256K1_INSTALL=ON -DSECP256K1_ENABLE_MODULE_RECOVERY=ON \
  -DSECP256K1_ENABLE_MODULE_ECDH=OFF -DSECP256K1_ENABLE_MODULE_EXTRAKEYS=OFF \
  -DSECP256K1_ENABLE_MODULE_SCHNORRSIG=OFF -DSECP256K1_ENABLE_MODULE_MUSIG=OFF \
  -DSECP256K1_ENABLE_MODULE_ELLSWIFT=OFF -DSECP256K1_ENABLE_MODULE_SILENTPAYMENTS=OFF \
  -DSECP256K1_BUILD_BENCHMARK=OFF -DSECP256K1_BUILD_TESTS=ON \
  -DSECP256K1_BUILD_EXHAUSTIVE_TESTS=ON -DSECP256K1_BUILD_CTIME_TESTS=OFF
cmake --build build/secp256k1-v0.8.0-build --parallel 1
ctest --test-dir build/secp256k1-v0.8.0-build --timeout 120 --output-on-failure --no-tests=error
cmake --install build/secp256k1-v0.8.0-build --prefix "$PWD/build/secp256k1-v0.8.0-prefix"
cmake -S tests/providers -B build/providers-pinned -G Ninja \
  -DCMAKE_CXX_COMPILER=/usr/bin/clang++-23 \
  -DONCHAIN_SECP_PREFIX="$PWD/build/secp256k1-v0.8.0-prefix"
```

The final probe must use a fresh build directory. Pinned mode selects exactly the 0.8.0 installed CMake package; host discovery is diagnostic only. Observed: isolated secp256k1 build completed all 10 steps; upstream CTest 129/129 passed (84.73 s), including exhaustive and ECDSA recovery cases. Installed exact-version CMake package probe passed verification/recovery vectors. Host OpenSSL Keccak probe remains unqualified. Neither provider is bundled into the SDK or made a runtime dependency in this increment. Signature provenance, Keccak, wrapper security review, cross-platform qualification and notices for any eventual redistribution remain separate gates.

## Standalone Keccak alternative (candidate)

ethash::keccak 1.1.0 from chfast/ethash, Apache-2.0, tag v1.1.0 dated 2025-02-13, exact tag object a21b7f86a16d5d98a49ba26d221b5a2b00c729e3 and peeled commit 83bd5ad51acf7d7fdba215347cc805d51a194d2b. Latest release tag observed via git ls-remote --tags on 2026-12-11. Evmone documents use of ethash for its KECCAK256 instruction; this is adoption evidence, not a security audit or maintenance guarantee. Source clone matched both IDs and was clean. git verify-tag returned No public key (observed signer fingerprint 99F3A1AAEDC023D324471CC97A0C037434FE77EF). Independent signature provenance is NOT VERIFIED; no keys imported. No change to the pinned OpenSSL candidate for future TLS.

The upstream CMake project supports a standalone Keccak build. No proof-of-work or global-context target built, no dependency fetch or system installation. Upstream ETHASH_TESTING was disabled to avoid Hunter dependency fetching; upstream test suite NOT RUN. The SDK uses independent known-answer vectors (empty/abc, full ERC-20 transfer signature digest, external numeric-pattern multi-block and unaligned one-byte vectors, end-to-end address recovery). Sources: https://github.com/chfast/ethash/tree/v1.1.0, https://github.com/ipsilon/evmone, https://github.com/noir-lang/keccak256/blob/main/src/keccak256/tests.nr. No external cryptography/security review claimed.

```sh
cmake -S build/ethash-v1.1.0 -B build/ethash-v1.1.0-build -G Ninja \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=/usr/bin/clang-23 \
  -DCMAKE_CXX_COMPILER=/usr/bin/clang++-23 -DCMAKE_POSITION_INDEPENDENT_CODE=ON \
  -DBUILD_SHARED_LIBS=OFF -DETHASH_BUILD_ETHASH=OFF \
  -DETHASH_TESTING=OFF -DETHASH_INSTALL_CMAKE_CONFIG=ON
cmake --build build/ethash-v1.1.0-build --parallel 1
cmake --install build/ethash-v1.1.0-build --prefix "$PWD/build/ethash-v1.1.0-prefix"
```

Both candidate adapters are opt-in via explicit package prefixes, not production-approved or automatically selected. Their source/binaries are not included in the SDK repository. Complete attribution/notices and provenance/security review before redistribution.
