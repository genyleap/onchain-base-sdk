# Independent CI and release qualification

Owner-approved 2026-12-11. The development server remains restricted; no security policy or system dependency changes there. The GitHub-hosted workflows provision their own disposable runners. No publishing, deployment, fund movement, private-key material, or write-scoped workflow token. Checkout is pinned to the observed actions/checkout v5.0.0 commit, with credential persistence disabled.

| Workflow | Trigger | Scope |
|---|---|---|
| ci.yml | manual only | Linux candidate toolchain, clean default configure/build/CTest, actual and lexical architecture and negative checks, independent installed importer |
| security.yml | manual only | Separate provenance and diagnostic jobs; explicit exact provider sources, instrumented native C archives and SDK, leak-enabled CTest/replay/importer, bounded fuzz |
| platforms.yml | manual only | macOS 26 (arm64/x64) and Windows (arm64/x64) candidate configure/build/test/installed consumer; not support declarations |

Linux uses the signed LLVM APT archive, checking its published key fingerprint (https://apt.llvm.org/), Clang 23, GCC 14 libstdc++ candidate, CMake 4.5.1 from PyPI and Ninja. The runner records observed versions; the compiler package patch versions and runner images are not immutable pins. macOS selects Homebrew GCC 15/libstdc++ as the next candidate after LLVM 22/libc++ failed the required transport feature probe; Windows selects official LLVM 22.1.8 native archives with pinned SHA-256 digests and the native Visual Studio SDK environment. All candidates must meet the same compiler/STL/module feature probes. A failed or unavailable candidate remains unqualified. As directed by the owner on 2026-12-13, all hosted workflows are manual-only. Routine development qualification runs on the development server with CMake, Ninja, CTest, local architecture checks and applicable sanitizers; pushes and pull requests do not initiate these workflows. Hosted qualification requires a separate explicit owner instruction and available runner capacity. No security or release gate is waived; unavailable platform/provenance/leak qualification stays open. Windows archive digest pins provide integrity against the recorded release artifacts, not independent signature or production toolchain qualification.

## Independent provenance

Repository owner must obtain and independently validate the public OpenPGP certificates for the exact signing fingerprints in dependencies.json. Set repository Actions variables `SECP256K1_TRUSTED_PUBLIC_KEY` and `ETHASH_TRUSTED_PUBLIC_KEY` to their approved armored PUBLIC certificates, not private keys or signing secrets. No automatic keyserver lookup or trust-on-first-use. The job imports into an isolated temporary build-local keyring, compares exact tag/commit pins and clean state, checks Git's valid signature status and exact signing fingerprint; missing certificates fail closed. Hosted GitHub tag assertions remain separate evidence. Never mark provenance verified merely because the job definition exists.

Security diagnostics use detect_leaks=1 on the SDK tests, upstream replay and installed consumer. The existing bounded fuzz fixture separately has leak detection disabled by its CTest environment; this is not used to satisfy the LSan gate. Both diagnostic and provenance jobs must pass before reporting those security gates satisfied. External audit, wider conformance, platform and P10/P11 gates remain mandatory. No continue-on-error or automatic release.

## Local validation

```sh
python3 scripts/ci/run.py baseline --work build/ci-local-validation --cxx /usr/bin/clang++-23
```

Security/provenance and OS provisioning are intended for compatible authorized hosted runners; do not run setup-linux.sh on the development server. CI configuration and locally verified behavior do not establish hosted success. Review actual job results and the exact commit in GitHub Actions, and record any failures in VERIFICATION.md. No guarantee of runner availability, free minutes, or platform compatibility.

## First hosted evidence

Commit 2002e465b65c883e8cd828aac4e969496da0b85c: Linux baseline run 48750846700 passed. Security run 48750846692 failed overall because provenance job 149865920011 rejected the missing SECP256K1_TRUSTED_PUBLIC_KEY variable. Diagnostics job 149865920720 succeeded on Ubuntu 24.04, Clang 23.1.8: native provider builds and combined CTest 21/21, replay 1/1 and installed crypto 1/1 with detect_leaks=1; fuzz suite 5/5 with fixture leak detection off. This is observed P01 hosted LSan evidence, not a production review or blanket leak guarantee for subsequent changes. Platform workflow remains manual/not run.

## Transport and RPC candidate

At f14eb330ad3544bb0c9412081c59499ca16decaf hosted Linux baseline run 48751914408 succeeded. Security run 48751914571 failed overall for missing trusted public-key variables, but diagnostics job 149869522989 succeeded (leak-enabled combined CTest 24/24, installed crypto 1/1, upstream Keccak replay 1/1, fuzz suite 5/5; fixture fuzz leak detection off). New rpc-diagnostics job provisions distribution libboost-json1.83-dev on the hosted Ubuntu runner only and invokes scripts/ci/run.py rpc --work build/ci-rpc --boost-prefix /usr. It qualifies the optional codec's SDK/SAX-template ASan/UBSan/LSan, installed component/isolation, actual and negative graph tests, missing-prefix rejections and 25,000-execution fuzz fixture (leak detection off for fuzz). Prebuilt Boost is not independently instrumented or provenance-qualified. New job not yet observed at this checkpoint.

## RPC codec hosted evidence and client qualification

Commit 0db05bf028eeec366730c4010ca04cea0e61661c: baseline run 48756889206 passed; security run 48756889316 failed overall because provenance job 149886519314 failed. Diagnostics job 149886518717 and new rpc-diagnostics job 149886519216 succeeded. RPC candidate CTest 26/26 with leaks enabled, installed codec 4/4, ordinary consumer 1/1 and bounded RPC fuzz passed. Prebuilt Boost remains uninstrumented. The next revision extends rpc-diagnostics with an independent installed RpcClient importer; hosted evidence for that revision is pending. No signature or platform qualification inferred.

## RPC client hosted evidence

Commit 7cc4e06030b3b571c70b5bb450e63ef14b40cf4b: baseline run 48762321745 succeeded; security run 48762321757 failed overall (provenance job 149905127611 failed), diagnostics 149905127147 and rpc-diagnostics 149905127654 succeeded. Observed RPC job logs: Clang 23.1.8, 30/30 leak-enabled SDK tests, codec 4/4 and client 4/4 installed tests, ordinary consumer 1/1, profile negatives and bounded RPC fuzz 2/2 including corpus setup (fuzz leak detection off). Independent signature and broader platform/security qualification remain open.

## HTTPS candidate qualification

The new https-diagnostics job provisions the distribution Boost 1.83 headers and OpenSSL development package on the disposable hosted Ubuntu runner, then invokes scripts/ci/run.py https --work build/ci-https --boost-prefix /usr --openssl-prefix /usr. Configure requires exact Boost 1.83.0 and OpenSSL 3.0.13 within the selected prefixes; different installed versions fail closed rather than silently changing the candidate. It covers leak-enabled SDK HTTPS loopback, certificate trust/hostname checks, limits and cancellation, actual/negative architecture, installed HTTPS and ordinary consumers and prefix/profile negative tests. System libraries are not separately instrumented. No live remote service or production credentials. New job not yet observed.

## Hosted HTTPS evidence and combined RPC/HTTPS qualification

Commit 6a0ef72281f0008b75db338a2963036bf677dad3: baseline run 48765583203 passed; security run 48765583399 failed overall because provenance job 149916330483 failed. Diagnostics job 149916330611, RPC job 149916329938 and HTTPS job 149916330567 succeeded. Observed HTTPS job logs: Clang 23.1.8, leak-enabled SDK CTest 26/26, installed HTTPS 4/4 and ordinary 1/1, negative prefix/profile checks. This is hosted evidence for that revision, not a general production leak or security guarantee.

The next HTTPS diagnostic revision enables both RPC and HTTPS profiles and the explicit rpc_https integration test profile, provisions libboost-json1.83-dev and libssl-dev, and runs actual loopback TCP/TLS/HTTP POST with the RPC Client. It tests a simulated Base Sepolia chain ID, correlated remote errors, wrong IDs, cancellation after send and HTTP rate limiting. Extended HTTPS cases cover truncated response, explicit cancellation before I/O, destruction with accepted I/O and deadline after send. Independent installed combined consumer requests RpcClient and Https together; HTTPS-only and ordinary consumer isolation remain checked. No live Base service, automatic DNS or WebSocket qualification implied. New hosted results pending.

## Hosted combined composition evidence

Commit 2cbc3f8b6ffe8f28c945a2d1f14de748f7c9a480: baseline run 48772834858 succeeded; security run 48772834374 concluded failure due to provenance job 149941103478. Diagnostics 149941103687, RPC 149941105598 and combined HTTPS/RPC 149941103120 succeeded. The latter logs show Clang 23.1.8, leak-enabled CTest 40/40, installed HTTPS 5/5, installed combined RPC/HTTPS 5/5, ordinary 1/1 and negative profile/prefix checks. New DNS test enters the existing SDK and HTTPS installed suites, without a separate live service. Requalification for its revision remains pending.

## Hosted DNS evidence

Commit 26365a93e8ef2030e2e0e8944333bf5bf1f3f8e8: baseline 48774597832 succeeded. Security run 48774597708 failed overall, provenance 149947102283 failed; diagnostics 149947102717, RPC 149947102591 and HTTPS/RPC 149947102610 passed. Observed combined logs: Clang 23.1.8, leak-enabled 41/41 including https.dns, installed HTTPS 6/6, installed combined 5/5, ordinary 1/1. This remains localhost system resolution, not external DNS qualification.

## WSS qualification path

The existing HTTPS diagnostic job now also enables the separately opt-in WSS target, adds the wss actual/negative architecture profile, missing-prefix/profile negatives and independent WSS installed consumer. HTTPS-only and ordinary imports continue to check component isolation. Hosted CI uses the same exact distribution candidate versions and leak-enabled test invocation; no new dependency provisioning or public service. WSS hosted evidence is pending.

## Hosted WSS evidence

Commit 407fa60feab00add4460da6890d97efe4f3e7f7e: baseline 48777210876 passed. Security run 48777210952 failed overall, provenance 149956063432 failed; diagnostics 149956063780, RPC 149956063726 and combined HTTPS/RPC/WSS 149956063842 succeeded. Observed Clang 23.1.8 logs: leak-enabled network suite 45/45, installed HTTPS 6/6, WSS 4/4, combined RPC/HTTPS 5/5, ordinary 1/1. The next revision extends the combined job with the rpc_wss architecture profile and an independent RPC/WSS installed consumer; its hosted evidence is pending.

## Hosted one-shot RPC/WSS composition evidence

Commit 80d6b3e62f3144f304cb44f0b967b60cb2baec59: baseline 48778823770 passed. Security run 48778823932 failed overall; provenance 149961582045 failed, diagnostics 149961581672, RPC 149961582174 and network 149961582083 passed. Observed Clang 23.1.8 network job logs: leak-enabled CTest 51/51, installed HTTPS 6/6, WSS 4/4, RPC/WSS 6/6, RPC/HTTPS 5/5 and ordinary 1/1. The inbound classification revision adds a codec test and extends the existing RPC fuzz harness; its hosted evidence is pending.

## Hosted inbound classification evidence

Commit a3dc5f72d630589acc9da18383f6a1ead1185b02: baseline 48780305910 passed; security run 48780305668 failed overall because provenance 149966682895 failed. Diagnostics 149966682828, RPC 149966682524 and network 149966683335 passed. Observed network logs Clang 23.1.8, leak-enabled 52/52 including inbound classification, installed HTTPS 6/6, WSS 4/4, RPC/WSS 6/6, RPC/HTTPS 5/5, ordinary 1/1. Persistent WSS session cases enter the existing optional WSS suite and installed WSS consumer. New hosted session results pending.

## Hosted sequential persistent WSS evidence

Commit 02b6af30fcc7c0ecbf99b3306c0474f3bbc9d678: baseline run 48785246220 passed. Security run 48785246143 failed overall because provenance 149983808271 failed; diagnostics 149983807943, RPC 149983808265 and network 149983808349 passed. Observed network logs: Clang 23.1.8, leak-enabled network 55/55, installed HTTPS 6/6, WSS 7/7, RPC/WSS 6/6, RPC/HTTPS 5/5, ordinary 1/1. Next revision adds router unit and actual persistent RPC/WSS routing cases to existing installed and SDK suites. Hosted router evidence pending.

## Hosted bounded session routing evidence

Commit a7ce8443135416cf3d9b6e85a58f1f814b696fe6: baseline run 48789412163 passed. Security run 48789412120 failed overall because provenance 149998181252 failed; diagnostics 149998180947, RPC 149998181290 and network 149998181488 passed. Observed network logs: Clang 23.1.8, leak-enabled network 58/58, installed HTTPS 6/6, WSS 7/7, RPC/WSS 8/8, RPC/HTTPS 5/5, ordinary 1/1. New session fault/control-frame suite enters existing WSS and installed WSS targets; new hosted evidence pending.

## Hosted lifecycle and public read-only smoke evidence

Commit 5843eff8d22cd43615ec7a1c3323bcea0d75e4de: baseline 48791275708 passed. Security run 48791275717 failed overall, provenance 150004689131 failed; diagnostics 150004689304, RPC 150004688729 and network 150004689293 passed. Network logs show Clang 23.1.8, leak-enabled 61/61, installed HTTPS 6/6, WSS 10/10, RPC/WSS 8/8, RPC/HTTPS 5/5, ordinary 1/1.

The next revision adds tests/consumer/base-sepolia to the installed network qualification path with ONCHAIN_RUN_LIVE_SEPOLIA=OFF explicitly. Hosted offline smoke evidence pending. Public live verification performed separately on the development host, not in automatic CI; see P02_EXIT_REVIEW.md.
