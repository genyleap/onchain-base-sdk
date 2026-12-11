# Verification evidence

## 2026-12-11: initial core and rename

Authority checkout: 6f8e24ec1d88320402a7d39d8b9fef4a5063cdbf.
Toolchain: Clang 23.1.6, CMake 4.5.1, Ninja 1.11.1; Ubuntu clang-format 18.1.3.
Initial core owns Address, Hash256 and UInt256; strict length/prefix/digit checks, canonical quantity encoding and checked addition/subtraction. No external library dependencies.

After renaming project and directory, fresh configure, all 10 build steps, four CTest cases and three-file formatter/layout gate passed (exit 0).

```sh
cmake -S . -B build/rename-debug -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER=/usr/bin/clang++-23
cmake --build build/rename-debug --parallel 2 --target all
ctest --test-dir build/rename-debug --output-on-failure --no-tests=error
python3 /opt/genyleap/ai-for-modern-cpp/scripts/check-format.py --clang-format /usr/bin/clang-format-18 /opt/genyleap/onchain-base-sdk/src/core/core.cppm /opt/genyleap/onchain-base-sdk/src/core/core.cpp /opt/genyleap/onchain-base-sdk/tests/core_tests.cpp
```

CTest: core.address, core.hash, core.quantity, core.arithmetic all passed. The CMake test executable imports the public core module. This is not an independent installed consumer test.

NOT VERIFIED: full P00 acceptance, architecture fitness and negative graph tests, install/export package, sanitizers, release readiness, other platforms, live Base integration. No cryptography or signing implemented. The pinned policy and relevant guides were consulted; full conformance is not established by formatting and four tests.

## 2026-12-11: installed consumer increment

Reconciled initial commit 410cc42c17e5add528ec72a7b87cf468af4eca61 against origin/main; clean at entry. Added CMake install/export and exact-version package configuration, independent consumer fixture and opt-in sanitizer build switches.

Commands (all exited 0):
```sh
cmake -S . -B build/qualification -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER=/usr/bin/clang++-23
cmake --build build/qualification --parallel 2 --target all
ctest --test-dir build/qualification --output-on-failure --no-tests=error
cmake --install build/qualification --prefix /opt/genyleap/onchain-base-sdk/build/qualification-prefix
cmake -S tests/consumer -B build/qualification-consumer -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER=/usr/bin/clang++-23 -DCMAKE_PREFIX_PATH=/opt/genyleap/onchain-base-sdk/build/qualification-prefix
cmake --build build/qualification-consumer --parallel 2
ctest --test-dir build/qualification-consumer --output-on-failure --no-tests=error
```

Core 4/4; installed consumer 1/1. Consumer imports installed .cppm and links installed static archive via find_package(OnchainBaseSdk 0.1.0 EXACT CONFIG REQUIRED). Same toolchain only; no cross-compiler BMI/ABI claim. CMake File API reply exists; architecture checks and sanitizer execution remain NOT VERIFIED. Public namespace rename is a proposal, not implemented. No new commit or push authorized.

## 2026-12-11: neutral API and P00 gate

Owner approved the public migration to onchain.* / onchain::*. Internal targets are onchain_core and onchain_core_tests. Package remains OnchainBaseSdk 0.1.0. Source layout (four C++ units) passed with clang-format 18.1.3.

Clean configure/build in build/neutral (Clang 23.1.6, CMake 4.5.1, Ninja): 10/10 steps; CTest 4/4. Installed to build/neutral-prefix; separate build/neutral-consumer rebuilt the installed onchain.core interface and linked the installed libonchain_core.a: CTest 1/1.

Architecture manifest and checkers (derived from pinned ai-for-modern-cpp) passed:
```sh
python3 scripts/check-architecture.py architecture.json
python3 scripts/check-build-architecture.py architecture.json build/neutral --config Debug
python3 tests/architecture_negative.py build/neutral
```
Observed targets: onchain_core -> none; onchain_core_tests -> onchain_core.
Observed modules: onchain.core -> none; @consumer -> onchain.core. P1689 implementation-unit self-requirement is normalized only for the explicitly mapped implementation file, with a distinct interface provider required. Negative checks rejected actual target/import edges against a stricter policy and a lexical forbidden edge/cycle.

Sanitizer build in build/neutral-sanitizer (-DONCHAIN_ENABLE_SANITIZERS=ON): configure/build passed. Default run stalled at the first test; process terminated, no result claimed. Rerun with leak detection disabled passed 4/4:
```sh
cmake -E env ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/neutral-sanitizer --timeout 15 --output-on-failure --no-tests=error
```
ASan and UBSan passed for these cases; LeakSanitizer remains NOT VERIFIED. Exact cause of stall not established. P00 baseline acceptance met on this Linux toolchain only; release, external security review, cross-platform compatibility and live Base remain NOT VERIFIED.

## 2026-12-11: P01 RLP byte-string increment

Protocol reference: https://ethereum.org/developers/docs/data-structures-and-encoding/rlp/. New independently consumable onchain.encoding.rlp module and OnchainBaseSdk::Rlp target. No third-party library or dependency on core. Byte-string encoding/decoding only, fixed 1 MiB payload budget, checked length accumulation, rejects noncanonical forms, trailing/truncated bytes and lists. No claim of complete RLP.

Fresh build/p01-rlp configured with Clang 23.1.6/Ninja, Debug, File API codemodel-v2 query: full build 20/20 and CTest 5/5. RLP test covers empty, single byte, dog vector, 55/56 length transition, malformed encodings and max/oversized payload. Architecture lexical and actual graph checks and negative tests passed using build/p01-rlp. Observed onchain.core and onchain.encoding.rlp have no project dependencies. Both targets installed to build/p01-rlp-prefix.

Independent consumer initially failed because std::vector comparison requires its owning standard header in the importer. Added <vector>; rebuilt and ran CTest in build/p01-rlp-consumer: 1/1 passed with both installed targets. No architecture change or project header fallback.

Reconfigured and built build/neutral-sanitizer with new RLP target, ran the prior ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 bounded CTest command: 5/5 passed. LeakSanitizer NOT VERIFIED. Final formatter check passed for all 7 C++ sources and git diff --check exited 0. Full RLP list/nesting, integer interpretation, ABI, Keccak, signing, fuzz qualification and non-Linux toolchains remain unverified.

P00 remains verified; P01 remains in progress. No new commit or push.

## 2026-12-11: SYN-013 policy refresh and audit

New authority: efea260e0e1412bf476f5b90ec66551ec159e6af. See [namespace audit](NAMESPACE_AUDIT.md). Production source unchanged by this audit; existing five CTest cases passed, independent installed consumer rebuilt and passed 1/1, all architecture checks and negative cases passed. No ABI comparison tool executed; no production symbol changes from this audit. Earlier sanitizer result retained for the unchanged library/tests. Initial neutral API and RLP work plus audited consumer delivered as a coherent checkpoint, not P01 completion.

## 2026-12-11: P01 bounded RLP lists and unsigned integers

Added canonical list framing, recursive descendant validation, bounded depth/item counts, and 256-bit unsigned integer encoding/decoding. Existing byte-string exports and enum ordering retained. Resource policies and alternatives recorded in ADR-0002. SYN-013 reviewed: owning implementation namespace, private frame helpers, selective consumer declaration and qualified RLP alias; no broad directives or changed lookup/ADL.

Incremental build/p01-rlp configure/build completed, CTest 7/7 (rlp.bytes, rlp.lists, rlp.unsigned, four core tests). List tests cover empty/nested golden vectors, 55/56-byte boundary, malformed/trailing child frames, depth 32/33 and item count 65,536/65,537 including root. Unsigned tests cover zero, leading zeros, 256-bit maximum and oversized values. Lexical, actual CMake/P1689 and negative architecture checks passed. Install/export and independent installed consumer with both modules passed 1/1. Formatter --apply passed for all four affected C++ files; git diff --check passed. Repeated full formatter invocation timed out on the loaded host, so no new all-file check is claimed.

Sanitizer build in build/neutral-sanitizer was started after installed consumer PASS, but compilation remained slow on the shared host (observed compiler CPU progress ~10–12% each, no final result). Stopped the owned process 36a99e23-19d5-4564-861a-ec8a218874f3 via SIGTERM after ~349 seconds; Ninja reported interruption. ASan/UBSan for the new RLP increment NOT VERIFIED. Earlier 5/5 sanitizer result applies only to prior checkpoint. No LeakSanitizer or fuzz qualification. Resume sanitizer build with existing compatible tree, then bounded tests, before accepting/pushing this increment. P01 remains in progress.

## 2026-12-11: resumed RLP acceptance

Local and remote main reconciled at 4455e00cb24a55cc7b34a9a392cc8dee1510abc0; authority checkout at efea260e0e1412bf476f5b90ec66551ec159e6af. Full seven-file source layout gate and git diff --check completed successfully. Sanitizer restart denied by Remote Operations: maximum active process session count reached (2). Both sessions belong to /opt/playarc-next; neither was interrupted. No new sanitizer result or commit/push claimed. Resume once a process slot is available; no alternate execution path used to bypass the limit.

## 2026-12-11: RLP list/integer acceptance recovered

Session e52555f4-c9d7-41a0-af5d-4fa86f999e29 succeeded (exit 0) after a slot became available. Reused build/neutral-sanitizer with --parallel 1 to reduce shared-host contention; remaining four build steps completed. ASan/UBSan CTest 7/7 passed (0.57 seconds) with ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 and UBSAN_OPTIONS=halt_on_error=1, timeout 15. Combined with previous ordinary, architecture, installed-consumer and full seven-file format gates, the bounded RLP increment is accepted for the current Linux toolchain. LeakSanitizer, fuzz qualification and other toolchains remain NOT VERIFIED. P01 still requires ABI and cryptography.

## 2026-12-11: P01 initial strict ABI tuple acceptance

Introduced onchain.encoding.abi / OnchainBaseSdk::Abi with only the inward onchain.core dependency. ADR-0003 records type scope, strict decoding, ownership and resource limits. Solidity ABI reference: https://docs.soliditylang.org/en/latest/abi-spec.html. Static tuple tests compare independent hand-authored wire vectors for uint256/address/bool/bytes32; dynamic tests cover ordered offsets, empty and mixed byte tails, overlapping/gapped offsets, nonzero padding, malformed lengths, truncation and trailing bytes; resource tests cover 1 MiB encoding and parameter overflow. These are targeted vectors, not full external ABI conformance. SYN-013: owning module namespace, qualified standard calls and explicit core names; tests/importer use meaningful aliases; no broad directives. Existing core/RLP interface files untouched.

Build/p01-rlp and CTest 10/10 passed. Final lexical/CMake/P1689 checks and negative cases passed, observed ABI -> core and test importer -> ABI/core. Install/export and independent consumer using all three modules passed 1/1. Session 1bbac954-6657-4e72-9efa-0fa607f27761 succeeded (exit 0), sanitizer build with --parallel 1 and ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1: CTest 10/10 passed (0.81 s). All 10 C++ units passed upstream source-layout gate and git diff --check. Initial ABI slice accepted on qualified Linux toolchain. General ABI types, crypto providers, cross-platform, LeakSanitizer and fuzz qualification remain NOT VERIFIED.

## 2026-12-11: isolated cryptography provider probe

ADR-0004 and tests/providers document independent provider qualification. Fresh configure: cmake -S tests/providers -B build/providers-final -G Ninja -DCMAKE_CXX_COMPILER=/usr/bin/clang++-23. Session 982afdc5-5820-43eb-b53f-93f9e719e277 exited 0. OpenSSL 3.0.13 KECCAK-256 vectors (empty and abc) UNQUALIFIED; earlier probe independently confirmed compile/link success and runtime exit 1. libsecp256k1 package metadata 0.2.0, recovery header and system library found. Known-answer compact verification, generator public key recovery, low-S verification/high-S rejection and altered digest rejection PASS. Probe configure success is not qualification of all providers. Crypto++ and ethash were not found in preliminary default search. No production crypto module, secret signing, dependency installation, external audit or full provider qualification claimed. Test fixture C++ sources formatted; no broad using-directives. Production SDK unchanged from 4345d86.

## 2026-12-11: ABI scalar widths and UTF-8 strings

Added explicit ScalarType/ScalarValue and SignedWord APIs in the existing owning module; existing Type/Value and encode/decode declarations unchanged. All 32 integer widths (unsigned maximum, signed minimum/maximum), all 32 fixed-byte widths, bad zero/sign extension, invalid fixed-byte length/padding, malformed schema, UTF-8 byte length and embedded NUL, invalid sequences, value/schema mismatch and size-limit cases exercised. ADR-0005 records compatibility and resource choices. Explicit qualification retained at original codec delegation to exclude new ADL candidates; no broad namespace directives. No independent binary ABI comparison or complete Solidity conformance claim.

Session 8fb0567a-e138-49f1-a35a-7726fc0c83d8 exited 0: ordinary CTest 12/12, CMake codemodel/P1689 and architecture negative checks PASS; installed consumer exercised original API and new mixed scalar tuple (uint16/string/bool/address), CTest 1/1. ASan/UBSan CTest 12/12 (0.61 s), ASAN_OPTIONS=detect_leaks=0:halt_on_error=1, UBSAN_OPTIONS=halt_on_error=1. Full 12-file source-layout check and git diff --check PASS. No new runtime dependency or import edge. Reference https://docs.soliditylang.org/en/latest/abi-spec.html. Arrays, nested tuples, fixed point/function values, selectors, production crypto, fuzz, LeakSanitizer and other platform qualification remain incomplete.

## 2026-12-11: P01 bounded ABI aggregate acceptance

Added onchain.encoding.abi.aggregate / OnchainBaseSdk::AbiAggregate and additive scalar schema validation. Existing scalar and legacy flat API signatures unchanged. Hand-authored independent wire vectors exercise mixed multiword static heads, nested dynamic tuples, arrays of static tuples, fixed/dynamic arrays of dynamic strings, empty tuples/arrays and correct local offset bases. Negative cases cover nested offset/padding, truncation/trailing bytes, shape and scalar-schema mismatches, size limit, 32/33 depth and 4,096/4,097 expanded nodes even for zero-width tuple elements. See ADR-0006 for ownership, strict decoding and resource policy; no unbounded recursion from wire. SYN-013 owning namespaces, explicit parent ABI calls and scoped declarations reviewed.

Session f6d61463-2d5d-4dbf-a89c-df88474ce8cc exited 0: ordinary CTest 15/15, actual CMake/P1689 and negative architecture tests PASS. Observed module edge aggregate -> ABI only; target edge to ABI and transitive Core permitted. Session 7f083a70-70fd-45d6-8482-c242bcb6ecd6 exited 0: install/export and independent installed consumer (all four modules, scalar and aggregate) PASS 1/1; ASan/UBSan CTest 15/15 (0.80 s) with leak detection disabled. Full 15-file upstream layout gate and git diff --check PASS. No new external runtime dependency. Complete external ABI conformance, fixed-point/function types, selectors, production crypto, LeakSanitizer, fuzz and other platform qualification remain open.

## 2026-12-11: pinned crypto candidate qualification

Observed exact remote tag objects and peeled commits for OpenSSL 3.5.10 and libsecp256k1 0.8.0 in dependencies.json; source/release/license references and reproducible isolated build commands in docs/DEPENDENCIES.md. OpenSSL 3.5.10 is a 3.5 LTS candidate; existing host 3.0.13 remains unqualified for Ethereum Keccak. Restricted command policy denied both perl -v and make --version, so the newer OpenSSL source build was not attempted. No bypass or system installation.

libsecp256k1 source clone in ignored build/secp256k1-v0.8.0 verified clean at 6e2c8bc4ecdc6e71dbe7a368f360d8d453ce435d, tag object matched. Local git verify-tag failed: no public key. Source provenance signature therefore NOT independently verified; no untrusted key imported. Session 1304043b-65bc-406c-ad45-298476b55ab6 succeeded: Clang 23.1.6 C, static PIC Release with recovery only, 10/10 build steps, upstream 129/129 CTest (84.73 s), including exhaustive and ECDSA recovery; Valgrind constant-time suite disabled/unavailable. Installed into project-local ignored build prefix only. Fresh configure tests/providers -B build/providers-pinned with exact ONCHAIN_SECP_PREFIX, session 5a021a2f-4cae-4fc1-a625-2cc482aedaca exited 0; selected libsecp256k1 0.8.0 at that prefix, compact verification/recovery/high-S and altered digest vectors PASS. Host OpenSSL KECCAK-256 UNQUALIFIED. Candidate qualification evidence only, not production crypto or security audit. Production SDK source unchanged from 0410932; earlier 15/15 ordinary and sanitizer evidence remains applicable. No dependency binaries or sources staged for distribution.

## 2026-12-11: P01 fixed-point and function ABI increment

Added fixed/ufixed schemas via a named factory, exact scaled integer values, and 24-byte function representations. Existing ScalarType and ScalarValue layouts and previous signatures preserved by adding enum values and encoding bit-width/scale within the existing width field for new fixed-point kinds only. ADR-0007 records this design decision. Known wire vectors cover signed/unsigned 16x2, function selector bytes and right padding; all 5,120 signed/unsigned width/scale schema combinations validated, malformed schema and range/padding rejected. No floating-point arithmetic or automatic decimal conversion. Session 4af903a1-c0a4-4237-a1b1-15126d47076d exited 0: ordinary CTest 16/16, CMake/P1689 and architecture negatives PASS, installed consumer 1/1, ASan/UBSan 16/16 (0.69 s) with leak detection off. Full 15-source formatter and Git whitespace checks passed. No new dependency edges. No independent binary ABI comparison or complete external conformance claim. Reference: https://docs.soliditylang.org/en/latest/abi-spec.html.

## 2026-12-11: P01 provider-independent crypto contracts

Added onchain.crypto / OnchainBaseSdk::Crypto, depending only on core. Canonical Signature validates length, nonzero scalar bounds below curve order, low-S and parity 0/1; PublicKey validates uncompressed SEC1 wire shape only. Explicit KeccakProvider and RecoveryProvider references, selector derivation, recovered-key comparison and recovered-address slicing exercised with test-only scripted providers, including exact input bytes and error propagation. ADR-0008 describes scope and trust boundary; no concrete digest/recovery implementation, secret signing or production cryptographic conformance claimed. SYN-013 owning namespace, explicit cross-module types and selective consumer declarations; no new external dependency.

Session 66e92655-e7c2-49f5-8795-a24d3e98a064 exited 0: ordinary CTest 19/19 and actual CMake/P1689, lexical and negative architecture tests PASS; observed crypto -> core. Session d71e9072-ee00-4c5d-87e2-109037a16b5a exited 0: installed consumer (all five modules) 1/1, ASan/UBSan CTest 19/19 (0.83 s) with leak detection disabled. Local gpg --version denied by restricted command policy; official maintainer fingerprint corroborated by upstream security policy (https://github.com/bitcoin-core/secp256k1/security), no signature verification or key import claimed. OpenSSL 3.5.10 still not provisioned. No SHA3 fallback. External security review and other platform/fuzz/leak gates remain open.

## 2026-12-11: experimental secp256k1 recovery component

Source candidate and exact provider version remain as pinned in dependencies.json. Real SDK adapter (not a scripted provider) wraps the previously built libsecp256k1 0.8.0; provider remains opt-in, source tag authenticity and production security review unverified. Known-answer public generator vector and negative generator for parity 1, wrong-digest key mismatch, non-curve r-coordinate failure, and prior structural low-S/r/s checks exercised. Initial fresh compilation in 715157c5-cde9-4291-962c-4bc0fba6856a caught missing owning <array> header in importer for std::array comparison; fixed without changing exports. Session 23dbd0db-0219-4eed-a170-c72e16b4344c exited 0: ordinary CTest 20/20, actual CMake/P1689 and negative architecture gates passed (profile secp256k1). Session 1bff431b-aaa8-40f1-920c-7b7ae47e23c8 exited 0: baseline 19/19, default architecture and installed consumer 1/1. Session 7ec3d6ab-b8e7-4594-a09c-14c3d1e44d89 exited 0: installed experimental consumer 1/1, ordinary consumer of experimental-enabled installation 1/1. Added explicit assertion that ordinary consumers do not load external or adapter targets; both ordinary configurations passed after assertion. tests/secp_profile_negative.py rejected both mismatched architecture profiles, absent component in baseline, missing explicit provider prefix for enabled build and enabled installed consumer. Session 47ccdaec-1842-48d9-9d6d-82e21b4963cf exited 0: clean SDK sanitizer build 60/60, ASan/UBSan CTest 20/20 (2.28 s), leak detection disabled. Prebuilt upstream release library itself was not sanitizer-instrumented. No external review, real funds, signing, system install, production release or fully qualified Keccak. GPG/perl/make restrictions unchanged. ADR-0009 records experimental opt-in design, self-test behavior and trust boundary.

## 2026-12-11: experimental Keccak and real address recovery

Pinned standalone ethash::keccak 1.1.0 candidate (ADR-0010, dependencies.json), clone/tag/commit matched exact upstream IDs; git verify-tag reported missing public key. Session ac6a5b9f-3bcf-4184-beb5-2a54113a5efc exited 0: Keccak-only static PIC Release C build 2/2, installed in project-local ignored prefix. No PoW/global context, dependency download or system install. Upstream ETHASH_TESTING disabled to avoid implicit Hunter dependency fetch; upstream test suite not run.

Actual Ethereum Keccak-256 adapter uses explicit binary span, non-null empty sentinel, bounded one-MiB input and memcpy of native union object representation. SDK known-answer tests cover empty, abc, full ERC-20 transfer digest, 139-byte independent numeric-pattern and unaligned 0xbd vectors (noir-lang/keccak256), real selector a9059cbb, maximum accepted and oversized rejected. Installed two-provider fixture recovered expected address 0x7e5f4552091a69125d5dfcb7b8c2659029395bdf from public test-only ECDSA vector, without fake digest or recovery. No funds or secret inputs.

Session ac5e6502-003f-4279-a931-0dc4390be349 exited 0: fresh combined build 70/70, CTest 21/21, actual and lexical architecture including negative edge/cycle PASS. Session b6cc3242-8ab4-4705-9936-85c74c2c0011 exited 0: SDK ASan/UBSan 21/21 (2.56 s), leak detection disabled; external prebuilt Release C archives NOT sanitizer-instrumented. Session 924e9f9f-8068-460d-b615-5a3233e9488a exited 0: clean Keccak-only build 60/60, CTest 20/20, all four build-profile architecture checks passed. Session 1238280f-e7da-4c1f-bfc0-7f83c0effaa0 exited 0: installed combined, Keccak-only and ordinary consumers 1/1 each. Session 45ecdeb9-bdbb-48bb-82e4-00e89fa90ca5 exited 0: installed Secp256k1-only consumer of combined package, default consumer, default CTest 19/19, actual/default architecture and negative edge tests PASS. All consumer assertions reject unrelated provider discovery. tests/keccak_profile_negative.py rejected mismatched profiles, absent Keccak component and missing explicit prefixes. No full upstream audit, source signature authentication, other platform, fuzz completion or LeakSanitizer claimed. P01 functional candidate path established but acceptance remains open pending provenance/conformance review. OpenSSL remains pinned for future TLS; no need to build it to exercise Ethereum hashing candidate.

## 2026-12-11: hosted provenance, provider instrumentation and bounded fuzz campaign

Read-only GitHub REST tag-object queries for the exact two pinned tag object IDs reported verified=true, reason=valid; timestamps in dependencies.json and docs/DEPENDENCIES.md. Local clean source pins reconfirmed. Independent trusted-key verification still missing. Instrumented provider builds 79d0357e-4d5a-4e8a-b8e5-90aecded97f1 and 41a51d8a-8d4a-4885-ab9b-368b5b8ec499 exited 0, 4/4 and 2/2 build steps respectively; observed ASan/UBSan flags on native C units. SDK clean combined build dc131762-1767-442b-9bc7-a904dfda8af7 exited 0: 70/70 build, all 21/21 CTest with both instrumented archives (2.72 s). Native assembly and uninstrumented runtime paths not covered. No new runtime dependency or production code change.

Separate Clang/libFuzzer project tests/fuzz: initial build 7f9ba284-1455-4254-a173-7355ee2a82f4 exited 0, 79/79 build steps; actual Ninja flags confirm fuzzer-no-link,address,undefined in SDK and harness units. CTest seed fixture plus four campaigns c8e5ff81-10f7-42dd-85a4-cdfc87db206f exited 0 (5/5 tests, 13.52 s). RLP 25,000 runs cov=269 ft=873; ABI 25,000 cov=925 ft=2018; Core 25,000 cov=254 ft=530; Crypto 5,000 cov=77 ft=119. Total 80,000 completed executions without crashes or sanitizer findings in these runs. Max configured input 4096 bytes (observed libFuzzer final length limits 177/384/140/95 respectively), fixed seed 20261211, leak detection off. Counters are not source-line coverage; external archives lack fuzzer coverage counters. Crypto oracle is a consistency test; known-answer unit vectors remain separate. See docs/FUZZING.md.

Separate LeakSanitizer probe 6c5a98b9-bdef-47ab-85af-ea920db55357 exited 8: five crypto tests each timed out after 10 s; 0/5 passed. Runtime warning: ptrace appears blocked (is seccomp enabled?), LeakSanitizer may hang; child signal 31. Gate FAILED on this runner, cause indicated by diagnostic, no security policy changes. ASan/UBSan tests above remain pass with leak detection off. No source security audit, upstream Ethash full suite, independent GPG verification, other platform, or exhaustive fuzz coverage claim.

## 2026-12-11: pinned upstream Keccak vector replay

Reconciled local/remote SDK main at 2d7830f and authority at efea260e0e1412bf476f5b90ec66551ec159e6af. GoogleTest headers/default CMake package unavailable. Added test-only extraction and replay project under tests/providers/upstream-keccak; validates clean exact ethash source checkout at 83bd5ad51acf7d7fdba215347cc805d51a194d2b and 167 original ordered vector pairs (input lengths 0–166). No automatic dependency fetch or system install. Generated attributed vector data is build-local. Independent installed SDK consumer linked ASan/UBSan-instrumented SDK and native ethash C archive. Session aa4a3186-e590-4868-ac1f-cea4d0d0f8dd exited 0: initial clean build 13/13, CTest 1/1, 4,012 checks. Final explicit 64-bit alignment and selective local using-declaration in session b5b93297-3a63-46d8-a035-5d4e012b9ad2 exited 0: incremental 4/4, CTest 1/1, 4,012 checks, 0.08 s. Counts: 167 pairs x 8 offsets x 3 comparisons (SDK Keccak-256, native Keccak-256/512), plus 2 null-input and 2 fixed-size entry comparisons. ASan/UBSan no findings with leak detection disabled; no claim of upstream GoogleTest suite or PoW execution. Source layout and lexical architecture checks passed. No production API/ABI or module graph changed.

P01 exit review: exact value/checked arithmetic, canonical RLP/ABI, malformed input tests, actual digest/recovery/selector/address vectors, hosted provenance, provider-instrumented ASan/UBSan and bounded fuzz have observed evidence. Independent trusted-key source verification and LeakSanitizer remain unresolved; external crypto/security review and broader qualification remain open. No gate waived; keep experimental providers opt-in and P01 in progress, P02 dependency-blocked. See docs/P01_EXIT_REVIEW.md.

## 2026-12-11: owner-approved CI and development/security gate separation

The owner approved the proposal to separate functional development acceptance from independent security/platform and release qualification, establish GitHub-hosted CI, and begin P02. P01 functional acceptance is supported by prior 21/21 combined SDK tests, 129/129 upstream secp tests, 80,000 fuzz executions, and 4,012 upstream Keccak replay checks. Change is explicitly governed by RDM-002/004 and EXE-006; no production provider qualification or release gate was waived. Development register now 2/12 (16.7%). Open independent provenance, LSan and wider security/platform gates carried to P10/P11.

V3 (CI/build and acceptance governance). Three workflow YAML documents parsed with PyYAML BaseLoader; Python AST parsed; checkout action exact v5.0.0 ref checked via git ls-remote; repository Actions enabled. Local CI baseline entry point: session fdfad31c-79be-4f2c-b11d-5bfb306ba64f exited 0, fresh configure 50/50 build, CTest 19/19, lexical and actual compiler/codemodel architecture and negative checks, install, separate consumer build 19/19 steps and 1/1 test. Final logging update rerun a8dc1d93-a58d-48ac-a603-2cd42d73dc7a exited 0: CMake 4.5.1, Ninja 1.11.1, Clang 23.1.6, baseline 19/19 and installed 1/1, architecture positive/negative. Missing approved public key fixture failed closed before GPG execution. No remote server system provisioning. GitHub-hosted toolchain bootstrap, actual hosted diagnostics/provenance, action-specific schema lint and OS candidates not verified by local execution. Public-key variables require independently validated public certificates. No release, deployment, secrets or automatic production actions.

## 2026-12-11: first hosted CI and P02 transport contract

At exact commit 2002e465b65c883e8cd828aac4e969496da0b85c, hosted run 48750846700 baseline succeeded; hosted security run 48750846692 concluded failure overall, but diagnostics job 149865920720 succeeded. Observed logs: Clang 23.1.8, instrumented external native archives, combined CTest 21/21, replay 1/1, installed crypto consumer 1/1, and fuzz CTest 5/5. The committed runner script passes ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 and UBSAN_OPTIONS=halt_on_error=1 to combined SDK/replay/crypto-consumer; fuzz CTest fixture sets detect_leaks=0. P01 baseline hosted LeakSanitizer gate therefore passed; restricted local runner failure remains documented. Provenance job 149865920011 failed closed with Missing independently approved public key: SECP256K1_TRUSTED_PUBLIC_KEY. No independent signature success claimed. Hosted platforms not run. See https://github.com/genyleap/onchain-base-sdk/actions/runs/48750846700 and https://github.com/genyleap/onchain-base-sdk/actions/runs/48750846692.

P02 V3 initial transport increment: ADR-0011, onchain.transport / OnchainBaseSdk::Transport. Owning validated request and reply helper, bounded message/reply size, monotonic deadline and cancellation priority, structured delivery failure, explicit owning move-only completion contract. No native network adapter or real RPC; test fixture deterministic deferred single-slot only. New feature probe ONCHAIN_HAS_TRANSPORT_CONTRACT passed. Session 0b65c258-3ec5-4c8a-ba43-8a32a716116a exited 0: configure/build, CTest 22/22, lexical/actual CMake P1689 architecture and negative checks, install and rebuilt independent consumer 1/1. Session c7cf1ec6-9c01-421b-87b7-5f9959432c30 exited 0: combined SDK and instrumented external C archives ASan/UBSan 24/24 (0.97 s; leak detection disabled locally). Tests cover owning copies, binary payload, empty/over-limit and deadline boundaries, cancellation priority, deferred owning move-only completion, refusal, exactly-once fixture behavior and late complete reply classification. Compile-time checks prohibit rvalue payload views and copying Completion. SYN-013: owning namespace, qualified standard types, selective aliases in fixture and consumer; no broad namespace directives or prior export change. No backend concurrency/shutdown/real I/O guarantee inferred. Local formatter for four changed C++ files passed; final Git whitespace and review required before delivery. Hosted evidence for new commit pending; P02 not yet accepted as a full phase.
