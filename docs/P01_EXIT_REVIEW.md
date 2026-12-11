# P01 exit review

Date: 2026-12-11. Authority: efea260e0e1412bf476f5b90ec66551ec159e6af.

Status: in progress; no waiver of existing gates. The canonical roadmap remains 1/12 accepted packages (8.3%). This review distinguishes functional candidate evidence from security qualification.

| Gate | Observed status | Evidence |
|---|---|---|
| Exact values, checked UInt256, canonical hex | PASS, current Linux toolchain | Core unit and fuzz tests |
| Canonical RLP and schema-driven ABI | PASS, bounded implemented scope | Unit vectors, negative and fuzz tests |
| Real Keccak and signature recovery | PASS, experimental candidates only | SDK 21/21, installed combined consumer, pinned Keccak replay 4,012 checks |
| Independent installed package and architecture | PASS, tested profiles | Default, individual and combined consumers, CMake/P1689 and negative checks |
| ASan/UBSan | PASS, instrumented SDK and provider C archives | 21/21, leak detection off |
| Bounded fuzz campaign | PASS, limited evidence | 80,000 executions, not exhaustive |
| Hosted exact-tag provenance | PASS, GitHub assertion only | Both tag objects verified/valid |
| Independent trusted-key source verification | BLOCKED | Local verify-tag reports missing keys; GPG execution denied |
| LeakSanitizer | FAILED on runner | 0/5 crypto tests, ptrace diagnostic and timeout |
| External security review and broader platform qualification | NOT VERIFIED | No external reviewer or qualified runner evidence |

Provider upstream evidence: secp256k1 129/129 Release tests. Ethash original 167 vector pairs replayed against instrumented native functions and installed SDK; full upstream GoogleTest suite not run. No default production crypto provider selected. OpenSSL source build restrictions remain relevant to future TLS, not the working candidate Keccak path.

Next dependency-ready qualification requires an authorized compatible runner for independent trusted-key verification and leak tests. Do not bypass execution restrictions, silently waive gates, or treat a matching hash/hosted assertion as an independent verification. External review, full platform qualification and extended fuzz/performance remain tracked through later security/release gates. Do not count P01 complete or start dependency-blocked P02 as accepted work. See docs/VERIFICATION.md and docs/DEPENDENCIES.md for precise evidence.
