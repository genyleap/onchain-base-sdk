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

## Hosted tag verification and instrumented builds (2026-12-11)

Authenticated read-only GitHub REST tag-object queries returned verified=true, reason=valid for libsecp256k1 tag object 18f07c42218765cd46148d74d9fe575795f56dce (verified_at 2026-08-03T21:56:59Z) and ethash tag object a21b7f86a16d5d98a49ba26d221b5a2b00c729e3 (verified_at 2025-02-13T16:25:09Z). Both local source checkouts remained clean at the pinned peeled commits. These are hosted verification assertions, not independently reproduced GPG signature checks. The missing trusted keys and restricted GPG execution remain unresolved; no key import, permission change, or fallback source approval. Providers remain experimental.

Rebuilt both C libraries in separate RelWithDebInfo static PIC build trees using Clang 23.1.6 and -DCMAKE_C_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer". Same provider versions/options as above, except secp upstream tests disabled for this isolated instrumented archive (129/129 prior Release tests retained as separate evidence) and -DCMAKE_EXE_LINKER_FLAGS="-fsanitize=address,undefined". Installed into build/secp256k1-sanitized-prefix and build/ethash-sanitized-prefix. Observed compile flags in Ninja for all three secp C units and the Keccak C unit. No claim that inline assembly is instrumented or the external full suites ran under sanitizers. All 21 SDK tests passed with these instrumented archives; fuzz harnesses also linked them. No redistribution or production approval.

LeakSanitizer probe failed with five 10-second timeouts; diagnostic explicitly says ptrace appears blocked (seccomp possible), child signal 31. Do not loosen sandbox/ptrace policy to manufacture a pass. Repeat on an authorized compatible runner.

## Pinned upstream Keccak vector replay (2026-12-11)

The host has no GoogleTest headers or default CMake package. Rather than enable upstream Hunter dependency fetching, the independent test-only project tests/providers/upstream-keccak extracts the original 167 length-indexed Keccak-256/512 vector pairs from the clean pinned ethash checkout. The extractor verifies the exact commit and clean status, vector count/order and payload length; generated data stays in the ignored build tree, with upstream attribution. It does not modify the upstream source. The replay checks the installed SDK adapter and native 256/512 digests at eight byte offsets from an explicitly aligned buffer, plus native null-input and fixed-size entry point checks. It is not the original GoogleTest suite and does not exercise PoW or unrelated Ethash functionality.

```sh
cmake --install build/p01-full-sanitizer --prefix "$PWD/build/p01-full-sanitizer-prefix"
cmake -S tests/providers/upstream-keccak -B build/p01-upstream-keccak -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER=/usr/bin/clang++-23 \
  -DETHASH_SOURCE="$PWD/build/ethash-v1.1.0" \
  -DCMAKE_PREFIX_PATH="$PWD/build/p01-full-sanitizer-prefix" \
  -DOnchainBaseSdk_KECCAK_PREFIX="$PWD/build/ethash-sanitized-prefix" \
  -DREPLAY_SANITIZERS=ON
cmake --build build/p01-upstream-keccak --parallel 2
cmake -E env ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 \
  ctest --test-dir build/p01-upstream-keccak --timeout 30 -V --no-tests=error
```

Observed 4,012/4,012 checks and CTest 1/1 with instrumented SDK and native C archive. No new production dependency, automatic download, or system install. Independent source authenticity and leak qualification remain open; upstream full suite remains not run.

## JSON-RPC candidate (2026-12-11)

Host has /usr/include/boost/json.hpp, BOOST_LIB_VERSION 1_83 and libboost_json.so.1.83.0, exact installed Boost CMake config 1.83.0. Upstream JSON tag boost-1.83.0 observed at e084a2918cc121528bcf58e04d026f5cbb89e262; newer tag boost-1.92.0 observed at c57359dff379f278d7d5f8fa332d3dea684ba5fa. No source checkout, full transitive dependency lock, source/binary correspondence or independent verification claimed. BSL-1.0. Neither version approved for production. The installed older version is an explicit candidate to validate SAX capabilities and module/package boundaries. No installation on development host. A maintained full Boost candidate must be pinned and qualified before release.

```sh
cmake -S . -B build/p02-rpc -G Ninja -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_CXX_COMPILER=/usr/bin/clang++-23 \
  -DONCHAIN_ENABLE_EXPERIMENTAL_RPC=ON -DONCHAIN_BOOST_JSON_PREFIX=/usr
cmake --build build/p02-rpc --parallel 2
ctest --test-dir build/p02-rpc --timeout 20 --output-on-failure --no-tests=error
```

Explicit installed component uses COMPONENTS RpcCodec and OnchainBaseSdk_BOOST_JSON_PREFIX. SDK and instantiated SAX parser templates instrumented by SDK sanitizer/fuzz builds; prebuilt Boost library not instrumented. No mandatory dependency for regular consumers. See ADR-0012.

## Network provider capability probe (2026-12-11)

Installed Boost 1.83.0 headers include Asio SSL, Beast HTTP and WebSocket; OpenSSL 3.0.13 SSL/Crypto and Threads targets resolve. The standalone test-only CMake project tests/providers/network uses these observed host candidates, not new SDK dependencies.

```sh
cmake -S tests/providers/network -B build/p02-network-probe -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER=/usr/bin/clang++-23
cmake --build build/p02-network-probe --parallel 2
ctest --test-dir build/p02-network-probe --timeout 15 --output-on-failure --no-tests=error
```

Tests verify valid fixed-length/chunked HTTP messages and parser body/header limit rejection, TLS client minimum TLS 1.2, system trust-path setup, peer verification, SNI and expected hostname configuration, WebSocket maximum message setting, and exactly one cancelled Asio timer completion. No socket connection or TLS handshake occurs; certificate-chain/hostname rejection, real WebSocket read limits, cancellation during I/O and shutdown still need controlled integration tests. Host packages are not independently provenance-qualified; OpenSSL 3.5.10 remains the pinned release candidate, and Boost's maintained full dependency tree still needs selection/qualification. No provider installation or SDK export changes.

References: https://www.boost.org/latest/libs/beast/doc/html/beast/using_io/ssl_tls_certificate.html ; https://www.boost.org/latest/libs/beast/doc/html/beast/ref/boost__beast__http__basic_parser/body_limit.html ; https://docs.openssl.org/master/man3/SSL_CTX_set_min_proto_version/ .

## 2026-12-14 — Installed package inventory (ADR-0175)

At 7713357, added scripts/install_inventory.py and tests/test_install_inventory.py: deterministic versioned JSON file-set/SHA-256 inventory and current generated CMake static-export direct-link inventory, with exclusive output and exact retained-inventory verification. V2 standalone tool change; no production C++/CMake graph change, no fresh SDK build, no dependency or release. Final `python3 tests/test_install_inventory.py -v` PASS 14/14 (1.223 s). Existing Clang 23 RPC/Keccak/HTTPS Debug installed prefix and matching CMake manifest: generation and byte-for-byte check PASS, 185 files / 75,795,069 bytes / 54 targets / six external link names (Boost::headers, Boost::json, OpenSSL::Crypto, OpenSSL::SSL, Threads::Threads, ethash::keccak). Inventory SHA-256 9facc84d7f70ffd7cc74ac542d5bd6e4f36e2c85fe15ca3efabea178995a4033, retained locally in ignored build output, not committed or signed. Initial knowledge-contract invocation used the wrong working directory and failed to locate the script; rerun from exact pinned authority checkout PASS. Final diff check required before commit. No hosted CI. Inventory is supplementary supply-chain evidence, not a complete SBOM, version-resolution, vulnerability/license review, independent provenance, hostile concurrent filesystem defense or release acceptance. P10 remains dependency-blocked by P08/P09 and its own independent gates. Overall 8/12 accepted; no scope or denominator changes. Next eligible work: resolve outstanding native ENSIP-15 provisioning or platform qualification only with permitted toolchain paths; advance independent dependency/packaging evidence without waiving any gate.

## 2026-12-14 — Incomplete CycloneDX installed-package BOM (ADR-0176)

At e32b4f5, added scripts/install_sbom.py and tests/test_install_sbom.py, reusing exact retained inventory verification. V2 standalone tooling; no production build, API, module or dependency change. CycloneDX 1.6 JSON projection with explicit incomplete composition, SDK package version from installed CMake metadata, 185 hashed file components, 54 exported target components, six external direct link requirements and deterministic references/edges. Observed labels: Boost 1.83.0 (headers/JSON), OpenSSL 3.0.13 (SSL/Crypto; not release candidate 3.5.10), ethash::keccak 1.1.0, Threads unknown. `python3 tests/test_install_sbom.py -v` PASS 9/9 (1.500 s); actual installed-prefix generation and exact retained BOM check PASS, SHA-256 73f3de3ccc9634b6706c85cf43787c43ea1593ee9234215c70c7e4daaf091a32. Output retained in ignored build directory, no release/signature. Local contract verification only; official JSON Schema validation, complete transitive dependency resolution, licenses, vulnerabilities, independently trusted provenance, comprehensive authority audit and clean release/platform qualification remain NOT VERIFIED. One later read-only status command containing cut was rejected by restricted mode; omitted the unsupported command and read status without it. No GitHub Actions or repeated production tests. P10 remains dependency-blocked by P08/P09 and independent security gates. Overall 8/12 accepted. Next: official schema verification using explicitly provisioned public schema data, then independently resolve external binary/package evidence and remaining P08/P09 gates without changing acceptance scope.

## 2026-12-14 — Official offline CycloneDX schema verification (ADR-0177)

At c7ac683, added optional pinned-schema verifier and six actual-document integration cases. Official CycloneDX/specification tag 1.6.2 checkout matched observed commit e833d732337dd33aceb45ff1991f896796f1e5e7; three local schema digests and identifiers required, existing host jsonschema 4.10.3, remote reference retrieval denied for HTTP/HTTPS/file. Existing ADR-0176 BOM validated PASS with incomplete composition retained; integration tests PASS 6/6 (3.522 s) including invalid type/hash, falsely complete composition and modified/missing schema. Four explicitly observed library files hashed and recorded in ADR-0177; readelf denied before execution, no dynamic-link graph or runtime binary correspondence claimed. No schema-source signature, complete semantic SBOM, full transitive resolution, vulnerability/license review or independent binary provenance established. No production C++/dependency change, fresh SDK build, hosted CI or release. P10 supplemental schema gate satisfied; P08/P09 and independent security gates still open, overall 8/12 accepted. Next eligible: permitted native normalization/toolchain or independent dependency provenance qualification; no acceptance waiver.

## 2026-12-14 — Current GCC package and distribution-license evidence (ADR-0187)

At 3189d2f, refreshed the exact installed GCC 16.2 Debug RPC/HTTPS package evidence (production library revision 03510f8; subsequent consumer/docs change only). Matching manifest, inventory generation and retained recomputation PASS: 181 files, 43,857,098 bytes, 54 targets, five direct external link requirements, SHA-256 3777a7b755dd7b7706b73f3a0a258883bed2e4b3cc12d5fef738f80fbbb60484. Incomplete CycloneDX 1.6 BOM generation and pinned 1.6.2 schema validation PASS, SHA-256 bcbd6d647f4b050ad27333d73b5671a61f8d7af3cf6b4cda4a2aa97fa4c28fa0. Boost 1.83.0, OpenSSL 3.0.13 observed, Threads unresolved. Recorded byte counts and SHA-256 of host Boost and OpenSSL copyright metadata in ADR-0187; these contain multiple component-specific license labels and do not establish linked-file obligations or package provenance. dpkg-query denied before execution; no bypass. Requirements propose Apache-2.0 but no owner-approved published SDK license is tracked; fixture license is not an SDK grant. Explicit release prerequisite recorded, no new license selection. Previously blocked local LeakSanitizer not repeated. No new production source, dependency, build, repeated functional tests, complete license/vulnerability review, full transitive SBOM, release or hosted CI. P08/P09/P10/P11 remain open; overall 8/12 accepted. Next dependency-ready work: independent native ENSIP-15 and authorized Verify inputs, qualified non-Linux toolchain, or trusted dependency provenance when available. No acceptance waiver.

## 2026-12-14 — Direct dependency advisory and acceptance prerequisites (ADR-0189)

At 1087ee0, confirmed Ubuntu 24.04.5 noble and no configured Remote Operations SSH profiles; no alternate platform execution was authorized or available through that interface. Official Ubuntu security notices USN-9466-1 (OpenSSL, 2026-12-03; noble libssl-dev/libssl3t64 3.0.13-0ubuntu3.18) and USN-9346-1 (Boost.JSON, 2026-12-01; noble libboost-json1.83.0 1.83.0-2.1ubuntu3.3) reviewed. Existing public upstream labels 3.0.13 and 1.83.0 do not establish distro patch status; package ownership query previously denied, no bypass. OpenSSL 3.5.10 security release retained as candidate. Latest upstream Boost 1.93.0 observed with exact public boost/json tag refs recorded in dependencies.json and ADR-0189; not selected or provisioned. Direct SDK source use inspected, no claim of provider vulnerability absence or complete applicability assessment. Initial direct-provider advisory disposition documented, actual installed patch revisions/runtime correspondence and full transitive review NOT VERIFIED. No production source, dependency selection, package mutation, build, repeated functional tests, hosted CI or release. V0 evidence increment; no phase accepted; 8/12. Next: supply missing authorized native archive/Verify fixture, platform environment and approved public trust inputs; verify actual patch revisions before release. No acceptance waiver.

## 2026-12-14 — Mandatory OpenSSL >= 3.5 policy and current package (ADR-0190)

Owner explicitly required every OpenSSL-dependent component to use at least 3.5. At 63f3e06 replaced exact 3.0.13 root/installed CMake requirements with 3.5 minimum, updated both diagnostic probe projects, compile-time header floor and runtime libcrypto guard in shared HTTPS engine and both WSS factories, existing TrustConfiguration failure, no public API or dependency graph change. Recorded requirement in AGENTS, REQUIREMENTS, API, compatibility, dependency metadata and CI docs. Existing /opt/openssl-3.5.9 selected explicitly for development, no system install or global loader changes; release candidate 3.5.10 remains unqualified. Clang 23.1.6 existing RPC/HTTPS/WSS/Keccak Debug tree configured and built affected transport tests, session 6b9c6a75-18c9-4d17-b99e-52bdd37b1190 exit 0 (121.928 s), direct HTTPS/WSS CTest 20/20 (9.59 s), lexical and affected compiler scans PASS. GCC 16.2 Debug RPC/HTTPS/WSS production build and install PASS, session 1cc09327-58d8-412a-b799-b3a7dcd196ef exit 0 (135.057 s). Fresh standalone network-version installed consumer build 19/19 and CTest 1/1 (0.11 s), session 2e3ffa09-092d-4479-a93a-cad0fb55ce5f exit 0 (44.687 s), actual OpenSSL headers/libcrypto runtime 3.5.9, four factories succeeded with explicit local CA, no network I/O. Source/installed HTTPS/WSS old-version negative script 4/4 PASS. Fresh standalone Crypto Keccak probe PASS 3.5.9; existing incidental host secp diagnostic not candidate qualification. Standalone network probe not separately built. Current GCC installation 188 files, 55 targets, 5 direct external links, inventory SHA-256 cc6c175947de004166585aeafa4596ed6af538b895d927f5263fd29280a704df; incomplete BOM schema PASS, SHA-256 01d8744a39a79ff1e516e1980e17098c95ba1e1ed49488639d2fad3668488b07. Historical 3.0 evidence no longer qualifies current TLS profile. No full regression, actual resolved libssl identity, fresh sanitizer/leaks, public live new TLS prefix, production 3.5.10 provenance, non-Linux, full authority audit, hosted CI or release claimed. Free disk 3.1 GiB. P08/P09/P10/P11 remain open; overall 8/12 accepted. Next acceptance inputs: authorized native ENSIP-15 archive, valid Verify service evidence, non-Linux toolchains, trusted public keys and patched OpenSSL 3.5.10 provider, leak-capable runner, approved SDK license. Do not bypass restrictions or waive gates.

## 2026-12-14 — OpenSSL imported-target selection consistency (ADR-0192)

At f8c11db, corrected source and installed CMake OpenSSL selection: FindOpenSSL retains pre-existing targets, so validate actual imported SSL/Crypto locations and include roots against discovered provider paths, not version variables alone. Shared installed CMake rule, no consumer target mutation or C++/dependency/API change. GCC 16.2 RPC/HTTPS/WSS production tree reconfigured and package metadata refreshed without rebuilding archives; explicit OpenSSL 3.5.9 selection unchanged. New Linux configure-only regression matching/rejecting parent provider targets PASS 4/4, retained source/import OpenSSL version-floor rejection PASS 4/4, session 6fd57e90-6965-488e-8819-619396782b31 exit 0 (19.295 s). Current installation inventory 189 files, 55 targets, five direct links SHA-256 6e53e3eaadfa75ac4224e426f636c08f5ed870daad2e77bdef634b2227adff90; incomplete BOM SHA-256 99c30ef88565d0d6a0e5bf294b81a97e8f3f6d0facfc35c6f4f84ad82becbcd8, pinned schema PASS. Diff check PASS. No fresh runtime/functional suite, complete runtime graph, security provenance, non-Linux or 3.5.10 qualification claimed; full manual authority audit not completed. No hosted CI or release. P08/P09/P10/P11 remain open, overall 8/12 accepted. Disk 2.9 GiB. Remaining independent inputs still required; do not waive gates.

## 2026-12-14 — Provider probe result isolation (ADR-0195)

At 852aa9c, corrected the standalone provider diagnostic CMake project to discard cached OpenSSL Keccak and secp256k1 execution results, require exact successful run markers, and report both probes UNQUALIFIED when cross-compiling without a runner. Existing cached OpenSSL success was deliberately retained as a fixture input; reconfigure with discovery disabled returned UNQUALIFIED and actually reran the host secp probe. Reconfigure with explicit OpenSSL 3.5.9 and pinned local secp256k1 0.8.0 executed both vector checks successfully. Fresh Generic cross-configuration without emulator and preseeded positive results reported both UNQUALIFIED; no cross-platform runtime executed. Three configure scenarios passed; no production build or API/dependency change, no hosted CI, no provenance, security or platform qualification. V3 standalone CMake diagnostic scope only. P08/P09/P10/P11 remain open; 8/12 accepted. Remaining independent native ENSIP-15 archive, authorized Verify evidence, non-Linux runners, provenance/leak/security and release gates are unchanged.

## 2026-12-14 — Native C++26 ENSIP-15 replaces Zig (ADR-0197)

Owner requires native C++26, standard-library-first behavior and no new external library/runtime dependencies. Retired the experimental external Zig C ABI and synthetic fixture, implemented project-owned immutable Unicode 17/ENS reference v1.11.1 tables and normalization algorithms, and exported separate BasenamesEnsip15 in the default installed SDK. Reused NameNormalizer and existing bounds; raw/NFC/NFD qualification is separately bounded to 128 KiB. Reference MIT notice installed; developer-only generator is deterministic, byte-identical, no normal build/runtime generator. Clang 23 standalone Release CTest 4/4 (1.55 s, dae341cb-928f-4d34-8b4b-2ec924cf5135), GCC 16.2 neutral direct boundary 1/1 (69a1ea5f-9594-4698-b496-74ffe8f6c2b2; later install failed for unrelated missing libonchain_base64.a), GCC production affected target and existing complete tree install, fresh independent installed consumer 4/4 (4.17 s, cdee067f-54dc-4582-94eb-9059d7db31bd exit 0). Each full native corpus: 38,613 raw, 38,595 bounded, 40,068 NFC/NFD checks PASS; 18 input-size exclusions and 1,380 expected output-size outcomes explicit. Actual new compiler-scanned graph and lexical checks PASS. No foreign normalization provider, new dependency, hosted CI, full clean build, sanitizer/leak, external audit or non-Linux qualification. Native functional conformance slice satisfied; former Zig/archive gate no longer applies. Remaining P08 independent resolver/service/deployment and authenticated Verify evidence; P09 platform, P10/P11 security/provenance/license remain open. Overall 8/12 accepted. No change to existing OpenSSL >= 3.5 policy. Next: required integration and security gates, not peripheral capabilities.

## Runtime provider file identity evidence (2026-12-14)

At 6bad2210d1eee9994cb1f7b9a9e20af8718fca9f, added the opt-in,
test-only Linux io_runtime_evidence target to tests/benchmark/io. It uses
actual current-source HTTPS factory and Keccak adapter, verifies a fixed
Keccak-256 public known-answer vector, and checks the OpenSSL headers and
runtime version floor and pinned Boost header version. No network request,
system provisioning or SDK production-code change. Existing CMake
OpenSSL prefix validation remains active. The Linux loader resolves the
actual SSL_CTX_new and OpenSSL_version_num symbol files; each must be
filesystem-equivalent to the concrete selected imported target. This
diagnostic requires shared OpenSSL; static linking and other platforms are
not qualified by it. Enumerates only its own loader image list, omits main
entry and virtual vDSO, canonicalizes file paths and hashes on-disk regular
files (bounded to 256 MiB per file, at most 128 images). No load addresses,
credentials, process memory inspection, or unrelated process access.
Reports the executable and selected static Keccak archive separately.
Actual link line confirms that archive path. This is file identity evidence,
not a proof that mapped pages or linked object bytes equal the on-disk
files, source-to-binary provenance, signature authenticity or a complete
transitive SBOM. Use a quiescent authorized runner; hashing is not atomic
against external file replacement.

Clang 23.1.6 Linux Release, existing build/p10-io-benchmark-bbf6336.
Reconfigure with -DONCHAIN_RUNTIME_CA_FILE=/etc/ssl/certs/ca-certificates.crt,
build --target io_runtime_evidence --parallel 1 (10/10); CTest
-R '^evidence[.]runtime[.]' -V --no-tests=error 2/2 PASS (0.36 s).
Positive observation and explicit swapped SSL/Crypto expected-file
negative (exact status 3 and mismatch message) passed, session
dfc6290c-96b9-4c16-98a5-4e99704d1390 exit 0. Observed OpenSSL 3.5.9 headers
and runtime, Boost 1_83 headers. Nine hashes recorded and separately checked
against Python hashlib SHA-256 (9/9) on the actual CTest log. Exact local
file evidence:

| File or role | SHA-256 |
|---|---|
| io_runtime_evidence | 84f6b9a4b94143514c8c7aa7549f9a1451368e87c56fb4a6db540c8fe9602407 |
| ethash libkeccak.a (link input) | 2e4361c1fff03b0ffd45803182909d7e8975f136526949d1479bbec2a631ff47 |
| /opt/openssl-3.5.9/lib/libcrypto.so.3 | a50f2e35e3c90792d25dba5190696202d0a6314135baa0716f06d803c0b12549 |
| /opt/openssl-3.5.9/lib/libssl.so.3 | a0933aa51f69f18de9be57e8655dfabd605e2ec67c7bf623f0627df82e816389 |
| ld-linux-x86-64.so.2 | bc3a160bc03c5b3d03f8eefada00cc99cb9dee5b0c1057565551b667e087df64 |
| libc.so.6 | 097407f53c91508039447fce0de01efeb60360abaa6508a47ec9023ff1d63514 |
| libgcc_s.so.1 | 96c052980c61f341ed58c5286b8c4f14d798ddfd83bd72a2e80a4a8262b0a76f |
| libm.so.6 | 9f251faba7797b5ff70da47a84169d1d1d3f31516660f55cf301bb5647222416 |
| libstdc++.so.6.0.33 | a0a19f42e7000e42d63823b037626f771c2ee79be75869aed9bb16b011cc70e1 |

The five system images resolved under /usr/lib/x86_64-linux-gnu.
Local ignored build evidence is revision/profile-bound, not a release BOM.
The exact clean ethash and secp source checkout commit and tag objects
still match dependencies.json. No trusted key was imported, no restricted
package query or GPG/system-policy workaround attempted. The observed
runtime is 3.5.9, not the selected release candidate 3.5.10; Boost.JSON
binary and secp runtime are outside this HTTPS/Keccak process. Package
patch identity, independently approved signature keys, full transitive
licenses/advisories and current applicable target qualification remain
open. No new SDK dependency. Original acceptance remains 9/12 (75%);
local engineering disposition remains 11/12 (91.7%).

## Full-profile provider archive and notice input evidence (2026-12-14)

At 8a94b13399a1ec25bd74741bfa982933b15e0df0, a fresh Linux x86-64 Clang
23 Release configuration enabled Journal, RPC, HTTPS, WSS, Keccak and
Secp256k1 with the existing explicit provider prefixes. Configure and
generate passed. The generated CMake exports (not installed-file evidence)
declare 59 SDK targets and seven direct external link requirements:
Boost::headers, Boost::json, OpenSSL::Crypto, OpenSSL::SSL, Threads::Threads,
ethash::keccak and libsecp256k1::secp256k1. Build, actual graph, CTest and
installation results are recorded separately when observed.

The local candidate ethash 1.1.0 and libsecp256k1 0.8.0 checkouts remain
clean and match the exact commit and tag object recorded in dependencies.json.
Both selected installed static archives are byte-identical to the existing
local Release build archives. Both build caches identify the respective
pinned source checkout, Clang 23 C compiler and static configuration;
the secp cache enables recovery. This correlates the existing archive
copies, not independently authenticated source-to-binary provenance or
a new controlled reproducible build.

| Observed input | Bytes | SHA-256 |
|---|---:|---|
| ethash installed libkeccak.a | 9734 | 2e4361c1fff03b0ffd45803182909d7e8975f136526949d1479bbec2a631ff47 |
| libsecp256k1 installed libsecp256k1.a | 1322018 | 47ace7c3bd335968510c3ccd2cccb6075a22ce3fa04dda0051b95a7175f5b75b |
| System libboost_json.so.1.83.0 | 342480 | d2aaf110eb207783f13da19719cb985e9f67c7714031ede6c68a6e7825cf6a5e |
| Explicit OpenSSL libcrypto.so.3 | 7522376 | a50f2e35e3c90792d25dba5190696202d0a6314135baa0716f06d803c0b12549 |
| Explicit OpenSSL libssl.so.3 | 1356728 | a0933aa51f69f18de9be57e8655dfabd605e2ec67c7bf623f0627df82e816389 |
| Pinned ethash LICENSE | 11358 | cfc7749b96f63bd31c3c42b5c471bf756814053e847c10f3eb003417bc523d30 |
| Pinned libsecp256k1 COPYING | 1057 | a735999c7e5649df6fcda6fb06ab97435851c392b1b93494ae8725f37441632f |
| SDK ENSIP-15 reference notice | 1077 | 3b458813ab3316b16bf004c4201d4a0583cf615514422dabf4d7c025988d613d |
| Host libboost1.83-dev and libboost-json1.83-dev copyright (identical) | 2175464 each | 87ff229c71d391f951383b2246ba630c849e2024ea42a2ac9113dc9646f1e667 |
| Host libc6 copyright | 26462 | d3c95b56fa33e28b57860580f0baf4e4f4de2a268a2b80f1d031a5191bade265 |
| Host libstdc++6 and libgcc-s1 copyright (identical) | 69004 each | 20390f8a6f3b1e4d7cb45dd8652dabb259bbef688cbad839bcdb0b9ba7252f79 |

The OpenSSL 3.5.9 prefix has no share directory; no matching local
source license bundle has been established for this particular build.
Do not substitute the host OpenSSL 3.0 distribution notice. Exact
source and binary correspondence, package patch/advisory disposition,
applicable file-specific license/notice scope and the independently
approved release candidate remain mandatory. The system and Boost
copyright inputs are not a legal conclusion about linked bytes.
No third-party binaries or notices added to the repository, no license
grant for the SDK, no package installation or publication. This
observation supplements ADR-0187/0189 and the previous runtime evidence.
