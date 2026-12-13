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
