# ADR-0226: ERC-4337 Aggregator Signature Pipeline

- Status: Accepted for native development; independent deployment and production qualification deferred
- Date: 2026-12-15
- Scope: E01 — ERC-4337 EntryPoint v0.7, v0.8 and v0.9

## Context

The EntryPoint aggregator path is distinct from ordinary `handleOps` submission.
The account validation result identifies an aggregator, and the aggregator derives
a per-operation signature fragment through `IAggregator.validateUserOpSignature`.
The EntryPoint then validates a group signature and the per-operation fragments
through `IAggregator.validateSignatures` and `handleAggregatedOps`.

A returned fragment must not be substituted blindly. The account and paymaster
must accept the alternate signature without changing either validation-data word.
The aggregation and validation calls must also refer to the same operation
identity, EntryPoint domain, aggregator deployment and block as the original
simulation.

## Decision

Implement the aggregation path as caller-driven, block-pinned C++ plans and
decoders:

1. Read aggregator runtime code with `eth_getCode` at an EIP-1898 block hash and
   compare its Keccak digest with a caller-trusted expected artifact.
2. Prepare and decode `validateUserOpSignature` for the exact signed
   `PackedUserOperation`. The returned object snapshots the response and is not
   eligible for grouping yet.
3. Re-run the release-matched `EntryPointSimulations.simulateHandleOp` with the
   exact returned signature fragment. Accept the replacement only if the local
   operation identity and block still match and both account and paymaster
   `validationData` words are unchanged.
4. Prepare and decode `aggregateSignatures` for 1–32 validated operations from
   one aggregator at one block.
5. Prepare and decode `validateSignatures`. Only a successful no-return
   response produces the group validation observation.
6. Encode `handleAggregatedOps` calldata for 1–32 distinct, validated,
   nonzero-aggregator groups sharing one EntryPoint domain and block.

All read calls are explicit `ReadRequest` values using the same block hash and
`requireCanonical: true`. The implementation performs no network I/O, signing,
transaction construction, submission or broadcast. The original account
signature remains the input to the ordinary `eth_sendUserOperation` path; the
aggregator-provided fragment is used only in the per-operation signature field
of `handleAggregatedOps`.

## Consequences

- The pipeline uses the existing native C++23 Bundler and Keccak provider
  contracts; it introduces no third-party runtime dependency.
- A changed operation snapshot, aggregator, code hash, block, response or
  validation-data word is rejected before group assembly.
- Execution simulation plans privately retain the generated call/trace requests
  and bound operation identity; post-construction mutation is rejected before
  decoding or aggregator continuation.
- The SDK resource limits are 32 operations per aggregator group and 32
  aggregator groups per calldata build. These are implementation bounds, not
  protocol limits.
- The pinned reference interfaces for
  [v0.7](https://github.com/eth-infinitism/account-abstraction/blob/7af70c8993a6f42973f520ae0752386a5032abe7/contracts/interfaces/IEntryPoint.sol),
  [v0.8](https://github.com/eth-infinitism/account-abstraction/blob/4cbc06072cdc19fd60f285c5997f4f7f57a588de/contracts/interfaces/IEntryPoint.sol)
  and [v0.9](https://github.com/eth-infinitism/account-abstraction/blob/b36a1ed52ae00da6f8a4c8d50181e2877e4fa410/contracts/interfaces/IEntryPoint.sol)
  explicitly permit a zero-aggregator group. The previous restriction to
  nonzero aggregators was an SDK policy, not a protocol restriction.
  `handleMixedAggregatedOpsCalldata` appends one zero-aggregator group after
  the address-ordered validated aggregate groups. It retains the original
  ordinary operation signatures and input order, uses an empty group
  signature, and requires correlated simulation replies without aggregation
  or signature failure. All operations must share the same domain and block;
  duplicate operation hashes and resource-limit violations are rejected.
  The caller remains responsible for validity windows and ordering effects.
- The native validity-range helper applies the pinned EntryPoint version to
  both raw account and paymaster words. The lower timestamp bound is
  inclusive in v0.7 and exclusive in v0.8/v0.9; v0.9 selects block-number
  mode when both decoded bounds carry bit 47. The upper bound is inclusive;
  the all-zero word is unrestricted. The checked execution-simulation
  overload requires the authenticated block identity to match its snapshot.
- The block-pinned getDepositInfo read and strict DepositInfo decoder support
  all three versions. The stake-policy helper compares the exact approved
  aggregator identity, positive minimum locked stake and delay, and rejects
  pending withdrawal. These helpers do not imply admission or a state proof.
- The caller remains responsible for authenticating the RPC endpoint, expected
  code artifact and block observation/timestamp, selecting allowed aggregator
  deployments and stake thresholds, applying reputation policy, qualifying
  proxy implementation and upgrade state, and enforcing ERC-7562
  opcode/storage rules.
- Runtime-code equality alone does not qualify a proxy implementation or its
  storage configuration. A successful `eth_call` is provider-reported evidence,
  not a state proof, finality proof or guarantee that the block remains current
  when a transaction is later submitted.
- Independent live deployment/provider qualification and an isolated
  `handleAggregatedOps` lifecycle remain production gates.

## Verification

The root Bundler test case and installed-consumer Bundler test case are named
`account.bundler.aggregator` and `installed.account.bundler.aggregator`.
Their pass status is recorded in `docs/EXECUTION_STATE.md` only after the
corresponding local build and CTest runs complete.
