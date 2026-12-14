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

## Exit disposition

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
