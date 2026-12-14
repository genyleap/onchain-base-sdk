# ADR-0202 — Standard bridge transfer and withdrawal primitives

Status: implemented bounded E03 development slice; full bridge acceptance open.

Reference: ethereum-optimism/optimism op-contracts/v1.8.0 annotated tag
9748b65b6fc51b697eaaa22a5eac34cbd0c2b3de, commit
2073f4059bd806af3e8b76b820aa3fa0b42016d0; StandardBridge.sol
57af2247a65ac967c54803160acbdea19f9eb1b9,
L1StandardBridge.sol 54cc833fe6730050a8cc436cb525ebdb888e4989,
L2StandardBridge.sol 63bda3209fbbea08a424d29e4b966d9b97637f2f,
L2ToL1MessagePasser.sol 94b8213983e139cfd2b7e9a58f6c1d43115debd9,
OptimismPortal2.sol 985711ed18e55c999a31983c8e37d4e7f1f91d8d and
Hashing.sol 0f0f15678f97ca84d7a1086757fc38d32a1ab53e.
Observed 2026-12-14. This is a pinned ABI reference, not a claim that
these exact implementations are the currently deployed contracts.

Decision: add default BaseBridge component importing Core, Crypto,
Abi and Contract. Prepare explicit bridgeETHTo and bridgeERC20To
calls in local/remote order for Ethereum mainnet/Base mainnet and
Ethereum Sepolia/Base Sepolia in either direction. Keep the native
transaction value alongside the passive contract call; ETH value
equals the amount and ERC20 native value is zero. Use exact UInt256
raw units and uint32 relay gas, 16 KiB extra-data budget, reject
cross-environment routes, zero identities, zero amount/gas and
remote bridge recipient. Caller authenticates both deployments,
token pair, recipient, token behavior, approvals and relay gas.
No automatic allowance or address discovery. Rebasing and fee-on-
transfer token behavior is outside this profile.

Use canonical ABI encoding of six flat withdrawal fields and the
existing explicit Ethereum Keccak provider for protocol withdrawal
hashing (128 KiB data bound). The protocol digest is not a chain
domain separator. Prepare sentMessages on Base and finalizedWithdrawals
on Ethereum; use strict bool decoder. A portal flag does not prove
successful target execution or application delivery. Neither flag
establishes canonical membership or independent state proof. No
automatic proof construction, proof submission, dispute-game selection,
finalization transaction, delay estimate, transaction dispatch or
bridge recovery. No new runtime or library dependency.

Evidence: independent selector and digest fixtures generated using
host libnettle Keccak permutation with Ethereum padding, checked
against standard empty digest; no libnettle SDK linkage. See
VERIFICATION.md for executed tests and limitations.

Remaining E03: versioned portal proof/finalize ABI and proof/status
correlation, reference isolated lifecycle, independently qualified
current deployments and cross-chain observation/recovery policy.
