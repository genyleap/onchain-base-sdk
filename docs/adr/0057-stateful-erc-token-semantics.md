# ADR-0057: Stateful ERC-721 / ERC-1155 Local Semantic Fixtures

- Status: Accepted for bounded integration qualification
- Date: 2026-12-12
- Scope: P04 token storage, approval and transfer integration tests

## Context

The selector-dispatch smoke test proved that prepared calldata reaches an executing EVM and that ABI result decoders compose with return bytes. It did not exercise token storage, ownership, approval authorization or transfer state transitions. Those behaviors need a deterministic deployed-contract fixture, while preserving the no-public-RPC and no-runtime-provider boundary.

## Decision

Add `tests/consumer/local-evm-token-semantics` with two small, self-contained Solidity fixtures:

- `TestERC721.sol`: deterministic constructor mint, owner/balance mappings, token and operator approvals, Transfer/Approval/ApprovalForAll events, transferFrom, both safeTransferFrom overloads with onERC721Received validation, metadata and ERC-165.
- `TestERC1155.sol`: deterministic constructor mints, per-ID balances, operator approvals, ApprovalForAll/TransferSingle/TransferBatch events, balanceOfBatch, single/batch safe transfers with receiver callback validation, URI and ERC-165.
- Accepting and rejecting receiver fixtures validate callback selectors and transaction rollback.

Compile with solc 0.8.30, optimizer 200 runs, Cancun EVM target and metadata bytecode hash disabled. Check in source, ABI, creation/runtime bytecode, compiler settings, source SHA-256 and creation/runtime bytecode SHA-256. `scripts/compile_test_contract_fixtures.py` regenerates artifacts when the pinned solcjs npm package is supplied. The runner verifies compiler settings and all hashes before deploying.

The runner deploys both fixtures to the pinned network-none Anvil container using disposable local accounts. C++ tests invoke the SDK's handwritten ERC modules through a bounded line-oriented JSON-RPC bridge, assert state transitions and expected reverts, and compare generated ABI bindings and result decoders against the same deployed contracts.

## Explicit Non-Goals

- These contracts are deterministic test fixtures, not production implementations or full EIP conformance suites.
- The core events emitted by these fixtures are checked exactly (topic0, indexed topics and non-indexed data), but this does not cover every event or every EIP edge case.
- Receiver callbacks are exercised with accepting and rejecting contracts, but the fixtures are not production hardened and do not cover every standard edge case or adversarial reentrancy scenario.
- No public chain, fork URL, external RPC, wallet, production token or real asset is used.
- The SDK does not sign or submit transactions. Anvil's unlocked accounts are test-harness-only.
- The separate OpenZeppelin 5.2.0 profile tests an independently maintained implementation in the isolated local EVM. It does not claim compatibility with every deployed contract or public-chain production qualification.

## Verification

Stateful token semantics CTest passed 1/1 normal and 1/1 ASan/UBSan, including accepting/rejecting receiver callbacks and event-topic checks. The selector/result dispatcher smoke separately passed 1/1 normal and 1/1 ASan/UBSan. Both use the pinned network-none image; LeakSanitizer remains disabled due the runner ptrace limitation. See `docs/LOCAL_EVM.md` and `docs/VERIFICATION.md`.

## ERC-20 extension

Both NFT profiles additionally deploy OpenZeppelinERC20Fixture from the pinned 5.2.0 source tree. The installed consumer compiles a separate generated ERC-20 module from its ABI and compares preparation and return decoding with the handwritten SDK. It exercises supply, balances, allowance, metadata, successful simulation, direct/delegated transfer, allowance consumption/revocation, zero amount and failed transfers, with exact Transfer/Approval logs and final state checks. No new runtime SDK dependencies or submission behavior; the same isolated test-only bridge is used. The OpenZeppelin profile passed normal and consumer/generated-binding ASan/UBSan 1/1 each. See VERIFICATION.md for evidence and limitations.
