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

## Exit disposition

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
