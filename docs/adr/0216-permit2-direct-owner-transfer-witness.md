# ADR-0216 — Fixed direct-owner SignatureTransfer witness

Status: bounded single-token reference implementation; E05 remains open.

Reference: Permit2 commit cc56ad0f3439c502c246fc5cfcc3db92bb8b7219,
PermitHash.sol blob 32d4a83f90a4fdeb764403f327a873b2f840154e,
ISignatureTransfer.sol blob 63297c3bbc32cddf4c9f570e10382f008c37f519,
SignatureTransfer.sol blob c026553aea0075e78594a78733684e8747b627d8.

Extend the immutable direct-owner SignatureTransferReview with
captureWitness. Accept only the SDK-defined TransferIntent(address
recipient,uint256 amount) schema; no caller-supplied type string or
arbitrary witness. Compute the witness struct hash, then the
PermitWitnessTransferFrom type hash with canonical dependency ordering,
and include the witness hash in the signed struct. Preserve the existing
nonce, domain, deadline, amount and owner/spender restrictions. The
same captured terms produce both the witness and transferDetails, and
the requested amount equals the signed cap. Encode the reference
permitWitnessTransferFrom ABI including the fixed ASCII type stub.
The standard non-witness and batch review profiles remain unchanged.

IMPORTANT: Permit2 verifies the signed witness hash but does not
interpret the witness or compare its fields to transferDetails.
This SDK profile therefore requires the owner as spender and actual
transaction sender. A third-party spender could choose different
transfer details unless its own qualified contract logic enforces
the witness. Do not infer delegated recipient protection from EIP-712
alone. No delegated plan, batch witness, generic witness types, signing,
automatic dispatch or new external dependency. Caller authenticates
state, providers, deployment and transaction authorization. The
independent digest fixture does not establish actual ECDSA recovery
or contract execution. See VERIFICATION.md.
