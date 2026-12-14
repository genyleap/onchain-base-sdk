# ADR-0215 — Direct-owner batch SignatureTransfer

Status: bounded reference implementation; E05 remains open.

Reference: Permit2 commit cc56ad0f3439c502c246fc5cfcc3db92bb8b7219,
ISignatureTransfer.sol blob 63297c3bbc32cddf4c9f570e10382f008c37f519,
PermitHash.sol blob 32d4a83f90a4fdeb764403f327a873b2f840154e.

Extend ADR-0214 with immutable ordered batches of 2–16 distinct tokens.
Require one common owner, direct-owner spender, contract, unordered
nonce and deadline. Authenticate one owner-specific bitmap observation.
Validate each positive finite amount and explicit recipient separately.
Hash the ordered concatenation of TokenPermissions hashes, using the
reference PermitBatchTransferFrom type and shared domain/envelope
helpers. Requested amounts equal the signed caps. Preserve order in
both ABI arrays. Reject duplicate tokens, mixed nonce or deadline,
changed observation, expired review, rejected decision and wrong signer.

The standard signature does not bind recipients. Only direct-owner
transaction plans are exposed, with explicit required sender. The
actual transaction authorization must cover all recipients and amounts.
No witness or delegated spender, no automatic signing or dispatch,
no new dependency. The 16-token bound is local policy. Existing nonce
invalidation applies to the entire batch. Caller independently
authenticates providers, state and deployment. Review is not an
on-chain nonce reservation. See VERIFICATION.md for evidence.
