# ADR-0184: Block-bound Upshift EVM-2 queue configuration comparison

- Date: 2026-12-14
- Base: c5e4c11
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Affected Clang 23 build and tests PASS 2/2; live deployment and RPC acquisition open.

## Decision

The published Base Earn Get Vault example identifies a separate-share
Upshift vault and reports deposit/withdrawal pause flags and redemption
lag. The Upshift SDK ABI reference distinguishes EVM-2 tokenized vaults
from EVM-1 lending pools and identifies their read methods. References
reviewed 2026-12-14:

- https://docs.base.org/sdks/base-earn/api-reference/get-vault
- https://docs.upshift.finance/sdk/abi-functions

Add prepareQueueRead, confirmQueueRead and compareQueueRead to Earn.
Restrict this candidate ABI profile to Base mainnet Upshift EVM-2
vaults, independent UUID and pairwise distinct vault/asset/share
addresses. Prepare seven ordered, block-bound read calls: asset(),
lpTokenAddress(), asset and share ERC-20 decimals(), depositsPaused(),
withdrawalsPaused() and lagDuration(). Require exact method, chain,
target, calldata and block association for each reply; decode strict
ABI address/bool/uint256 words and verify both identities and precisions.
Keep the complete uint256 lag. Reuse the existing error variant and
append ShareMismatch without renumbering prior enumerators. Share the
read-correlation and optional-value comparison rules with the Morpho
path rather than duplicating them.

Comparison independently decodes the associated Get Vault response;
report equal, different or unavailable for each of the three configuration
values. Missing flags are not false and missing lag is not zero.
The API lacks a shared block anchor. No inference of queue maturity,
claimability, eligibility, liquidity, actual deployed implementation,
economic safety or fee schedule. No RPC dispatch or state-changing
action. The caller establishes successful reply association, canonicality,
deployment provenance and the EVM-2 ABI selection. No new external
dependency, target edge or existing DTO layout change.

## Evidence

The optional host Python Crypto package was absent. Independently derived
the five vault method selectors using the already provisioned Solidity
compiler 0.8.30+commit.73712a01.Emscripten.clang methodIdentifiers output
on the server, using only a synthetic read interface. This verifies
selector derivation, not deployed ABI/source correspondence.

Existing Clang 23 RPC/Keccak/HTTPS Debug tree: affected Earn build and
CTest queue-read plus vault-read PASS 2/2 (0.04 s), session
1f0c000b-bd5d-46c1-966c-f88e81c4d341 exit 0 (47.623 s).
New synthetic case exercises exact seven-call order, selectors, distinct
token addresses, ABI/precision/identity mismatches and exact comparisons,
including absent flags. Existing Morpho regression passes. Pinned
formatter/layout, lexical module boundaries and affected compiler scans
PASS; no full SDK regression, fresh installed consumer, live Upshift
comparison, new sanitizer or non-Linux result. Full manual authority
audit remains open. No hosted CI or production mutation.
