# Roadmap and visual status

Canonical baseline: 12 non-overlapping development acceptance packages (P00–P11); unweighted verified-package coverage, not effort, schedule, or release readiness. Owner approved the development/security gate split on 2026-12-11. No scope additions/exclusions: P01 functional verification unlocks P02 development; unresolved independent provenance/leak/security/platform gates remain mandatory in P10/P11 and block production release. Each phase has one tracked exit package; partial slices are not counted as phase acceptance. Priority is dependency-ready order, then ascending ID; independent eligible work may proceed when a dependency is blocked.

## Overview

| Phase | Verified / total | Coverage | State |
|---|---:|---|---|
| P00 · Engineering baseline | 1/1 | 100% `██████████` | Verified |
| P01 · Core and cryptography | 1/1 | 100% `██████████` | Development verified; security open |
| P02 · Network and RPC | 0/1 | 0% `░░░░░░░░░░` | In progress |
| P03 · Transactions and signing | 0/1 | 0% `░░░░░░░░░░` | Planned |
| P04 · Contracts and tokens | 0/1 | 0% `░░░░░░░░░░` | Planned |
| P05 · Base extensions | 0/1 | 0% `░░░░░░░░░░` | Planned |
| P06 · Events and indexing | 0/1 | 0% `░░░░░░░░░░` | Planned |
| P07 · Payments and x402 | 0/1 | 0% `░░░░░░░░░░` | Planned |
| P08 · Identity and financial APIs | 0/1 | 0% `░░░░░░░░░░` | Planned |
| P09 · Wallet and platform adapters | 0/1 | 0% `░░░░░░░░░░` | Planned |
| P10 · Security and performance | 0/1 | 0% `░░░░░░░░░░` | Planned |
| P11 · Release qualification | 0/1 | 0% `░░░░░░░░░░` | Planned |
| **Overall** | **2/12** | **16.7%** `██░░░░░░░░` | Development in progress; release blocked |

Active: P02 (initial transport increment verified). P00 and P01 functional development verified. SYN-013 audited and initial baseline pushed (4455e00). Bounded RLP lists/unsigned integer slice accepted: ordinary and ASan/UBSan tests 7/7 (leak detection off), installed consumer 1/1, architecture checks and full seven-file formatting passed. Initial flat-tuple ABI slice accepted: ordinary and ASan/UBSan 10/10, installed consumer 1/1, actual architecture and negative gates passed. Isolated crypto probes: system libsecp256k1 0.2.0 verification/recovery vectors PASS; OpenSSL 3.0.13 Keccak-256 UNQUALIFIED. See ADR-0004. ABI scalar-width and UTF-8 string increment accepted: ordinary and ASan/UBSan tests 12/12, installed consumer 1/1, architecture checks passed. ABI aggregate slice accepted: bounded fixed/dynamic arrays and nested tuples, ordinary and ASan/UBSan 15/15, installed consumer 1/1, architecture checks passed. Pinned secp256k1 0.8.0 test candidate built and upstream CTest 129/129 plus installed-package recovery probe passed; local tag signature verification pending trusted public key. OpenSSL 3.5.10 LTS candidate pinned but build blocked by restricted perl/make. Fixed-point and function wire types accepted: ordinary/ASan/UBSan 16/16 and installed consumer 1/1; existing scalar schema/value layouts preserved. Provider-independent crypto contracts, canonical low-S signature validation and selector/recovery-address helpers accepted: ordinary and ASan/UBSan 19/19, installed consumer 1/1, architecture gates passed; scripted providers exercise dispatch only. Experimental secp256k1 recovery adapter accepted as a candidate increment, opt-in only: real recovery vectors, 20/20 ordinary and SDK-instrumented ASan/UBSan, installed component 1/1, baseline 19/19 and profile negatives passed; source provenance/security review still pending. Experimental ethash::keccak 1.1.0 adapter accepted as a candidate increment: real digest vectors and selector, ordinary and SDK-instrumented ASan/UBSan 21/21 in combined profile, installed real address recovery and component isolation verified. Source signatures and security review still pending; OpenSSL remains a separate TLS candidate. Hosted GitHub tag verification valid for both exact candidate tags (independent local GPG still pending). Both external C archives separately ASan/UBSan-instrumented, combined SDK CTest 21/21; four coverage-guided harnesses 80,000 total executions PASS. LeakSanitizer explicitly failed due runner ptrace diagnostic and timeouts. See [FUZZING.md](FUZZING.md). Pinned upstream Keccak replay: 167 vector pairs, 4,012 checks with instrumented SDK/provider, installed replay 1/1; original upstream suite not run. P01 exit review documents remaining independent trusted-key verification and LeakSanitizer runner blockers. See [P01_EXIT_REVIEW.md](P01_EXIT_REVIEW.md). Owner subsequently approved separating development and release gates. P01 functional development accepted on observed evidence. Hosted Linux baseline and diagnostics jobs passed at 2002e46 (leak-enabled combined CTest 21/21, replay and installed crypto 1/1 each, fuzz suite 5/5). Independent signature job failed closed for missing trusted public key; production review and broader qualification remain open, carried to P10/P11. P02 initial Transport contract accepted: baseline CTest 22/22, combined local ASan/UBSan 24/24 (leak detection off), independent installed consumer 1/1, actual and lexical architecture checks passed. Transport commit f14eb33 passed hosted Linux CI and leak-enabled combined 24/24, replay/installed crypto 1/1 each, fuzz 5/5. Experimental bounded JSON-RPC codec accepted as a development slice with exact string IDs, strict duplicate-aware SAX parsing and lossless numeric tokens: RPC profile 26/26, combined local ASan/UBSan 28/28, installed RPC 4/4, default 22/22 and installed ordinary 1/1, profile negatives, 25,000 RPC fuzz executions. Hosted baseline and RPC diagnostics at 0db05bf passed (codec profile 26/26 with leak detection enabled, installed RPC 4/4 and fuzz). Candidate Boost 1.83.0 only; release provenance/newer version qualification pending. Asynchronous RPC client accepted as a development slice: per-client monotonic IDs, owning completion, correlated responses, conservative delivery propagation and no implicit retries; RPC profile 30/30, combined ASan/UBSan 32/32, installed client 4/4, codec 4/4 and ordinary 1/1, architecture and profile negatives passed. Hosted client diagnostics at 7cc4e06 passed leak-enabled 30/30 and installed client/codec 4/4 each; provenance remains failed. Standalone network capability probe 3/3 passed with Boost 1.83.0 and OpenSSL 3.0.13 (HTTP limits, TLS configuration, WS limit configuration, timer cancellation; no actual connection). Experimental caller-polled HTTPS adapter accepted as a development slice: real loopback TCP/TLS/HTTP POST, trust/hostname rejection, bounded fixed/chunked responses, redirect refusal and cancellation; HTTPS profile 26/26, combined local ASan/UBSan 36/36, installed HTTPS 4/4 and ordinary 1/1, architecture/profile negatives passed. Explicit numeric routing, single in-flight exchange; no DNS integration or public endpoint tests yet. Hosted HTTPS at 6a0ef72 passed leak-enabled 26/26 and installed HTTPS 4/4, ordinary 1/1. Combined RPC/HTTPS loopback integration verified 40/40 ordinary and 42/42 combined local ASan/UBSan; five actual TLS/HTTP RPC composition cases and extended HTTPS lifecycle/fault cases passed. Installed combined importer 5/5. Hosted combined RPC/HTTPS at 2cbc3f8 passed leak-enabled 40/40, installed HTTPS and combined consumers 5/5 each. Opt-in asynchronous system name resolution accepted as a development slice: explicit createResolved factory, 16-entry SDK route budget, pre-write TCP candidate fallback, cancelled lookup drain isolation; final ordinary combined 41/41, local ASan/UBSan 43/43, installed HTTPS 6/6, combined 5/5, ordinary 1/1, architecture/profile negatives passed. System localhost resolution exercised, external DNS and native resolver shutdown/resource bounds unqualified. Hosted DNS at 26365a9 passed leak-enabled 41/41, installed HTTPS 6/6 and combined 5/5. Experimental one-shot WSS adapter accepted as a development slice: actual loopback TCP/TLS/WebSocket upgrade, text exchange, UTF-8 preflight, bounded incremental reads, binary reply rejection, certificate/hostname rejection, cancellation and defensive shutdown. WSS profile 26/26, all-profile local ASan/UBSan 47/47, installed WSS 4/4 and ordinary 1/1, architecture/profile negatives passed. No persistent subscription/notification session, graceful close guarantee, WSS DNS or live network identity assertion. Hosted WSS at 407fa60 passed leak-enabled network 45/45, installed WSS 4/4, HTTPS 6/6 and RPC/HTTPS 5/5. Actual one-shot RPC/WSS loopback composition verified: six cases including notification rejection, combined normal 51/51, all-profile local ASan/UBSan 53/53, installed RPC/WSS 6/6. Proposed separate persistent-session boundary in ADR-0017, not yet implemented. Hosted RPC/WSS at 80d6b3e passed leak-enabled network 51/51 and installed RPC/WSS 6/6. Strict inbound classification accepted as an additive codec increment: distinct response/eth_subscription notification alternatives, canonical uint64 string response IDs, bounded opaque subscription IDs, mixed-envelope rejection and exact numeric tokens. Normal combined 52/52, all-profile local ASan/UBSan 54/54, installed codec 5/5 and client 4/4, ordinary 1/1, architecture/profile negatives and additional 25,000 RPC fuzz executions passed. Hosted inbound classification at a3dc5f7 passed leak-enabled network 52/52 and RPC profile 31/31. Sequential persistent WssSession accepted as an experimental development slice: independent connect/send/receive/close on a single verified TLS/WS connection, one accepted operation total, bounded text reads, normal/peer close, abort and defensive destruction. WSS-only 29/29, combined network 55/55, all-profile local ASan/UBSan 57/57, installed WSS 7/7 and ordinary 1/1, architecture/profile negatives passed. Next: bounded response/subscription routing and additional session lifecycle/control-frame qualification, then read-only Base Sepolia integration; concurrent send/receive remains unimplemented. See [CI.md](CI.md). No security gate waived. Brand direction: [BRAND.md](BRAND.md); neutral API applied. Last observed authority revision: efea260e0e1412bf476f5b90ec66551ec159e6af. SYN-013 audit: [NAMESPACE_AUDIT.md](NAMESPACE_AUDIT.md). [Evidence](VERIFICATION.md) · [Checkpoint](EXECUTION_STATE.md).

```mermaid
flowchart TD
  P00 --> P01 --> P02 --> P03
  P03 --> P04
  P03 --> P05
  P02 --> P06
  P04 --> P07
  P05 --> P07
  P05 --> P08
  P03 --> P09
  P06 --> P10
  P07 --> P10
  P08 --> P10
  P09 --> P10
  P10 --> P11
```

Text fallback: P00 → P01 → P02 → P03. P04/P05/P09 follow P03; P06 follows P02; P07 requires P04/P05; P08 requires P05; P10 requires P06/P07/P08/P09; P11 requires P10.

## Canonical acceptance register

| ID | Owner / scope | Depends on | State | Acceptance | Evidence |
|---|---|---|---|---|---|
| P00 | Engineering baseline | — | Verified | Requirements, ADR, threat model, dependency manifest and fitness tests; module CMake configure/build/test plus consumer smoke | [Evidence](VERIFICATION.md#2026-12-11-neutral-api-and-p00-gate) |
| P01 | Core and cryptography | P00 | Development verified | Exact values, checked UInt256, canonical hex, RLP/ABI; real Keccak/signature vectors and malformed-input tests; independent provenance and security qualification carried to P10/P11 | [Evidence](P01_EXIT_REVIEW.md) |
| P02 | Network and RPC | P01 development | In progress | Bounded async HTTP/WS, JSON-RPC, fake transport tests and Base Sepolia read-only chain/balance integration | — |
| P03 | Transactions and signing | P02 | Planned | Typed prepare/simulate/approve/sign/submit lifecycle; negative chain and ambiguous submission/reorg tests on local chain/Sepolia only | — |
| P04 | Contracts and tokens | P03 | Planned | ABI binding generator, ERC-20/721/1155 read and transfer preparation; golden vectors and local contract tests | — |
| P05 | Base extensions | P03 | Planned | L2 fees, finality, ERC-8021 and documented Base RPC extensions with versioned conformance tests | — |
| P06 | Events and indexing | P02 | Planned | Subscriptions, bounded queues, replay, duplicate/reorg handling and cancellation fault tests | — |
| P07 | Payments and x402 | P04, P05 | Planned | Exact token payments, x402 protocol validation, explicit approval and test-chain integration | — |
| P08 | Identity and financial APIs | P05 | Planned | SIWE, Basenames, Verify, Earn and Stocks contracts; verify current service access and schema independently; no implicit financial actions | — |
| P09 | Wallet and platform adapters | P03 | Planned | External signer and optional Qt/mobile/WASM adapters, each build/import/behavior qualified on supported platform | — |
| P10 | Security and performance | P06, P07, P08, P09 | Planned | Threat-model review, fuzz/sanitizer/fault evidence (including independent LeakSanitizer), trusted-key dependency provenance, representative measured benchmarks and security review, including deferred P01 crypto gates | — |
| P11 | Release qualification | P10 | Planned | Clean V4 build/test, install/export consumer on qualified platforms, documentation and release evidence; publication requires approval | — |

## Independent gates

- Security qualification and external audit: NOT VERIFIED.
- Linux, macOS, Windows, Android, iOS, WASM: NOT VERIFIED.
- Base Mainnet and Sepolia integration: NOT VERIFIED.
- Release and distribution: NOT VERIFIED; publication not authorized.
- Visual rendering of this document: NOT VERIFIED; text fallback available.

Update register and derived overview together after each accepted increment; link exact evidence and reconcile the checkpoint. Do not infer verified from code presence.
