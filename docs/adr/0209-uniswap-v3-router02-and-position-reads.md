# ADR-0209 — Uniswap V3 Router02 and position reads

Status: bounded reference profile implemented; E05 remains open.

Pinned references: Uniswap/swap-router-contracts commit
70bc2e40dfca294c1cea9bf67a4036732ee54303; IV3SwapRouter.sol
f5d645973384a01141bb521727d75be343870a58; IMulticallExtended.sol
1e1a2c49b049ccc65462aee9dad2b1f4fa172691; MulticallExtended.sol
fe32ef69d4712a454a22b57002a1fe9f5fe16911; V3SwapRouter.sol
5ffc42ac21584e285aed6e1206417edca4025f20.
Position manager reference: ADR-0206, v3-periphery commit
24ccf014fe7f81d74a14c1689d6fdf123f280e45,
INonfungiblePositionManager.sol blob 10a40e9df6613a5a6039068bc34b0ac01d73b8fa.
Reference source only, not independently authenticated deployment.

Decision: add separate Router02 single-pool and packed-path exact input/output
functions without changing deadline-bearing legacy ISwapRouter behavior.
Router02 inner tuples lack a deadline; always wrap one typed inner call
in multicall(uint256,bytes[]) to enforce explicit future expiry.
No generic arbitrary multicall or unguarded inner call. Reject zero
and max-uint256 amount, amounts exceeding positive int256, special
recipient aliases 1/2 and router-as-recipient, and invalid path/fee.
Single exact-input requires nonzero uint160 price limit and may use less
than its input cap; single exact-output requires zero price limit for
full fill as specified by the pinned source. Strict result projection
requires one 32-byte result and matches output floor or input cap.
No automatic approval, dispatch, or state/execution guarantees.
All plans require zero native value.

Position reads expose positions(tokenId) and decode all 12 ABI words
with exact uint96 nonce, uint24 fee, signed int24 ticks, uint128 liquidity
and owed amounts, full-width fee growth and operator address. Reuse
existing range validation with caller-authenticated tick spacing;
zero liquidity and zero approved operator are valid. Approved operator
is not NFT owner. Caller independently reads ownership and correlates
token, manager, chain, block and deployment. No live state proof.
Shared signed24/recipient/position-call helpers remain private.
No new dependency. Independent host Keccak selectors and manually
constructed calldata and result fixtures. See VERIFICATION.md.

Remaining E05: other deployment-specific router profiles (including
Universal Router V3 if required), broader liquidity policy, V4 native
currency/hook-specific behavior and signed Permit2 lifecycle, block-bound
economic authorization, isolated reference execution and deployment
qualification. No live trade or production qualification.
