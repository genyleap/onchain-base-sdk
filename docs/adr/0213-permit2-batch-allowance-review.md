# ADR-0213 — Ordered Permit2 batch allowance review and lockdown

Status: bounded reference profile implemented; E05 remains open.

Reference: Permit2 commit cc56ad0f3439c502c246fc5cfcc3db92bb8b7219,
PermitHash.sol blob 32d4a83f90a4fdeb764403f327a873b2f840154e and
IAllowanceTransfer.sol blob 712aa9d8b885df5d34ef3c73fdf811267d32d67b,
consistent with ADR-0211. The reference PermitBatch hashes the ordered
concatenation of individual PermitDetails hashes, without an array length
or dynamic offset in that hash preimage. Its calldata uses a dynamic
array of static PermitDetails tuples.

Decision: reuse the existing PermitTerms, PermitObservation, single
entry validation, domain/detail/envelope hashing and external crypto
provider boundary. PermitBatchReview owns ordered copies of 2–16
distinct token entries and observations. All entries must share the
owner, spender, Permit2 target, signature deadline, observed block
hash/height/time and domain. Validate each exact amount, expiry and
nonce under ADR-0211 local constraints. No reordering or deduplication.
Compare the independently computed domain and capture the exact ordered
batch digest; expose only owning copies of reviewed data. Preparation
requires explicit approval, identical ordered observations, monotonic
fresh time and canonical external EOA signature recovered to the owner.
Return passive ABI calldata, never sign or submit a transaction.

Add same-spender revokeAllowances via lockdown, with 2–16 distinct
tokens and explicit target identity. The actual transaction sender must
be the authorized owner. Lockdown clears allowances, not outstanding
signed permit nonces. Per-token nonce invalidation is still separate.

Bound 16 is a local resource policy, not a protocol maximum. The owner
and observations are caller-authenticated; review is not on-chain
replay prevention. Batch and single permit share hash helpers without
changing the single message type or digest. No new dependency,
SignatureTransfer, contract-account signatures, atomic permit-and-swap,
actual financial execution or independently qualified deployment.
See VERIFICATION.md for the independent selector/digest oracle and
executable evidence. The fixture recovery provider is not real ECDSA
qualification. E05 remains open.
