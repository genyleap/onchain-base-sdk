# ADR-0225 — Permit2 persistent-state obligations

Status: bounded caller-attested profile; E05 remains open.

Extend ObligationReview with exact PermitAllowanceTransition and
PermitNonceBitmapTransition alternatives. The allowance identity is
Permit2 deployment, owner, token and spender; bitmap identity is
deployment, owner and uint248 word. Both require the transaction sender
as owner. Preserve the original variant alternative order.

Check both allowance states for uint160 amount and uint48 expiration
and nonce. Reject final uint160 maximum (unlimited allowance). A
positive final allowance must expire after the observed block and at
most 24 hours from it. Zero final amount may retain any valid uint48
expiration. Sequential nonce may stay equal or increase by at most
65535, a conservative local policy; no wraparound. The unordered
nonce bitmap may only retain or set bits, never clear them. Unchanged
bitmap observations are allowed; exact expected bit changes are
selected by the caller. Duplicate identities are rejected.

Reuse the existing immutable exact economic/preimage and same-block
obligation correlation. Tests combine reference revocation and sequential
and unordered nonce invalidation call builders with synthetic before/
after evidence. This profile checks exact expected final-state changes,
not the semantic correspondence between arbitrary calldata and the
declared transitions. Caller authenticates deployment, spender, complete
state evidence, actual operation and token semantics; no independent
trace, storage proof, signature verification, transient authority or
execution guarantee. Revocation and nonce invalidation remain distinct.
No new dependency or dispatch. Consumers must rebuild against the
extended public variant. See VERIFICATION.md.
