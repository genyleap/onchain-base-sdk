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
