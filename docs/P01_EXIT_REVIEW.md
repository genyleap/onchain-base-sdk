# P01 exit review

Date: 2026-12-11. Authority: efea260e0e1412bf476f5b90ec66551ec159e6af.

Original status: acceptance blocked at 1/12 (8.3%). Owner-approved transition on 2026-12-11: functional development accepted based on the recorded evidence; independent provenance and broader production security gates remain open. The LeakSanitizer gate for the P01 functional baseline subsequently passed on the independent hosted runner (see table). Current development coverage 2/12 (16.7%); P02 development may proceed. No production provider approval or gate waiver.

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
| LeakSanitizer | PASS, hosted P01 commit 2002e46; failed on development runner | Hosted diagnostics job 149865920720: leak-enabled combined 21/21, replay 1/1, installed crypto 1/1; prior development ptrace timeout retained |
| External security review and broader platform qualification | NOT VERIFIED | No external reviewer or qualified runner evidence |

Provider upstream evidence: secp256k1 129/129 Release tests. Ethash original 167 vector pairs replayed against instrumented native functions and installed SDK; full upstream GoogleTest suite not run. No default production crypto provider selected. OpenSSL source build restrictions remain relevant to future TLS, not the working candidate Keccak path.

Hosted CI is the owner-approved qualification path and has now demonstrated leak-enabled tests passing for the P01 baseline. The hosted provenance job fails closed until independently validated public certificates are supplied. Continue leak checks on subsequent changes. Do not bypass execution restrictions, silently waive gates, or treat a matching hash/hosted assertion as an independent verification. External review, full platform qualification and extended fuzz/performance remain tracked through later security/release gates. Functional P01 development is accepted, not production security; P02 development is now eligible. See docs/VERIFICATION.md, docs/DEPENDENCIES.md and docs/CI.md for precise evidence.
