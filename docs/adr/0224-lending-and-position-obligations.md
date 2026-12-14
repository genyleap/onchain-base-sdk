# ADR-0224 — Lending risk and position liquidity obligations

Status: bounded caller-attested economic obligation profiles; E05 remains open.

Extend ADR-0223 with two closed alternatives, preserving the existing
BaseExecutionReview and RPC boundaries. No external dependency or new
protocol encoder.

LendingTransition models exact Aave V3 account collateral, debt and
health-factor before/after state, with selected pool, direct owner,
price oracle and nonzero base currency unit. Final debt must not
exceed the explicit maximum, collateral must meet the explicit minimum,
and health factor must meet the explicit WAD-scaled floor (at least
one WAD). Require the maximum uint256 health factor sentinel exactly
when debt is zero in this bounded profile. A distressed initial
account can be reviewed; only the final risk limits are enforced.
Reject duplicate pool/owner identities even if oracle metadata differs.

PositionLiquidityTransition models optional exact before/after uint128
liquidity for an authenticated V3/V4 position manager and token id.
Absence denotes a nonexistent NFT, not zero liquidity. Require a
matching NftTransition in the same obligation set: identical token
identity, consistent before/after existence, direct sender as every
existing owner, and no final token-specific approval. Reject duplicate
liquidity identities, out-of-width liquidity and conflicting ownership.
Mint/burn may be represented using absence; this does not prove that
a particular position manager accepts the operation.

Existing economic and obligation checks bind the exact ordered
transitions, chain, block, sender and unsigned preimage. No independent
valuation, oracle verification, interest projection, debt-token
accounting, pool-key authentication, execution trace or completeness
proof. Caller authenticates consistent base units, oracle behavior,
position identity and all state evidence for one isolated execution.
An observed health factor is not a future solvency guarantee.
Existing variant alternatives retain their order, but adding alternatives
changes the public variant type and requires rebuilding consumers.
No signing, financial dispatch or deployed qualification.
See VERIFICATION.md.
