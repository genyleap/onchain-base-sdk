# P09 — Wallet and platform adapters development exit review

Date: 2026-12-12. Authority: efea260e0e1412bf476f5b90ec66551ec159e6af.
Reviewed base revision: 600c8ddcdbc4fddaf23867d440e8ff1a3c440f63 plus the
owner-directed framework-neutral migration (ADR-0072).

| Criterion | Evidence / state |
|---|---|
| Framework-neutral external signer | Existing Signer and VerifiedSignature retained; CallbackSigner and AsyncSession migrated into TransactionSigning; no Qt adapter or package remains |
| Core independence | Default build and CTest 63/63 normal and 63/63 ASan/UBSan (detect_leaks=0); lexical, actual and negative graph checks PASS; existing module and target edges unchanged |
| External asynchronous lifecycle | PASS: provider-independent lifecycle exercised by existing signing test; 29 ported signer cases with real Keccak/recovery passed in installed crypto consumer (30/30 normal and 30/30 SDK/provider/consumer ASan/UBSan, including existing fixture; detect_leaks=0) |
| Installed component | PASS: installed neutral consumer 38/38, installed crypto consumer 30/30, combined SDK regression 100/100 normal and 100/100 ASan/UBSan; existing TransactionSigning component, no separate framework package |
| Linux GCC baseline | PASS: GCC 16.2.0/CMake 4.5.1/Ninja full default profile build, CTest 63/63, lexical/actual/negative architecture checks, installed default consumer configure/build/CTest 38/38; five test-only direct variant includes corrected; Clang default regression 63/63. GCC combined optional Crypto/RPC/POSIX Journal profile PASS: fresh configure/full build, SDK CTest 100/100, actual/negative graph, install and independent consumers Crypto 30/30, RPC 25/25, RPC client 8/8, Journal 1/1, Journal/RPC 1/1. Full enabled GCC HTTPS/WSS/crypto/RPC/journal SDK configure/build/CTest 131/131, actual/negative graph and installation PASS; standalone network consumers PASS 34/34 (HTTPS 6/6, WSS 10/10, RPC/HTTPS 5/5, RPC/WSS 10/10, Events/WSS 3/3). GCC default neutral ASan/UBSan PASS: fresh configure/full build, SDK CTest 63/63, actual/negative graph, install and separately instrumented independent consumer 38/38 (detect_leaks=0). GCC combined Crypto/RPC/POSIX Journal ASan/UBSan PASS: instrumented GCC C providers, SDK 100/100, actual/negative graph and install, independent instrumented consumers 65/65 (Crypto 30/30, RPC 25/25, RPC client 8/8, Journal 1/1, Journal/RPC 1/1; detect_leaks=0). GCC combined HTTPS ASan/UBSan configure/build/CTest 111/111, actual/negative graph and install PASS; independent HTTPS/RPC-HTTPS consumers PASS 11/11 (6/6 and 5/5). GCC independent WSS-only ASan/UBSan configure/full build PASS with -g1, CTest 73/73, actual/negative graph and installation PASS; independent installed WSS consumer fresh retry PASS 10/10 (8.27 s), WSS-only SDK and installed consumer 83/83 total; all-enabled GCC ASan/UBSan full SDK build and CTest PASS 131/131 (27.48 s), host-local GCC memory tuning for RPC/WSS fixture, actual/negative architecture PASS after verified synthetic BMI normalization, installation PASS; independent installed RPC/WSS 10/10 (6.63 s) and Events/WSS 3/3 (17.76 s) PASS, SDK and these consumers 144/144 total; other target OS profiles remain unverified |
| Android | NOT VERIFIED; Android SDK/NDK not found in previously inspected standard paths |
| iOS | NOT VERIFIED; Linux host, no Apple toolchain execution |
| WASM | NOT VERIFIED; existing external Emscripten candidate files located, direct compiler version invocation restricted; no configure/build/runtime evidence |
| Windows/macOS | NOT VERIFIED for this increment |
| Production security | NOT VERIFIED; custody, channel authentication, scheduling and reconciliation external; no live wallet or release qualification |

The owner clarified that Qt and other framework bindings belong outside the
repository. Historical Qt-specific development evidence in ADR-0070 and
ADR-0071 is superseded, not counted toward current qualification. The standard
C++ API and installed package are the current integration surface. Platform
portability is still an explicit verification task, not a claim inferred from
STL use. No new provider, signing key, broadcast, or production gate waiver.
P05 executable ERC-8021 interoperability passed independently on 2026-12-13; see P05_EXIT_REVIEW.md.
P09 counts 0/1; overall is 8/12 (66.7%) after P07 development acceptance; see the canonical roadmap.

Supplemental 2026-12-13: GCC 16.2 neutral SDK CTest 109/109, actual and negative architecture PASS (session 9bf2b157-0436-4a75-bdd1-a1fd341074cb). Non-Linux qualification remains open. No GitHub Actions.

## 2026-12-13 — GCC 16.2 targeted P08 qualification

At 3b96eab, configured the existing GCC 16.2 Debug combined profile and built the Verify, Earn and Stocks targets and required dependencies. Session 5b403688-3857-44cd-82da-72b1580c7016 exit 0: targeted CTest 37/37 (Stocks 13, Earn 13, Verify 11; 0.19 s). This is a targeted ordinary Linux build, not a full combined rebuild, fresh installation, GCC sanitizer qualification of these modules, or independent resource-bearing signature proof. Attempted independent synthetic signature fixture generation in the preceding increment was blocked before execution; no signature fixture created. P08/P09 remain open; no hosted CI, new dependency or production source change. Overall 8/12 accepted.

## 2026-12-13 — GCC 16.2 clean installed P08 consumers

Production revision 0785f73 (subsequent 0d2c8f5 changes compatibility documentation only). Previously absent build/p09-gcc16-p08-install and build/p09-gcc16-p08-prefix: GCC 16.2, Ninja, Debug -g0, BUILD_TESTING=OFF, RPC enabled with Boost.JSON 1.83.0 /usr, HTTPS/WSS/Keccak/Secp256k1/Journal/sanitizers disabled. Configure, full production build 291/291 and project-local installation PASS. Three fresh independent consumer trees configured and built against that prefix, including rebuilding installed module interfaces: Verify 11/11 (0.04 s), Earn 13/13 (0.06 s), Stocks 13/13 (0.14 s). Session 97c74d2a-062b-4337-b6c7-02958b05e351 exit 0, 37/37 installed tests. No production source change, hosted CI, cross-compiler ABI claim, full SDK test suite, leak-enabled or independent live-service qualification. P08/P09 remain open; overall 8/12 accepted. Free disk 2.4 GiB; reuse existing trees for subsequent targeted verification.

## 2026-12-13 — GCC installed ReadHttp runtime correction

At 84dce1e, configured existing GCC 16.2 independent ReadHttp consumer with `CMAKE_BUILD_RPATH` pointing to the approved compiler's lib64 directory (local build cache only). Initial build session 3ae21f33-dd69-4880-aad0-1673fface254 failed because installed interfaces predated ADR-0141/0142; no test was run. Rebuilt the affected onchain_read_http target and dependencies in existing RPC-only GCC installation tree, updated the existing prefix, rebuilt consumer and ran all six tests including detailed-errors: session e1b0c195-066a-4644-ae95-8f348a5d78d7 exit 0, 6/6 (0.02 s). This resolves the earlier GLIBCXX_3.4.35 loader failure for this consumer; no host library replacement, hardcoded SDK export RPATH, test exclusion, hosted CI, clean full rebuild or new dependency. GCC HTTPS, other platform qualification and release gates remain open; 8/12 accepted.

## 2026-12-13 — Installed and instrumented Unicode Earn qualification

At ae1ba92, refreshed the existing Clang 23 RPC/Keccak/HTTPS installation from build/p02-rpc, rebuilt standalone Earn and ReadHttp consumers: 14/14 (0.05 s) and 6/6 (0.03 s). Rebuilt the same two SDK test targets in build/p03-rpc-sanitizer, then `cmake -E env ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^(base[.]earn|base[.]read-http)[.]' --output-on-failure --no-tests=error --timeout 30`: 20/20 (0.30 s); session 3674a767-1020-46bd-a388-a935bc76de8a exit 0. Rebuilt onchain_read_http and required Earn dependencies in existing GCC 16.2 RPC-only build/p09-gcc16-p08-install, refreshed its install prefix, configured Earn consumer with approved local GCC runtime RPATH, rebuilt both independent consumers and ran all tests: Earn 14/14 (0.12 s), ReadHttp 6/6 (0.02 s), session 4f52b1d7-675d-4714-afc5-e8468b75f97f exit 0. Total supplemental 60/60 executions. No new production change, hosted CI, full clean SDK regression, installed or instrumented HTTPS requalification of this increment, leak-enabled or non-Linux result. No new documented Earn pagination query contract verified; continuation remains intentionally unimplemented, per ADR-0129. P08/P09 remain open, 8/12 accepted. Prioritize unresolved functional gates rather than repeating completed diagnostic tests.

## 2026-12-13 — Installed Stocks sequence and RPC profile test correction

At dd6fd96, refreshed existing Clang 23 installed prefix and rebuilt independent Stocks consumer: 14/14 (0.09 s). Rebuilt onchain_stocks_tests in build/p03-rpc-sanitizer; ASan/UBSan `ctest --test-dir build/p03-rpc-sanitizer -R '^base[.]stocks[.]' --output-on-failure --no-tests=error --timeout 30` with detect_leaks=0 and halt_on_error=1: 14/14 (0.32 s), session 2efb2edf-f06a-4f4b-901b-b218fd714ffa exit 0. GCC 16.2 RPC-only onchain_stocks target rebuilt, prefix refreshed and standalone Stocks consumer configured with local compiler runtime RPATH, rebuilt and tested: 14/14 (0.10 s), session c94bdb76-d18a-442c-8ff2-8faca8c7b0d8 exit 0. Supplemental 42/42 executions. P09 negative profile test initially rejected the wrong reason because a relative CMAKE_PREFIX_PATH failed to locate the installed package; absolute-path invocation passed. Corrected tests/rpc_profile_negative.py to resolve build/prefix inputs and require that the intended package configuration is actually found before accepting the missing Boost-prefix rejection. Both relative and absolute invocations with build/p09-gcc16-combined, build/p09-gcc16-p08-prefix and /opt/gcc-16.2.0/bin/g++ now pass all four expected rejection checks. Uses existing combined codemodel and RPC-only installed prefix; no fresh combined build claimed. Test-tool correction only; no production code or dependency change, hosted CI, live multi-page sequence, leak-enabled or non-Linux qualification. P08/P09 remain open, 8/12 accepted.

## 2026-12-13 — Installed GCC Earn positions and live Stocks sequences

At 4065367, rebuilt onchain_read_http and Earn dependencies in existing GCC 16.2 RPC-only production tree build/p09-gcc16-p08-install, refreshed its installation, rebuilt standalone Earn and ReadHttp consumers with existing local GCC runtime selection. Earn 15/15 (0.13 s), ReadHttp 7/7 (0.04 s); session 5abd0c27-cd85-4a7e-8686-7152604568ec exit 0. Qualifies ADR-0148/0149 in that scope, not GCC HTTPS. Expanded the existing opt-in public-catalog consumer with two explicit two-page GET scenarios for Stocks catalog and corporate actions, using the installed Https adapter with resolved fixed api.coinbase.com:443, system trust, bounded reply/deadline, exactly one completion, a narrow fixture JSON media profile and owning raw replies held only in memory. Reuse ReadRequest::nextPage, the per-page decoder and actual decodeCatalogSequence/decodeCorporateActionSequence APIs. No credentials, redirect, retry, further traversal, body/cursor logging, wallet or financial action. First run 2/2 (0.92 s), session 24dd7926-96e3-4116-a24b-810598cc9321 exit 0; strengthened first-page record count check, rebuilt and repeated 2/2 (0.87 s), session e04ad6be-0aca-4b9e-a1c6-2aaa30920c89 exit 0. Both scenarios observed one record per page, distinct identities, valid cursor progression and nonempty final continuation. Resolves the bounded live two-page observation gap for ADR-0146/0147, not entire history/catalog, market completeness, deployment or economic trust. No new production source/dependency, hosted CI, full SDK regression, non-Linux or leak-enabled result. Pinned source layout/format and diff checks PASS. P08/P09 remain open, overall 8/12 accepted.

## 2026-12-13 — Independent EVM and GCC primary-name acquisition qualification

At f9f7bd3, extended the existing independent installed Basenames EVM consumer with a separate composed PrimaryNameSession scenario, preserving the manual scenario. Both exercise restricted ASCII with actual SDK EthashKeccak against the same digest-checked synthetic contract runtimes in the existing isolated Anvil fixture; supervisor independently matches each of twelve exact request IDs/methods/parameters and forwards only the fixed reference read sequence. Zero unlocked accounts, no signed transaction, network-disabled disposable node, block and code unchanged during reads. Reconfigured the existing Clang 23 consumer against the refreshed build/p08-clean-f5802a1-prefix, rebuilt and ran `ctest --test-dir build/p08-basenames-evm-consumer -V --no-tests=error`: 2/2 (manual 8.66 s, composed 6.19 s, total 14.86 s), session 7844d820-b7c8-41eb-97fb-6f5f938478f9 exit 0. GCC 16.2 existing combined profile rebuilt onchain_basenames_resolver_rpc_tests; `ctest --test-dir build/p09-gcc16-combined -R '^identity[.]basenames[.]resolver[.]rpc[.]' --output-on-failure --no-tests=error --timeout 30`: 7/7 (0.05 s), session 2e9ac3a8-220c-4010-8ea5-7bdd868f4639 exit 0, covering ADR-0151/0152 scripted Unicode and composed lifecycle cases. Pinned formatter and diff checks pass. No new production code, new dependency, hosted CI, full SDK regression, installed GCC resolver RPC consumer, live deployment, concrete ENSIP-15 provider, full manual pinned-authority audit, leak-enabled or non-Linux qualification. P08/P09 remain open, overall 8/12 accepted. Independent EVM composed restricted-ASCII and ordinary GCC qualification gaps closed; full normalization and live deployment remain separate.

## 2026-12-14 — Installed live Stocks supply comparison (ADR-0183)

At 32dad70, added separately opt-in installed StocksRpc/Https consumer for fixed public AAPLc (Base assets address 0xb200000000000000000000c2e324d24d7eecd1fb; independently published Aave assessment precision 8). No production source or dependency change. Existing Clang tree lacked unrelated archives; reused GCC 16.2 RPC production tree with HTTPS explicitly enabled, Debug -g0, BUILD_TESTING=OFF; full enabled library build and project-local installation PASS (session 729f3672-c394-4624-b22d-95db9b4f0087 exit 0, 289.730 s). Fresh GCC installed consumer with explicit local runtime RPATH and /usr Boost/OpenSSL prefixes: build 56/56, CTest PASS 5/5 (1.29 s), including independent installed scripted cases and live 1/1 (1.26 s), session 485161a1-3a19-478e-926d-d4d0aa9bd199 exit 0 (48.589 s). One public authenticated TLS GET and seven read-only RPC calls with shared 45-second deadline, no wallet/credentials/transactions. Actual chain 8453 provider-reported finalized block 70246282 hash 0x7ba24dffb3a853832b2c60e0529d101c57e6abecde0653446b54d0bbbc955194, precision 8, API and chain atomic supply both 731151641460, equal. Documented JSON number<double> may lose precision; no rounding or inferred common block anchor. One observed equality, not independently audited B20 implementation, economic backing, synchronized accuracy or consensus proof. Pinned format and diff check PASS; full SDK regression, fresh sanitizer, other platforms and comprehensive manual authority audit NOT VERIFIED. No hosted CI. P08 remains open, 8/12 accepted. Disk 4.1 GiB free. Next independent gates: native ENSIP-15, authorized Verify attestation evidence, non-Linux and security qualification; no acceptance waiver.

## 2026-12-14 — Installed public Upshift queue configuration comparison (ADR-0186)

At 03510f8, extended the existing opt-in public Earn vault consumer with fixed published Clearstar cbXRP separate-share Upshift policy and queue comparison mode, reusing the installed EarnRpc session, bounded TLS/JSON GET and finalized-block preflight. GCC 16.2 Debug RPC/HTTPS production build refreshed and installed, fresh standalone public-catalog consumer configured with explicit local GCC runtime RPATH and host dependency prefixes; target build 52/52, targeted CTest PASS 1/1 (2.33 s), session 781c3cea-07a6-4831-800b-94f33afa1ac4 exit 0 (102.374 s). One public GET and twelve read-only RPC calls (2+10), chain 8453, provider-reported finalized block 70250075 hash 0xafc0a86619f1e80ad1dfced3b923962504a6ace9e81a8e285edd5e04ab68eb7f. Both pause flags false, lag 259200 seconds; all three comparisons equal. No common API block anchor or independent consensus/source-to-bytecode provenance, actual queue maturity or withdrawal authorization. Pinned formatter/layout and diff check PASS. No production source or dependency change, unrelated live test repetition, hosted CI, full SDK regression, fresh sanitizer, standalone scripted queue suite, non-Linux or full manual authority audit claimed. P08 remains open; overall 8/12 accepted. Free disk 4.0 GiB. Next independent gates: authorized Verify evidence, full ENSIP-15 native qualification, platform and security gates; do not substitute additional unrelated tests for phase acceptance.

## 2026-12-14 — Mandatory OpenSSL >= 3.5 policy and current package (ADR-0190)

Owner explicitly required every OpenSSL-dependent component to use at least 3.5. At 63f3e06 replaced exact 3.0.13 root/installed CMake requirements with 3.5 minimum, updated both diagnostic probe projects, compile-time header floor and runtime libcrypto guard in shared HTTPS engine and both WSS factories, existing TrustConfiguration failure, no public API or dependency graph change. Recorded requirement in AGENTS, REQUIREMENTS, API, compatibility, dependency metadata and CI docs. Existing /opt/openssl-3.5.9 selected explicitly for development, no system install or global loader changes; release candidate 3.5.10 remains unqualified. Clang 23.1.6 existing RPC/HTTPS/WSS/Keccak Debug tree configured and built affected transport tests, session 6b9c6a75-18c9-4d17-b99e-52bdd37b1190 exit 0 (121.928 s), direct HTTPS/WSS CTest 20/20 (9.59 s), lexical and affected compiler scans PASS. GCC 16.2 Debug RPC/HTTPS/WSS production build and install PASS, session 1cc09327-58d8-412a-b799-b3a7dcd196ef exit 0 (135.057 s). Fresh standalone network-version installed consumer build 19/19 and CTest 1/1 (0.11 s), session 2e3ffa09-092d-4479-a93a-cad0fb55ce5f exit 0 (44.687 s), actual OpenSSL headers/libcrypto runtime 3.5.9, four factories succeeded with explicit local CA, no network I/O. Source/installed HTTPS/WSS old-version negative script 4/4 PASS. Fresh standalone Crypto Keccak probe PASS 3.5.9; existing incidental host secp diagnostic not candidate qualification. Standalone network probe not separately built. Current GCC installation 188 files, 55 targets, 5 direct external links, inventory SHA-256 cc6c175947de004166585aeafa4596ed6af538b895d927f5263fd29280a704df; incomplete BOM schema PASS, SHA-256 01d8744a39a79ff1e516e1980e17098c95ba1e1ed49488639d2fad3668488b07. Historical 3.0 evidence no longer qualifies current TLS profile. No full regression, actual resolved libssl identity, fresh sanitizer/leaks, public live new TLS prefix, production 3.5.10 provenance, non-Linux, full authority audit, hosted CI or release claimed. Free disk 3.1 GiB. P08/P09/P10/P11 remain open; overall 8/12 accepted. Next acceptance inputs: authorized native ENSIP-15 archive, valid Verify service evidence, non-Linux toolchains, trusted public keys and patched OpenSSL 3.5.10 provider, leak-capable runner, approved SDK license. Do not bypass restrictions or waive gates.

## 2026-12-14 — Public live TLS trust under OpenSSL 3.5 (ADR-0191)

At 4225914, added shared optional ONCHAIN_LIVE_CA_FILE setting across all ten standalone public live consumer projects. Separate /opt/openssl-3.5.9 default CA directory empty, no cert.pem observed. Explicit operator-selected CA path checked and supplied as SSL_CERT_FILE only to live-labeled CTest processes; no global trust change, no exclusive trust/pinning claim, existing TLS peer and hostname verification unchanged. Reconfigured installed GCC 16.2 public-catalogs consumer with matching 3.5.9 provider paths and /etc/ssl/certs/ca-certificates.crt; CTest listing verified selected CA environment. Built public_earn_vault_smoke (24/24 final steps), session 68db4845-43a2-476f-bec1-8b2c407a7e06 exit 0 (30.961 s), targeted public-catalog.earn-queue-comparison PASS 1/1 (2.38 s). Actual public Earn GET and twelve bounded RPC reads at provider-reported finalized Base block 70273071 hash 0xac5c8f42baa37d3f8520376d05bb19fb5d3ea78631f06749f9ec3427eb835c75; both pause flags false, lag 259200 seconds, all three comparisons equal; no common API block anchor. Other nine live projects wired but not rerun. No production code, dependencies, full regression, new sanitizer/leaks, non-Linux, complete authority audit or hosted CI. P08/P09/P10/P11 remain open, 8/12 accepted; OpenSSL 3.5.10 candidate independent patch/provenance still open. Disk 2.9 GiB. Remaining independent inputs unchanged.

## 2026-12-14 — P09 native desktop qualification gate and current Linux Release

At 64b37c5, added the explicit native-platform mode to the existing local
CI driver and standalone tests/fixtures/native-platform CMake probe. The
fresh workspace, exact requested host/configured OS, host processor, actual
compiler target macros, 64-bit pointer width and successful execution are
required before running baseline or native-journal verification. No system
provisioning, new dependency, cross-compile-as-native claim, or hosted CI.
The probe is process identity, not independent physical machine or translation
layer provenance. Android/iOS/WASM are outside this desktop driver.

V2 local driver diagnostic: `python3 scripts/ci/run.py native-platform --work build/p09-native-linux-probe-64b37c5 --cxx /usr/bin/clang++-23 --target-system Linux --target-arch x86_64 --platform-profile preflight` exit 0; actual native compile/run PASS. Three negative invocations rejected the requested Windows target, requested ARM64 host architecture, and reused nonempty work directory, respectively. The diagnostic mode explicitly reports SDK platform qualification NOT VERIFIED. Full driver dispatch profiles reuse the existing baseline/journal functions; they were not separately executed in this increment.

Completed the previously interrupted fresh Clang 23.1.6 Linux x86-64
Release default build (initial session 23d3f042-3e7a-48f7-a332-b835a02c4fa1,
158/323 before deliberate interruption; resumed 165/165). No production or
root build/test topology change between 1d0d1e3 and 64b37c5; source changes
in this increment are qualification tools only. Session
e19767bb-20c5-4821-a336-637cd9929454 exit 0 (227.271 s):
`cmake --build build/p11-current-linux-default --parallel 1`, complete
CTest 119/119 (0.91 s), lexical and actual Release codemodel/P1689 graph,
negative architecture tests (removed prior hardcoded Debug argument),
install into previously absent build/p11-current-linux-prefix; fresh
standalone tests/consumer configure with same Clang, Ninja, Release and
absolute prefix, build 154/154, CTest 58/58 (0.19 s), including installed
signing and provider-isolation tests. 177/177 combined executions. Existing
base_attribution_tests.cpp missing-services-initializer warning observed,
not introduced here. Pinned knowledge contract and diff checks PASS.
Default neutral profile only: optional RPC, HTTPS, WSS, concrete crypto,
native journal, sanitizers and offline ENS corpus option disabled. No full
all-enabled or leak-enabled requalification, no release authorization.

P09 functional framework-neutral signer and Linux default Release evidence
are complete for this scope. Actual current macOS/Windows x86-64/ARM64,
Linux ARM64 and Android/iOS/WASM qualification remains unavailable; configured
SSH profiles empty and no authorized alternate target runner available.
Use docs/CI.md native-platform commands on authorized desktops, then qualify
mobile/WASM separately without lowering C++26 or STL/module requirements.
P09 remains 0/1 and overall 8/12; no gate waiver. P08 remains separately
blocked on owner-arranged Verify access. No P10/P11 acceptance claim.

## 2026-12-14 — Owner-approved P09 development acceptance

The owner explicitly deferred unavailable target execution environments and
authorized closing P09 if its functional logic is verified. Reconciled clean
main at d9f1adfe5f948a78f287cdebda43a783ac081a42. The framework-neutral
CallbackSigner and AsyncSession contracts, canonical signature validation,
single-use correlation, cancellation and reconciliation behavior have actual
prior installed normal/instrumented crypto-consumer evidence; the current
Linux x86-64 default Release SDK and independent installed consumer passed
119/119 and 58/58 respectively, with actual and negative architecture checks.
The native desktop preflight has actual Linux compile/run and three rejection
observations. This is sufficient for development acceptance on the tested
configuration under the owner's revised gate timing. P09: 1/1; overall 9/12
(75.0%, unweighted development package coverage).

No additional executable tests are claimed in this documentation-only
acceptance change. Current Windows/macOS x86-64 and ARM64, Linux ARM64,
Android/iOS/WASM and their applicable native journal/provider/runtime profiles
remain NOT VERIFIED; they are retained as mandatory independent P10/P11
qualification work. Historical platform evidence is not current evidence.
No portability guarantee, new dependency, release, production approval or
security waiver. P08 independent service/deployment evidence remains open;
P10 supplemental work is eligible, formal P10 acceptance still requires
P08 and the independent security/platform gates. Next eligible work: reconcile
the numerical safety audit and existing P10 threat model, then address
independent provenance, leak diagnostics and measured performance evidence
without hosted CI or unauthorized system changes.
