# P10 — Security and performance exit review

Date: 2026-12-14. Reviewed base: 5f70d1ab6377364cc4b00898632768b5a0e9164e.
Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af.
This is a first-party evidence reconciliation, not an independent security
audit or production approval.

| Acceptance area | Observed evidence | Disposition |
|---|---|---|
| Threat model and trust boundaries | THREAT_MODEL.md scoped contract review; explicit approval, bounded untrusted inputs, conservative delivery/reconciliation | Local review recorded; independent full security review open |
| Numerical safety | TYPE_SYSTEM_AUDIT.md risk-based screening, arithmetic bounds, 21 targeted executions | Local evidence recorded; exhaustive proof and independent review open |
| Fuzz/sanitizer/fault evidence | FUZZING.md and phase exit reviews; native ENS pinned corpus under ASan/UBSan and new 25,000-run local property campaign | Targeted PASS; current all-profile integrated run, leak-enabled runner and independent review open |
| Performance | PERFORMANCE.md, 17 representative optimized synthetic workloads with checksum validation | Initial measured baseline; cold/concurrent/network/storage, memory and controlled repeat measurements open; no approved SLA |
| Provider trust | Explicit OpenSSL >=3.5, version and selection probes, development 3.5.9; candidate 3.5.10 and other provider pins | Independent approved source trust, exact patched binary and transitive identities open |
| Distribution inventory | Current Linux neutral installed package 105 files / 32 targets / zero direct external CMake link requirements; deterministic incomplete CycloneDX 1.6 | Scoped integrity and schema PASS; complete transitive SBOM, license and vulnerability review open |
| Prior phase and platforms | P09 development accepted by owner; P08 live independent Verify/deployment evidence open | P08 acceptance dependency and deferred native/mobile/WASM execution qualification open |

## Native ENS property campaign

New test-only fuzz_ensip15 exercises actual project-owned raw and bounded ENS
normalization and canonical NFC/NFD. For accepted bounded names check the
raw result agrees, exact byte/label ceilings, and idempotence; for Unicode
canonical forms check idempotence and both NFC/NFD conversions. Deterministic
public seeds and the existing 4096-byte input cap, 25,000-run budget, seed
20261211, 5 s input timeout, 1024 MiB RSS limit. No production source change,
foreign normalization library, secrets, external target, or network.

Clang 23.1.6 RelWithDebInfo; existing neutral fuzz build
build/p06-events-fuzz, actual SDK and harness instrumented. Configure PASS,
target build 40/40 PASS, seed and campaign CTest 2/2 PASS (25.12 s);
session 8e311a3b-ca38-4ac8-8861-bc392e88d7d1 exit 0. 25,000 executions,
661 coverage counters, 3351 features, peak RSS 251 MiB; observed maximum
generated length 256 bytes (configured ceiling 4096). No sanitizer or
property failure observed; detect_leaks=0, not exhaustive, not a finding of
absence of vulnerabilities, no external audit. Existing full reference
corpus and boundary qualification remains complementary. Pinned layout
and diff checks PASS.

## Historical exit disposition (superseded for development by the final decision below)

P10 remains unaccepted. The owner authorized deferral of P09 platform
execution, not a false security pass or removal of P10/P11 production
requirements. Do not substitute further synthetic tests for independent
trust inputs. Obtain authorized exact provider revisions and binary
provenance, independently approved public verification keys, a
leak-capable runner and independent security reviewer; complete the
remaining controlled measurements and applicable target matrix. P08
must be resolved for formal P10 acceptance. No new dependency or hosted CI.

## Local engineering closure and release handoff (2026-12-14)

Owner requested completion and closure. On the observed f1e23b3c8f06c3a0970989c48df47c3a179aa8bd development revision, the local engineering work recorded above is closed. This is an explicit local-work disposition, not a revision of original acceptance criteria or a production pass. The retained neutral Release inventory and incomplete BOM were rechecked byte-for-byte against the installed prefix; both hashes matched the preceding evidence, and the pinned CycloneDX schema passed. No production code or root build topology changed since the recorded Release qualification. No new executable test result is inferred. The canonical release handoff in ROADMAP.md retains all outstanding independent inputs, additional controlled performance evidence, current applicable profiles and authorization requirements. Reopen local work only for a concrete correction or remaining gate. Local engineering closure: 11/12 (91.7%); original acceptance: 9/12 (75.0%). P08 remains open. No publication, license grant or security approval is inferred.

## Installed native ENSIP-15 first-call and concurrent baseline (2026-12-14)

At 637029e, added a standalone C++26 Release benchmark using only
OnchainBaseSdk::BasenamesEnsip15 and the standard threading facilities.
The actual package was copied to build/p11-relocated-prefix-637029e and its
105-file inventory matched the original retained digest. Fresh Clang 23.1.6
consumer build 16/16, resolved package and archive paths in relocated prefix.
Five fixed public ASCII/Unicode/emoji fixtures; every operation validates exact
normalized bytes. Two discarded warm-up batches and 15 measured batches,
10,000 operations per single-worker batch or 20,000 per two-worker batch.
Two-worker case includes jthread creation and join, sharing a const normalizer.
First-call measurement is a single observation per process, not a controlled
cold-cache distribution. Timings are batch-average ns/operation, not individual
latency percentiles.

| Metric | Run 1 | Run 2 |
|---|---:|---:|
| First call (ns) | 36473.0 | 32370.0 |
| One worker min/median/max (ns/op) | 1882.5/1960.1/10025.6 | 1879.6/1957.4/3876.0 |
| Two workers min/median/max (ns/op) | 1929.8/1992.3/2996.4 | 1982.1/2424.7/4263.7 |

Both CTests 1/1 PASS (1.28 and 1.25 s); 1,020,002 exact-result checks
including warmups and first calls. Session a2d4e145-2a5c-43b8-b024-66e8e3f4ea49
exit 0. Single exposed CPU, uncontrolled background load/frequency, no
parallel scaling, race-freedom, throughput SLA or optimization claim.
Network/storage/resource and controlled cold/concurrency measurements remain
open. No production source change or new library.

Reproduce with a compatible already-qualified neutral install:
```sh
cmake -S tests/benchmark/installed-ensip15 -B build/installed-ensip15-benchmark -G Ninja \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=/usr/bin/clang++-23 \
  -DCMAKE_PREFIX_PATH=/absolute/path/to/qualified/prefix
cmake --build build/installed-ensip15-benchmark --parallel 1
ctest --test-dir build/installed-ensip15-benchmark -V --no-tests=error
```

## 2026-12-14 — Native Journal, HTTPS and process-resource measurements

At bbf6336, test-only standalone current-source Release IO benchmark
(Journal/Keccak/HTTPS, Clang 23.1.6, OpenSSL 3.5.9, XFS): corrected initial
CMake source-directory path, build 68/68; two CTests 1/1 PASS (7.74 and
7.56 s), session aedb7340-6bac-4d2c-87da-44c03fc53734 exit 0.
544 reservations and 544 exact identity loads, 68 exact verified TLS
loopback exchanges; median reserve 15.245/15.283 ms, load 13.609/14.935 us,
HTTPS 4 bytes 2.881/3.027 ms and 4096 bytes 2.944/3.747 ms; peak process RSS
15364/15460 KiB. Full min/median/max, methodology and caveats in PERFORMANCE.md.
No production code change, new dependency, external endpoint, hosted CI or
production approval. Supplemental network/storage and process-resource
baseline now exists; controlled measurements, independent security/provider
trust, P08 service access and deferred P11 platform/license/release gates
remain. Local disposition 11/12 (91.7%); original acceptance 9/12 (75%).

## 2026-12-14 — Actual runtime provider file selection and hashes

At 6bad221, added opt-in test-only Linux runtime-evidence target to the
current-source Release I/O project. Actual HTTPS factory and Keccak
known-answer check; concrete loaded OpenSSL SSL/Crypto symbol-file
identity versus selected CMake paths, bounded self-loader image file
enumeration and on-disk hashes, no external request. Configure PASS,
build 10/10, CTest selection/mismatch 2/2 PASS (0.36 s), exact wrong-file
rejection status 3; session dfc6290c-96b9-4c16-98a5-4e99704d1390 exit 0.
OpenSSL 3.5.9, Boost 1_83 headers, seven loaded DSO files plus executable
and static Keccak link input; independent hashlib comparison 9/9.
Actual Ninja link path checked. Clean pinned ethash/secp source tag/commit
identities rechecked. See DEPENDENCIES.md for exact SHA-256 evidence,
reproduction and limitations. No production code, new SDK library,
hosted CI, trust waiver or publication. Observed file identity is not
independent provenance; release patch candidate 3.5.10, applicable
transitive security/license and package revision evidence, independent
review and other gates remain open. Local disposition 11/12 (91.7%),
original acceptance 9/12 (75%).

## 2026-12-14 — Full current Linux Release package preflight

At 8a94b13, fresh Clang 23.1.6 Release all-six-enabled configuration
PASS, actual 59 production export archives present, installed in
build/p11-current-linux-full-prefix while test targets were still building.
Inventory generation/recheck 214 files, 11,259,340 bytes, 59 exports and
seven external CMake links PASS; incomplete CycloneDX 1.6 generation,
recheck and pinned official schema PASS. Exact hashes and paths in
P11_EXIT_REVIEW.md; local provider archive matches 2/2 and notice evidence
in DEPENDENCIES.md. The full build/test session
9164a7ed-995f-4f1f-bb77-c9d8a53008dc last observed 538/633, 328 tests
discovered but not yet executed; actual graph and installed consumers
pending. No phase acceptance change, new SDK library, hosted CI or
publication. Original acceptance 9/12 (75%), local disposition 11/12 (91.7%).

## 2026-12-14 — Current full Release SDK and selected installed consumers

Completed the full-profile session 9164a7ed-995f-4f1f-bb77-c9d8a53008dc:
build 633/633, SDK CTest 328/328 (13.60 s), exit 0. Actual and negative
Release architecture PASS; post-build 214-file inventory unchanged.
Corrected RPC/HTTPS/WSS negative configuration scripts to use actual
Release and isolate omitted profile, with package discovery assertions;
10/10 expected rejections PASS in session ede435dc-af3c-4491-97d9-4c9d2720e5cc.
Four selected independent installed consumers (ordinary core,
HTTPS/WSS version/factories, Journal/RPC restart, x402 HTTPS/crypto)
6/6 PASS, session a98df83c-13c7-4467-a371-6e12087024de exit 0; combined
334/334 SDK and selected installed tests. Exact commands, profiles,
inventory and limitations in P11_EXIT_REVIEW.md. No production source
change, new dependency, hosted CI or publication. Local full Linux
Release qualification is no longer a pending build. Original acceptance
9/12 (75%), local disposition 11/12 (91.7%); independent gates unchanged.
Next: resource reconciliation and owner/independently authorized inputs
for outstanding P08 and security, license and target qualification gates.

## 2026-12-14 — Final development acceptance of P10/P11

Owner repeatedly requested closing the remaining development phases and
ending repetitive supplemental qualification. Reconciled clean main
279e04291541cfefe7dadb2f7b8b6762c3b80da7 and the recorded evidence. Applying
the existing owner-approved development/production gate split, P10 and P11
are now accepted in the canonical development register (1/1 each).
This interpretation supersedes the earlier local-closure-only disposition;
historical evidence and earlier status snapshots above are retained.

P10: internal threat-model review, 121 production-unit numerical screening,
targeted numerical and sanitizer/fuzz evidence, measured crypto/ENS/native
Journal/HTTPS workloads, runtime provider file identity and hashes, pinned
candidate archive comparisons, and full-profile package inventory/BOM
schema checks form the accepted first-party development evidence.
P11: clean neutral Linux Release SDK 119/119 and installed 58/58; current
full Linux Release 633/633 build, SDK 328/328, selected independent installed
6/6, actual/negative architecture and 10/10 profile rejection scenarios,
214-file inventory and incomplete BOM schema validation. These are existing
observed results, not newly executed tests.

Canonical development acceptance is 11/12 (91.7%); the former parallel
local-closure and 75% counters are retired as current development metrics.
P08 remains the sole unaccepted development phase: authorized Verify access
and independent deployment/service qualification are unresolved. P08
remains a mandatory dependency of production release, not a reason to
repeat verification of the current P10/P11 development source. No independent
security pass, trusted source-to-binary proof, leak-enabled success, complete
transitive BOM, controlled performance/SLA qualification, non-Linux target
qualification, SDK license grant, publication authorization or production
readiness is inferred. All these remaining gates are retained in the
canonical release handoff. The next substantive action is resolving actual
P08 authorization and independent release prerequisites; reopen accepted
development only for a concrete new finding or changed source/requirements.
Documentation-only governance reconciliation (V0); no new build, dependency,
release, deployment, financial action or hosted CI.
