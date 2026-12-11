# Roadmap and visual status

Canonical baseline: 12 non-overlapping acceptance packages (P00–P11); unweighted verified-package coverage, not effort, schedule, or readiness. No scope additions/exclusions. Each phase has one tracked exit package; partial slices are not counted as phase acceptance. Priority is dependency-ready order, then ascending ID; independent eligible work may proceed when a dependency is blocked.

## Overview

| Phase | Verified / total | Coverage | State |
|---|---:|---|---|
| P00 · Engineering baseline | 0/1 | 0% `░░░░░░░░░░` | In progress |
| P01 · Core and cryptography | 0/1 | 0% `░░░░░░░░░░` | Planned |
| P02 · Network and RPC | 0/1 | 0% `░░░░░░░░░░` | Planned |
| P03 · Transactions and signing | 0/1 | 0% `░░░░░░░░░░` | Planned |
| P04 · Contracts and tokens | 0/1 | 0% `░░░░░░░░░░` | Planned |
| P05 · Base extensions | 0/1 | 0% `░░░░░░░░░░` | Planned |
| P06 · Events and indexing | 0/1 | 0% `░░░░░░░░░░` | Planned |
| P07 · Payments and x402 | 0/1 | 0% `░░░░░░░░░░` | Planned |
| P08 · Identity and financial APIs | 0/1 | 0% `░░░░░░░░░░` | Planned |
| P09 · Wallet and platform adapters | 0/1 | 0% `░░░░░░░░░░` | Planned |
| P10 · Security and performance | 0/1 | 0% `░░░░░░░░░░` | Planned |
| P11 · Release qualification | 0/1 | 0% `░░░░░░░░░░` | Planned |
| **Overall** | **0/12** | **0%** `░░░░░░░░░░` | In progress |

Active: P00. Initial core module and four tests passed after rename. Next: dependency fitness and independent consumer/packaging checks. Last observed authority revision: 6f8e24ec1d88320402a7d39d8b9fef4a5063cdbf. [Evidence](VERIFICATION.md) · [Checkpoint](EXECUTION_STATE.md).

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
| P00 | Engineering baseline | — | In progress | Requirements, ADR, threat model, dependency manifest and fitness tests; module CMake configure/build/test plus consumer smoke | — |
| P01 | Core and cryptography | P00 | Planned | Exact values, checked UInt256, canonical hex, RLP and ABI; audited Keccak/signature vectors and malformed-input tests | — |
| P02 | Network and RPC | P01 | Planned | Bounded async HTTP/WS, JSON-RPC, fake transport tests and Base Sepolia read-only chain/balance integration | — |
| P03 | Transactions and signing | P02 | Planned | Typed prepare/simulate/approve/sign/submit lifecycle; negative chain and ambiguous submission/reorg tests on local chain/Sepolia only | — |
| P04 | Contracts and tokens | P03 | Planned | ABI binding generator, ERC-20/721/1155 read and transfer preparation; golden vectors and local contract tests | — |
| P05 | Base extensions | P03 | Planned | L2 fees, finality, ERC-8021 and documented Base RPC extensions with versioned conformance tests | — |
| P06 | Events and indexing | P02 | Planned | Subscriptions, bounded queues, replay, duplicate/reorg handling and cancellation fault tests | — |
| P07 | Payments and x402 | P04, P05 | Planned | Exact token payments, x402 protocol validation, explicit approval and test-chain integration | — |
| P08 | Identity and financial APIs | P05 | Planned | SIWE, Basenames, Verify, Earn and Stocks contracts; verify current service access and schema independently; no implicit financial actions | — |
| P09 | Wallet and platform adapters | P03 | Planned | External signer and optional Qt/mobile/WASM adapters, each build/import/behavior qualified on supported platform | — |
| P10 | Security and performance | P06, P07, P08, P09 | Planned | Threat-model review, fuzz/sanitizer/fault evidence, dependency provenance, representative measured benchmarks and security review | — |
| P11 | Release qualification | P10 | Planned | Clean V4 build/test, install/export consumer on qualified platforms, documentation and release evidence; publication requires approval | — |

## Independent gates

- Security qualification and external audit: NOT VERIFIED.
- Linux, macOS, Windows, Android, iOS, WASM: NOT VERIFIED.
- Base Mainnet and Sepolia integration: NOT VERIFIED.
- Release and distribution: NOT VERIFIED; publication not authorized.
- Visual rendering of this document: NOT VERIFIED; text fallback available.

Update register and derived overview together after each accepted increment; link exact evidence and reconcile the checkpoint. Do not infer verified from code presence.
