# ADR-0203 — Version-bound Portal2 withdrawal proof contract

Status: implemented E03 development increment; full acceptance remains open.

Reference: same pinned op-contracts/v1.8.0 commit as ADR-0202
(2073f4059bd806af3e8b76b820aa3fa0b42016d0), OptimismPortal2.sol blob
985711ed18e55c999a31983c8e37d4e7f1f91d8d and Hashing.sol blob
0f0f15678f97ca84d7a1086757fc38d32a1ab53e. Reference ABI only; no current
deployment identity or equivalence inferred.

Decision: extend existing BaseBridge, not a duplicate bridge subsystem.
Bind PortalRoute to matched L2 and L1 chain identities and explicit
authenticated deployments. Reuse existing flat ABI and private AbiAggregate
for exact nested withdrawal tuple, fixed output-root tuple and dynamic
bytes-array serialization. Distinguish version-zero root commitment from
proof validity; match caller-supplied expected hashes before call creation.
Limit proofs to 256 nonempty nodes and 128 KiB aggregate opaque bytes.
Use checked remaining-budget subtraction; no implicit proof or game selection.
Expose reference proveWithdrawalTransaction, external-proof finalization
with explicit submitter, and checkWithdrawal read call. Both mutating
plans require zero value; do not send any request or authorize an operation.

Alternatives: manual nested ABI serialization would duplicate the existing
aggregate encoder; unversioned portal ABI selection would imply unsupported
deployments. Reject both. The SDK checks commitments and structural bounds,
not trie membership or canonicality; independent game/state/deployment
verification and caller approval are required. A successful portal check
at one block is not a guarantee of subsequent execution or delivery.

Evidence: independent selectors and root digest using existing host
libnettle permutation and Ethereum padding; exact independent ABI layout
fixtures for prove, finalize and readiness; malformed proof, hash/version
mismatch and route rejection. See VERIFICATION.md for executed evidence.

Revisit for independently authenticated current portal versions, trie
proof verification and cross-chain lifecycle/recovery integration.

2026-12-15 — Selected deployed interface qualification (Ethereum block
26634063, 0xa9356d72a61f60275bee667ebb55c7e70e823494be49e303773b8eb0fb8d238c).
Base portal proxy 0x49048044D57e1C92A77f79988d21Fa8fAF74E97e reports
contract semver 6.0.1. EIP-1967 implementation slot identifies
0x03863Ab7F64B733cFF85C8fF44a86601C568Ca70. Sourcify v2 contract record
chain 1, matchId 54957399, verified 2026-10-06T06:24:52Z,
Solidity 0.8.15+commit.e14f2714, runtimeMatch match; four immutable
transformations. Its recorded onchain runtime exactly equals the
19,458 bytes returned by block-pinned Ethereum eth_getCode. ABI check
confirms the selected proof, external-proof finalization, readiness
and finalized-flag signatures, tuple members, state mutability and
outputs. Existing pinned Foundry independently derived all four
selectors (4870496f, 43ca1c50, 71c1566e, a14238e7), matching the SDK.
Reference suffix V180 denotes the op-contracts/v1.8.0 release profile,
not the current portal's contract semver. No new wrapper or duplicate
encoder is required for this selected ABI. The observed version and
runtime identity do not establish equal execution semantics, a valid
L1 game, or qualification of all deployed bridge contracts. Historical
real proof/recovery evidence at 1ffb091 remains applicable. Full isolated
reference execution and remaining deployment behavior qualification
are deferred, not passed. No network mutation or production dispatch.
Source: https://sourcify.dev/server/v2/contract/1/0x03863Ab7F64B733cFF85C8fF44a86601C568Ca70?fields=abi,compilation,runtimeBytecode
