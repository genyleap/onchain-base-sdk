# ADR-0211 — Permit2 single allowance review and revocation

Status: bounded reference profile implemented; E05 remains open.

Pinned Permit2 source cc56ad0f3439c502c246fc5cfcc3db92bb8b7219
(the V4 periphery gitlink in ADR-0207). EIP712.sol blob
971a03db287fdfa8b566669e2583851500081a32, PermitHash.sol
32d4a83f90a4fdeb764403f327a873b2f840154e, AllowanceTransfer.sol
56c4cce0138fa0159a72a41172705e3f939ac588, IAllowanceTransfer.sol
712aa9d8b885df5d34ef3c73fdf811267d32d67b. Allowance.sol also
examined for expiration and nonce increment semantics.

Decision: extend existing Defi without new dependency. Implement the
single-token AllowanceTransfer PermitSingle profile, not SignatureTransfer.
Domain uses name Permit2, chainId and verifyingContract, without a version
field. Hash PermitDetails then PermitSingle and the EIP-712 envelope with
the existing caller-selected Keccak provider. Compare observed deployed
domain, require exact same-block allowance observation bound to owner,
token, spender and contract. Nonzero finite uint160 amount (maximum
sentinel excluded), uint48 expiration and nonce; reject maximum nonce to
prevent wrap, require exact observed nonce, strictly future signature
deadline no later than expiration, expiration at most 24h from observed
block time. Observation freshness limit 120 seconds is a local policy.

Immutable PermitReview owns the reviewed terms, observation and hashes.
No signing or key custody; prepare requires explicit decision, exact
unchanged observation, monotonic caller clock and fresh deadlines.
Verify external canonical low-S EOA signature through existing recovery
and Keccak providers and compare recovered owner. Encode 65-byte
signature with v=27/28 only after verification. Passive calldata, no
dispatch or guarantee of on-chain success. Owner is not a typed-data
field; signature recovery binds it. Caller must authenticate observations,
decision, deployment and providers, and independently enforce ERC20
allowance and execution policy. Permit signatures can be relayed by
any party; same-block local review is not on-chain replay prevention.

Separate revokeAllowance (approve zero amount/expiration) and
invalidatePermitNonce (strict increase <=65535 within uint48).
Revocation alone does not invalidate unused signatures; nonce
invalidation alone does not revoke the existing allowance. Both require
the intended owner as actual transaction sender, and are passive plans.
No batch permit, SignatureTransfer, EIP-1271, EIP-2098 or atomic
permit-and-swap composition. No automatic cancellation or live mutation.

Independent host Keccak oracle checks selectors and complete synthetic
EIP-712 digest; fixture validates all preimages and uses a deliberately
fake signature recovery provider. This is not real cryptographic recovery
qualification. See VERIFICATION.md. Remaining E05: hook/dynamic-fee
profiles, broader permit modes, real provider and isolated reference
execution, deployment/funding-domain qualification and block-bound
economic approval for swaps and liquidity.
