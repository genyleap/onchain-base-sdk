# ADR-0212 — V4 reviewed beforeSwap hooks and dynamic LP fee observation

Status: narrow reference profile implemented; E05 remains open.

References: compatible core/periphery/router gitlinks from ADR-0207.
Core 59d3ecf53afa9264a16bba0e38f4c5d2231f80bc, Hooks.sol
15e5a38cd9803c1213ab5de060c84473049f0116, LPFeeLibrary.sol
5a68f963e6346082ebf5633c8c5cc7ce5501cc22, ProtocolFeeLibrary.sol
c155b86aae9b4aee580db976f77582f7b52d3579, PoolManager.sol
e282995135c2aac1a09638df7e0ca16be22561e5; periphery
109d583e0dd20a8787e279837e1f00ffb813ce6b, IStateView.sol
8455fabc82a351240c3926c550757d0601042aaa and StateView.sol
deeab4b6c597335a9c84445627083b11887a101a.

Decision: add a deliberately narrow beforeSwap-only profile (exact low
14 permission bits 0x80, no delta permissions), with static fee below
one million or exact dynamic fee flag 0x800000. Preserve hookless
requirements of ordinary swap, quote, and position mutation APIs.
PoolId and position observation accept the additional restricted
pool shape. No claim that an address permission mask proves behavior.

StateView getSlot0 uses explicit target and pool id; strict uint160,
int24, uint24 and uint24 widths, nonzero price, tick range, directional
protocol fee bounds (each 12-bit field <=1000) and LP fee <=1000000.
The result is a cached LP fee observation, not the eventual swap fee.

HookSwapReview captures exact terms, authenticated caller-selected
router/manager/expected hook code hash, observed matching pool hash,
block and slot, positive int128 amounts, nonzero hop-price bound,
positive explicit economic limit, ERC20 input and local maximum
observed LP fee. Both freshness and deadline are bounded to 120s from
observed block time. Static fee must match slot; dynamic flag is
distinct from numeric fee. Immutable review requires explicit approval,
same observation and monotonic time. Reuse existing single-pool typed
swap and settlement encoder with empty hookData. No arbitrary actions,
native funding, automatic authorization or dispatch.

The cached fee bound is NOT an on-chain execution-time fee cap.
A beforeSwap hook may override dynamic fee or have other effects;
code hash alone does not authenticate behavior, dependencies, proxy
implementation, actual sender or future state. Caller independently
qualifies the exact hook and deployment, verifies execution policy
and simulates the exact reviewed call at an authenticated block.
The router still enforces the encoded settlement and hop price limits.
No guarantee of economic outcome or safe arbitrary hook execution.

Remaining: other hook permissions, typed hook-specific payloads,
reviewed multi-hop/position and payable hook operations, runtime
fee/behavior qualification, broader Permit2 modes, isolated reference
execution and independently authenticated deployments. No new dependency.
