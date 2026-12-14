# ADR-0208 — V4 multi-hop paths and position observations

Status: implemented bounded reference profile; E05 remains open.

Reference: same compatible source gitlinks as ADR-0207. Periphery
109d583e0dd20a8787e279837e1f00ffb813ce6b, PathKey.sol blob
728d044a1eaa846db82ff538aa047c9ffe95ee31, IV4Quoter.sol
eaa5bb15f71267d5b305a84ba7a52f27e5afa837, V4Quoter.sol
718f1b6ee5b94a00259202cdf3d9137946428041, V4Router.sol
8f30544aa2dcf0364f2a90b919c47bee780a9c1c,
IPositionManager.sol 4e18c4c2c425a6e6ee318a23bc37747621777b64,
PositionInfoLibrary.sol cdf2711429632afaf31c0fe6531ea8829dab567f.

Decision: accept forward-ordered explicit PoolKeys with initial currency,
validate each hop and reject cycles, disconnected pools, native currency
and hooks. Swap paths use 2–4 pools; quotes use 1–4. Reuse the existing
ExactInput/ExactOutput direction enum and fixed single-command settlement
encoder. Exact input encodes next currency in each PathKey. Exact output
preserves pool order but encodes previous currency per hop, because the
pinned router and quoter iterate backwards. Do not reuse V3 path bytes
or reverse V4 arrays. Optional minimum-hop-price array is empty or exactly
one X36 bound per forward hop; zero disables that individual check.
Positive int128 local amount bounds, explicit expiry, input cap and output
floor, caller payer/recipient, zero native value. No automatic dispatch.

Quoter results are strict two-word amount/gas projections; positive amount
within local delta bound required. The reference quoter does not by itself
prove exact-output full delivery or future execution. Caller authenticates
block, route, deployments and economic limits separately.

Position reads use getPoolAndPositionInfo and getPositionLiquidity.
Decode strict ABI widths, ordered static-fee hookless ERC20 pool key,
compute full pool hash with explicit existing provider, check the
packed high 200 bits, signed int24 ticks, aligned range and canonical
subscriber byte (0 or 1). Reject invalid or empty positions. Decode
liquidity as uint128, including zero. The truncated pool ID does not
establish chain identity or ownership; caller must correlate separate
reads with token ID, same block and authenticated manager. No live
state proof, authorization or implicit position mutation.

Independent host Keccak oracle verifies function selectors; nested ABI
byte fixtures and injected hash validate path and packed position layout.
See VERIFICATION.md. No new dependency.

Remaining: native/hook-specific policy, V4 signed permit lifecycle,
V3 position reads and deployment-compatible router profiles, economic
approval, block-bound integration, isolated execution and qualified
deployments. E05 remains open.
