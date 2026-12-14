# P11 — Release qualification exit review

Date: 2026-12-14. Reviewed base: 5f70d1ab6377364cc4b00898632768b5a0e9164e.
Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af.
Local package preflight only; no publication or production approval.

| Acceptance area | Observed evidence / status |
|---|---|
| Current Linux neutral Release | Clang 23.1.6 / Ninja / CMake 4.5.1; full default build, SDK 119/119, actual/negative graph PASS |
| Independent installed package | Fresh prefix and standalone ordinary consumer build 154/154, 58/58 CTest; P09_EXIT_REVIEW.md records exact sessions |
| Inventory | 105 files, 32 exported SDK targets, zero direct external declared CMake link requirements; generation and independent byte comparison PASS |
| BOM | Deterministic CycloneDX 1.6 incomplete composition; pinned 1.6.2 official JSON schema PASS |
| Packaging verification tools | 23 isolated inventory/BOM tests PASS; six schema integration tests PASS separately with explicit inputs |
| Optional/native profiles | Prior development observations only; current integrated release and applicable platform/runtime matrix NOT VERIFIED |
| Dependency provenance and security | P10 open, complete transitive BOM and provider source/binary evidence NOT VERIFIED |
| Distribution authorization | SDK license/copyright scope not approved; proposed Apache-2.0 is not a grant; existing ENS reference notice installed; full applicable notices remain open |
| Publication | NOT AUTHORIZED; no tag, release archive publication or deployment |

## Exact local evidence

The existing build/p11-current-linux-default installation manifest belongs
to the verified default Release install in build/p11-current-linux-prefix.
No production source change since that evidence. Current inventory
build/p11-current-linux-inventory-5f70d1a.json has SHA-256
de14eaee01490b846fb7a67d2967a9d53b8c4da4947c30748025205fa3b79440.
Current BOM build/p11-current-linux-bom-5f70d1a.json has SHA-256
673a1ade79c13c9e444ded2b358baa79fa6c8de2abacf807ddd9ecfa1e075a8a.
Observed direct external link labels are the empty object in
build/p11-current-linux-observed-links.json. The ordinary C++ toolchain
runtime and transitive binaries are NOT established absent; zero refers
only to declared direct external CMake link requirements. The inventory
and BOM remain local ignored evidence, not distribution artifacts.

Generation and --check passed for both tools; official pinned schema
validation passed using build/p10-cyclonedx-1.6.2/schema. First ordinary
unittest discovery executed 23 isolated tests successfully but the six
opt-in schema tests errored because explicit paths had not been supplied.
Corrected discovery to explicitly skip only those unprovisioned integration
tests, and corrected the invalid-component-type test to exercise an SDK
component even when no external components exist. Discovery then passed
23 tests with six explicit skips; direct integration invocation passed
all six tests on the current actual neutral BOM, no skips. Total distinct
tests passed 29/29 across both invocations. No production source change.

## Historical exit disposition (superseded for development by the final decision below)

P11 remains unaccepted pending P10 acceptance, current applicable native
and optional-provider release profiles, complete security/provenance/
license evidence, owner-approved SDK license and notices, and explicit
publication authorization. The verified neutral package is a local
development release candidate only. No new library, hosted CI or
publication. No unexecuted test or unavailable platform declared verified.

## Local engineering closure and release handoff (2026-12-14)

Owner requested completion and closure. On the observed f1e23b3c8f06c3a0970989c48df47c3a179aa8bd development revision, the local engineering work recorded above is closed. This is an explicit local-work disposition, not a revision of original acceptance criteria or a production pass. The retained neutral Release inventory and incomplete BOM were rechecked byte-for-byte against the installed prefix; both hashes matched the preceding evidence, and the pinned CycloneDX schema passed. No production code or root build topology changed since the recorded Release qualification. No new executable test result is inferred. The canonical release handoff in ROADMAP.md retains all outstanding independent inputs, additional controlled performance evidence, current applicable profiles and authorization requirements. Reopen local work only for a concrete correction or remaining gate. Local engineering closure: 11/12 (91.7%); original acceptance: 9/12 (75.0%). P08 remains open. No publication, license grant or security approval is inferred.

## Relocated neutral package qualification (2026-12-14)

At 637029e, copied the verified neutral Release prefix to
build/p11-relocated-prefix-637029e and regenerated manifest paths relative to
the new prefix. Exact inventory comparison PASS: 105 files, 32 exported
targets, zero direct external CMake link requirements; original SHA-256
de14eaee01490b846fb7a67d2967a9d53b8c4da4947c30748025205fa3b79440.
Fresh independent Clang 23.1.6 Release ENS consumer configured with the copied
prefix, build 20/20, CTest 4/4 (1.30 s); actual CMake package and link archive
paths point to the relocated prefix. Raw 38613/38613, bounded 38595/38595
(18 explicit raw-size exclusions), NFC and NFD each 20034/20034. Installed
ENS MIT notice is byte-identical to pinned source LICENSE (SHA-256
3b458813ab3316b16bf004c4201d4a0583cf615514422dabf4d7c025988d613d).
Session a2d4e145-2a5c-43b8-b024-66e8e3f4ea49 exit 0. Original prefix was
preserved, so this is observed relocation of the selected component, not
proof of every optional profile or complete source-prefix independence.
No publication or SDK distribution license grant. P11 independent acceptance
remains open.

## Full current Linux Release installation preflight (2026-12-14)

Base source 8a94b13399a1ec25bd74741bfa982933b15e0df0. Fresh all-six-enabled
Linux x86-64 Clang 23.1.6 Release configuration, separate from the neutral
build/install evidence. All 59 expected exported Release archives existed
before installation; installation ran while the owning build session was
compiling the test executables, after production archives were linked.
No CTest or actual graph success inferred from that installation.

Install prefix build/p11-current-linux-full-prefix, matching
build/p11-current-linux-full/install_manifest.txt. Exact inventory generation
and check PASS: 214 regular files, 11,259,340 bytes, 59 exported SDK targets
and seven direct external CMake link requirements. Inventory SHA-256
60ee9ceda5e98439e1e013b575747645106f0a2a375c2f4b29efe523592c0903.
Observed label file build/p11-full-observed-links-8a94b13.json matches the
actual link set; selected Boost 1.83.0, OpenSSL 3.5.9, ethash 1.1.0,
libsecp256k1 0.8.0; Threads unresolved. No new or bundled provider.
Incomplete CycloneDX 1.6 generation and check PASS; pinned official
schema PASS. BOM SHA-256
87d9d07b1fe3dd0b23ea05ae41247b2a7dd79c5a6f105e4aa268c9e1fb8b9421.
Both files retained locally as build/p11-full-inventory-8a94b13.json and
build/p11-full-bom-8a94b13.json. Independent provider archive and notice
input hashes are in DEPENDENCIES.md. The BOM retains incomplete composition
and unverified provenance; it does not certify a release, complete license
scope or transitive dependency graph. Full build/test/actual graph and
independent installed consumer qualification are separate gates.

## Full current Linux Release SDK and architecture gate (2026-12-14)

Full source base 8a94b13 (subsequent 9b703b2 documentation only).
Fresh CMake 4.5.1 / Ninja / Clang 23.1.6 Release, all six optional
switches enabled, explicit Boost 1.83.0 and OpenSSL 3.5.9 and existing
ethash 1.1.0/secp256k1 0.8.0 static prefixes. ASan/UBSan and offline
ENS corpus option disabled. Actual full build 633/633 PASS, CTest
328/328 PASS (13.60 s), session 9164a7ed-995f-4f1f-bb77-c9d8a53008dc
exit 0 (902.843 s). Existing missing-services-initializer warning in
base_attribution_tests.cpp; no production or test C++ source change.
Actual Release codemodel and P1689 compiler graph, lexical and
negative architecture checks PASS with every enabled profile
(x402_crypto, siwe_crypto, x402_payload_crypto,
x402_settlement_https_crypto, secp256k1, keccak, rpc, https, rpc_https,
wss, rpc_wss, journal, journal_rpc). Post-build installed inventory
recheck PASS; all 59 installed archives matched build outputs before
final test completion. No new dependencies, system provisioning,
hosted CI, publication or live financial action.

Corrected three existing RPC/HTTPS/WSS negative configuration scripts:
select actual configuration, retain legacy Debug default, accept other
enabled profiles to isolate the omitted one, resolve prefix paths and
require actual package discovery for the missing-prefix negative.
Separate actual Release runs 4 RPC + 3 HTTPS + 3 WSS rejection scenarios
PASS, session ede435dc-af3c-4491-97d9-4c9d2720e5cc exit 0 (36.771 s).
No disabled profile inferred as tested; no production build changes.

Reproduce the full build with the previously approved local prefixes:

```sh
cmake -E make_directory build/p11-current-linux-full/.cmake/api/v1/query
cmake -E touch build/p11-current-linux-full/.cmake/api/v1/query/codemodel-v2
cmake -S . -B build/p11-current-linux-full -G Ninja \
  -DCMAKE_CXX_COMPILER=/usr/bin/clang++-23 -DCMAKE_BUILD_TYPE=Release \
  -DONCHAIN_ENABLE_JOURNAL=ON -DONCHAIN_ENABLE_EXPERIMENTAL_RPC=ON \
  -DONCHAIN_ENABLE_EXPERIMENTAL_HTTPS=ON -DONCHAIN_ENABLE_EXPERIMENTAL_WSS=ON \
  -DONCHAIN_ENABLE_EXPERIMENTAL_KECCAK=ON -DONCHAIN_ENABLE_EXPERIMENTAL_SECP256K1=ON \
  -DONCHAIN_BOOST_JSON_PREFIX=/usr -DONCHAIN_HTTPS_BOOST_PREFIX=/usr \
  -DONCHAIN_HTTPS_OPENSSL_PREFIX=/opt/openssl-3.5.9 \
  -DONCHAIN_KECCAK_PREFIX="$PWD/build/ethash-v1.1.0-prefix" \
  -DONCHAIN_SECP_PREFIX="$PWD/build/secp256k1-v0.8.0-prefix"
cmake --build build/p11-current-linux-full --parallel 1
ctest --test-dir build/p11-current-linux-full --output-on-failure --no-tests=error --timeout 120
```

Actual and negative graph commands use `--config Release` and one
`--profile` per enabled profile named above. Each of the RPC/HTTPS/WSS
negative scripts takes the build, installed prefix, compiler, all other
enabled profile names (omit the one being rejected), and `--config Release`.
The full package is a first-party development qualification on the
observed Linux configuration. Independent provider patch/security,
LeakSanitizer, complete transitive evidence, P08, other target platforms
and license/publication gates remain open; no release acceptance.

## Full-profile installed consumer qualification (2026-12-14)

Four fresh standalone Release consumers against
build/p11-current-linux-full-prefix, matching Clang 23.1.6 and explicit
provider paths as applicable. All four CMake caches resolved this full
prefix; consumer module BMIs rebuilt from installed interfaces.
Session a98df83c-13c7-4467-a371-6e12087024de exit 0 (146.518 s).

| Consumer | Build | CTest |
|---|---:|---:|
| Ordinary core (only onchain_consumer target; optional-provider isolation at configure) | 25/25 | 1/1 (0.01 s) |
| HTTPS/WSS runtime version/factory | 16/16 | 1/1 (0.04 s) |
| Journal/RPC restart | 35/35 | 1/1 (0.05 s) |
| x402 settlement/HTTPS/Keccak/secp256k1 | 64/64 | 3/3 (0.76 s) |

Six selected installed tests passed, 334/334 combined with current full
SDK tests (328). These are selected representative installed consumers,
not every optional standalone fixture. The neutral ordinary consumer
58/58 evidence remains separate. No live service or financial mutation.
Full Linux x86-64 local Release build, test, actual/negative graph,
install, inventory/BOM and selected independent consumers now verified.
Independent security/provenance, leak-enabled diagnostics, remaining
platforms, P08 service access, full licensing and release approval remain
open. Disk free fell below 1 GiB; retain the verified outputs and do not
launch another full build without an explicit resource reconciliation.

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
