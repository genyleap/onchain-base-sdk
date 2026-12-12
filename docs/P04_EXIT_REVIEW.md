# P04 — Contracts and tokens development exit review

Date: 2026-12-12. Authority: efea260e0e1412bf476f5b90ec66551ec159e6af.
Decision: accept P04 functional development under the owner-approved development/release gate split. No production release approval.

| Canonical criterion | Evidence |
|---|---|
| Solidity ABI JSON to C++26 call bindings | ADR-0054/0056: bounded ABI parser, generated real module interface/implementation, overloaded call selectors, typed aggregates and strict zero/single/multiple-result decoders; Python 22/22 and installed generated consumer. Scope is supported ABI function calls; no automatic event/error/constructor bindings. |
| ERC-20/721/1155 preparation and strict decoders | ADR-0052/0053: explicit chain/target and owning calldata; golden selectors, argument ordering, canonical ABI, boundary and malformed result checks. No submission or authorization implicit in bindings. |
| Golden calldata and isolated contract integration | ADR-0055/0057: dispatcher smoke normal and instrumented 1/1 each; actual local EVM state, metadata, approvals, transfers, negative transactions, receiver callbacks, event data/topics and rollback. Generated and handwritten bindings compared against actual returned bytes. |
| Installed and integrated regression | Previously recorded combined SDK normal and ASan/UBSan 73/73 each; default 45/45, installed consumer 20/20, journal 46/46 and installed journal 1/1. Actual/negative graph and prior formatting evidence in VERIFICATION.md. No production source change in final fixture increment. |

## Final isolated contract verification

All seven Solidity fixture artifacts regenerated successfully with solc 0.8.30, optimizer 200, Cancun, metadata bytecode hash none and pinned OpenZeppelin 5.2.0 source digest. Both profiles use the same independent ERC-20 fixture; NFT implementations differ. Local Clang 23 installed consumer and generated bindings built and executed on disposable pinned network-none Anvil instances.

| Profile | Normal | ASan/UBSan consumer and generated bindings |
|---|---|---|
| Minimal NFT + OpenZeppelin ERC-20 | 1/1 (32.26 s) | 1/1 (37.90 s) |
| OpenZeppelin ERC-20/721/1155 | 1/1 (35.72 s) | 1/1 (26.39 s) |

Normal sessions 5aa14cb8-57d3-4824-8f97-9fbee0d152a3 and d7616653-3283-42c1-b648-da5925874c13; instrumented sessions 1929c432-9bd4-4128-acb1-4ac86301a091 and ac538d26-6ed7-4cee-a4f9-e6ece14bcf38, all exited 0. Ordinary installed SDK prefix used by these fixture runs; leak detection disabled due runner limitation. Python generator 22/22, syntax and git diff checks passed.

## Limits and handoff

This is bounded functional conformance, not exhaustive EIP coverage, a production-token audit, or a public-chain write. The test-only bridge uses disposable unlocked accounts. No Solidity or OpenZeppelin SDK runtime dependency. Owner directed continued development verification on the server without waiting for GitHub Actions; no new hosted pass claimed and workflow configuration retained. Latest fixture formatting not independently qualified because direct formatter command is restricted. Independent leak-enabled, provenance, external security audit, binary ABI and native platform requalification remain open for P10/P11.

P04 accepted; overall development coverage 5/12 (41.7%). P05 is next in dependency-ready order; P07 still requires P05, P06 remains independently in progress.

Evidence: [VERIFICATION.md](VERIFICATION.md), [LOCAL_EVM.md](LOCAL_EVM.md), [ROADMAP.md](ROADMAP.md), [ADR-0052–0057](adr/).
