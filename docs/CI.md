# Server-only verification and release qualification

Owner directive, 2026-12-13: all GitHub Actions workflow definitions are removed.
GitHub is used for source control only. Execute qualification on the authorized
development server or explicitly authorized local platform. Historical hosted
evidence below is retained for traceability only and is not current qualification.

| Local verification | Entry point |
|---|---|
| Baseline | scripts/ci/run.py baseline |
| Native desktop qualification (explicit OS/ISA) | scripts/ci/run.py native-platform |
| RPC and HTTPS | scripts/ci/run.py rpc / https |
| Journal profiles | scripts/ci/run.py journal / journal-native / journal-rpc |
| Security diagnostics | scripts/ci/run.py security |
| Independent provenance | scripts/ci/run.py provenance |

Current network qualification requires an explicit OpenSSL >= 3.5 prefix
and exact Boost 1.83.0. Supply `--openssl-prefix` pointing to a compatible
installation; do not use `/usr` if it only provides OpenSSL 3.0. Historical
commands below preserve the provider versions that ran at their revisions.
No GitHub Actions execution is permitted.

The scripts are reusable local test drivers; they do not dispatch hosted jobs.
Use existing approved toolchains, dependency prefixes and build caches.
Do not run scripts/ci/setup-linux.sh or modify server system dependencies
without separate authorization. No publishing, deployment, financial action,
or credential handling is authorized by this policy.

For opt-in public live consumer tests using a separately installed OpenSSL,
set `-DONCHAIN_LIVE_CA_FILE=/path/to/approved-ca-bundle.pem` when configuring
the standalone consumer. The shared live-trust.cmake helper applies
`SSL_CERT_FILE` only to tests labeled live, preserving offline fixtures and
the caller's environment. The file must exist; the setting is optional and
does not replace peer or hostname verification. It overrides OpenSSL's
default trust-file lookup, not the default trust-directory lookup and not
an exclusive or pinned trust policy. Select the bundle independently.
For production integration, the existing endpoint/origin caFile field
supports explicit trust configuration without depending on CTest.

## Local validation

```sh
cmake --build build/p02-rpc --parallel 1
ctest --test-dir build/p02-rpc --output-on-failure --no-tests=error
python3 scripts/check-architecture.py architecture.json
python3 scripts/check-build-architecture.py architecture.json build/p02-rpc --config Debug --profile rpc --profile keccak --profile https --profile rpc_https
```

For non-system GCC toolchains, use the same approved compiler and matching C++ runtime for both SDK and installed consumer. If the consumer links successfully but fails at startup with a missing GLIBCXX symbol version, configure its local build with `-DCMAKE_BUILD_RPATH=<approved-compiler-runtime-directory>`, rebuild and rerun all affected tests. Keep this path in the local build configuration, not exported SDK targets. Do not replace host libraries. Ensure the installed module interfaces and archives match the tested revision before building consumers.

For a clean baseline when resources permit:

```sh
python3 scripts/ci/run.py baseline --work build/ci-local-validation --cxx /usr/bin/clang++-23
```

## Native desktop platform acceptance (P09)

On each authorized desktop runner, use an independently provisioned CMake
4.5+, Ninja and eligible C++26 compiler/STL. Select the actual native system
(`Linux`, `Darwin` or `Windows`) and process architecture (`x86_64` or
`arm64`). Use a different fresh, empty work directory for each profile:

```sh
python3 scripts/ci/run.py native-platform --work build/p09-native-baseline --cxx /path/to/approved/compiler --target-system Darwin --target-arch arm64
python3 scripts/ci/run.py native-platform --work build/p09-native-journal --cxx /path/to/approved/compiler --target-system Darwin --target-arch arm64 --platform-profile journal-native
```

The native platform preflight verifies the host and configured OS, host
processor, actual compiled target macros, 64-bit pointer width and a
successful execution. It rejects cross-configuration and host mismatches,
then runs the existing full SDK, graph/negative, installation and independent
consumer checks. The journal profile additionally requires the existing
platform-specific filesystem and durability contract; no relaxed fallback.
`--platform-profile preflight` is diagnostic only and never qualifies the
SDK. Retain actual commands, exact commit, compiler/runtime and complete
results for each profile. This is process/target identity evidence, not
independent physical machine or emulator provenance; the operator must
identify the authorized runner and any translation layer. Android, iOS and
WASM need their own toolchain/runtime profiles and are not covered by this
desktop driver. No system provisioning, new runtime dependency, hosted CI
or publication is performed.

Independent provenance requires owner-approved public OpenPGP certificates
matching dependencies.json; the local provenance driver must fail closed
without them. No private keys or automatic keyserver trust. Security diagnostics
require leak-enabled evidence for applicable gates; fuzz fixtures with leaks
disabled do not satisfy that requirement. Missing platform/toolchain, trust
inputs, security or release evidence remains an open gate. Preserve exact
revision, executed command, environment and result in VERIFICATION.md.
Do not restore or dispatch hosted workflows.

## Historical hosted evidence (archived)

The following entries describe past revisions and removed workflows only.
They do not authorize future GitHub Actions usage.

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
