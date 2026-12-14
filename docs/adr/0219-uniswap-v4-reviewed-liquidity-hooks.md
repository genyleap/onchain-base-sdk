# ADR-0219 — Reviewed V4 beforeAdd/beforeRemove liquidity hooks

Status: bounded reference profile implemented; E05 acceptance remains open.

References: V4 core 59d3ecf53afa9264a16bba0e38f4c5d2231f80bc,
Hooks.sol blob 15e5a38cd9803c1213ab5de060c84473049f0116;
periphery 109d583e0dd20a8787e279837e1f00ffb813ce6b,
PositionManager.sol blob 337409deb88ca248a1937e4a9325ea74d598c095.
The reference beforeModifyLiquidity selects add for positive liquidity
delta and remove for nonpositive delta, including fee collection.
PositionManager checks the principal separately from accrued fees.

Decision: add the exact low-14 permission mask 0x0a00 (beforeAddLiquidity
and beforeRemoveLiquidity only) for static-fee ERC20 pools. No return
delta permissions, arbitrary hook data or native funding. PoolId and
position-info decoding recognize the additional profile; ordinary
mutation and swap APIs retain their existing restrictions.

HookLiquidityReview owns exact mint/increase/decrease/collect terms,
selected expected hook code hash, position manager and pool manager,
same-block pool/slot observation and direct owner. Existing position
operations require matching token id, owner, pool, full pool id, tick
range and uint128 liquidity; subscriber positions are excluded. Mint
must not carry an existing token. Validate aligned tick bounds, exact
positive int128 liquidity and two positive principal limits, except
collect which requires zero liquidity and limits. Increase rejects
uint128 overflow; decrease rejects insufficient observed liquidity.
Deadline and observation freshness are bounded to 120 seconds from
block time. Preparation requires unchanged observations, monotonic
time and explicit approval; return passive zero-value calldata and
required owner sender. Mint and payouts target that owner.

Reuse pinned mint/settle pair, increase/close currencies, decrease/
take pair and zero-liquidity fee collection encoders with empty
hookData. Principal limits do not guarantee a particular net fee
payout; collect has no nonzero payout guarantee. The caller independently
qualifies hook code, semantics and dependencies, exact deployments,
actual sender, observations and economic execution. Code hash and
permission mask do not establish behavior or prevent future state
changes. No new dependency, generic hooks, arbitrary callback payloads,
signing, live execution or dispatch. See VERIFICATION.md.
