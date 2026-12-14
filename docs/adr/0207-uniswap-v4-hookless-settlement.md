# ADR-0207 — Uniswap V4 hookless settlement and bounded Permit2

Status: implemented reference profile; E05 remains open.

Pinned reference: Universal Router commit 2fc038e45b2d1b44fd15579ae9b1c79e7cac7f84,
Commands.sol blob 69a4875bcc07e46e1fba691d6f2a1dbab9543344,
UniversalRouter.sol blob 0c96edd871215c2a0831f6e32ea10b8766dc2a4b.
GitHub submodule metadata explicitly resolves its v4-periphery dependency
to 109d583e0dd20a8787e279837e1f00ffb813ce6b (not a guessed main revision).
Periphery resolves v4-core 59d3ecf53afa9264a16bba0e38f4c5d2231f80bc
and Permit2 cc56ad0f3439c502c246fc5cfcc3db92bb8b7219.
IV4Router.sol blob 328248c430f215715eeda448abf9e97a1371e749,
V4Router.sol blob 8f30544aa2dcf0364f2a90b919c47bee780a9c1c,
Actions.sol blob 874dee2cc0fcc5463cd23d3362b414b219dbc18d,
PositionManager.sol blob 337409deb88ca248a1937e4a9325ea74d598c095,
PoolKey.sol blob 0fa66f93733e30c6af7b8f184b6f278c9fdff59e,
PoolId.sol blob 22a0b4f91c8d0fb63cfb6a7b1d88a7cb5a472715,
IAllowanceTransfer.sol blob 712aa9d8b885df5d34ef3c73fdf811267d32d67b.
Observed 2026-12-14. These are source ABI profiles, not evidence of
the current deployed Base contract implementation.

Decision: extend existing Defi with uniswap_v4 namespace. Reuse the
existing ABI encoders, shared integer-width/sign extension helpers and
existing Crypto provider interface. PoolKey requires sorted nonzero
ERC20 currencies, static fee below 1e6, positive tick spacing <=32767
and zero hook address. Hash the canonical five-word key, not a chain
or manager domain. Reject dynamic fees, hook pools and native currency
rather than accepting unqualified behavior. Do not silently apply the
older V4 swap tuple: this pinned revision includes minHopPriceX36.
Explicit single-pool exact-input/output plans use one V4_SWAP command
and swap/SETTLE_ALL/TAKE_ALL actions. Settlement maximum and receipt
minimum are independently encoded; payer and recipient are the caller.
No allow-revert, arbitrary actions, pre-funding or implicit approvals.
Positive amounts bounded to positive int128 avoid open-delta and
unlimited/sentinel interpretations. Exact-output full-delivery behavior
is present in the pinned V4Router source.

Position mint uses exact liquidity, spending caps, aligned signed ticks
and SETTLE_PAIR. Increase uses exact liquidity and two CLOSE_CURRENCY
actions because accrued fees may offset principal. Decrease uses exact
liquidity and minima, TAKE_PAIR to explicit recipient; fee collection
uses zero-liquidity decrease, not a burn or unbounded transfer of
unrelated assets. All existing-position calls require caller-authenticated
pool/position identity and ownership. Address sentinels 1 and 2 are
rejected for explicit recipients. All call plans require zero native
value. Caller independently authenticates deployment, state and limits.

Permit2 typed allowance read/decode (uint160/uint48/uint48) and direct
approve plan with explicit same-chain spender, nonzero finite amount,
no uint160 maximum sentinel, future expiry <=24h. This is a local policy,
not a protocol restriction. Token-level allowance and actual authorization
are independent prerequisites. No signed permit, automatic approval,
signature custody, revocation or dispatch.

Verification: manual independent nested byte layout fixtures and
independently computed selectors via host Keccak permutation. Pool ID
fixture checks exact five-word provider input and injected digest; not
a live on-chain pool lookup or independent linked crypto test. See
VERIFICATION.md. No new external library dependency.

Remaining: V4 multi-hop quote/swap, native/hook-specific policies,
position reads and broader liquidity/permit lifecycle; V3 deployed
router profile and position reads; block-bound economics and explicit
review, isolated reference execution and deployment qualification.
E05 cannot be closed based solely on these passive call plans.
