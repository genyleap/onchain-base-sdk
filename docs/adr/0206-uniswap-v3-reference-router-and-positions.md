# ADR-0206 — Uniswap V3 reference router and concentrated positions

Status: implemented reference profile; E05 remains open.

Pinned source: Uniswap/v3-periphery commit 24ccf014fe7f81d74a14c1689d6fdf123f280e45.
ISwapRouter.sol blob 35806a2a41323d3cd5c24b4ba1251bb2aa5f72ff,
INonfungiblePositionManager.sol blob 10a40e9df6613a5a6039068bc34b0ac01d73b8fa,
IQuoterV2.sol blob 3c2961b2c704f44b3bb62937e743ca5395906b87.
SwapRouter.sol exact output implementation examined at that commit.
Reference ABI only; not a deployed contract qualification.

Extend existing Defi component with uniswap_v3 namespace and no new
dependency. Packed paths accept forward token order and one positive fee
below one million per hop, 1–4 hops, distinct nonzero ERC20 addresses.
Exact-output encoding reverses both tokens and fees. Explicit
deadline-bearing reference ISwapRouter exact-input/output, single-pool
and multi-hop calls, and QuoterV2 multi-hop simulation plans. Quote
decode enforces exact hop count, canonical arrays and uint160/uint32
widths. Single exact-input requires explicit nonzero uint160 price
limit and may consume less than the cap. Single exact-output requires
zero price limit: upstream only enforces full requested output when
the price limit is zero. Caller verifies current price and deployment.

NFT position manager mint, increase, decrease and collect plans use
ascending pool tokens, explicit caller-authenticated spacing, aligned
signed ticks within TickMath range, exact raw-unit quantities and
uint128 liquidity/collection caps. Two-sided positive minima are a
deliberately narrow local profile. No position ownership or pool
existence proof, burn, one-sided position, native currency, fee-on-
transfer, permit, approval, signing or dispatch. All plans require
zero transaction value. Caller must independently authenticate contract,
chain, recipient, economic limits, observed time and allowances.

Independent selector calculation uses host libnettle Keccak permutation
with Ethereum padding; no SDK linkage. Independent ABI byte fixtures
and negative cases check path order, nested offsets, signed ticks,
amount widths and exact-output restrictions. Initial increaseLiquidity
selector transcription mismatch found by independent recomputation,
corrected before delivery. See VERIFICATION.md for executable evidence.

Remaining: SwapRouter02/Universal Router deployment-compatible profiles,
position reads and broader liquidity policy, independent quote/state
correlation, V4 typed pool/action/settlement/position/Permit2 profile,
economic approval and isolated reference execution. E05 not accepted.
