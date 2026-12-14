# ADR-0217 — Ordered direct-owner batch SignatureTransfer witness

Status: bounded reference profile implemented; E05 remains open.

References: Permit2 commit cc56ad0f3439c502c246fc5cfcc3db92bb8b7219,
PermitHash.sol blob 32d4a83f90a4fdeb764403f327a873b2f840154e,
ISignatureTransfer.sol blob 63297c3bbc32cddf4c9f570e10382f008c37f519,
SignatureTransfer.sol blob c026553aea0075e78594a78733684e8747b627d8.

Extend ADR-0215 and ADR-0216 with a fixed BatchTransferIntent
(TransferIntent[] transfers) witness. Each TransferIntent contains
recipient and amount. Hash the ordered concatenation of the individual
struct hashes and then the enclosing batch struct. EIP-712 dependency
order in the full permit type is BatchTransferIntent, TokenPermissions,
TransferIntent. Both signed permissions and witness entries preserve
the original order. Reuse the existing bounded 2–16 distinct token
review, shared owner/spender/nonce/deadline, domain observation,
explicit approval and external EOA signature verification. Both ABI
arrays and the witness derive from the same immutable terms. Use the
pinned batch permitWitnessTransferFrom overload, exact bytes32 witness
and fixed ASCII type string. No arbitrary type input.

The owner must be the actual transaction sender. Permit2 authenticates
the witness hash but does not interpret its contents or check that
transferDetails matches it. A delegated profile still requires
independently qualified contract enforcement of the signed intent.
No new dependency, signing, dispatch, live execution or generic
witness profile. The maximum batch size is local SDK policy.
See VERIFICATION.md for measured evidence.
