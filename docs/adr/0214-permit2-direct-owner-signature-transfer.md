# ADR-0214 — Direct-owner Permit2 SignatureTransfer and unordered nonce lifecycle

Status: bounded single-token reference profile implemented; E05 remains open.

References: pinned Permit2 commit cc56ad0f3439c502c246fc5cfcc3db92bb8b7219,
ISignatureTransfer.sol blob 63297c3bbc32cddf4c9f570e10382f008c37f519,
SignatureTransfer.sol blob c026553aea0075e78594a78733684e8747b627d8,
PermitHash.sol blob 32d4a83f90a4fdeb764403f327a873b2f840154e.
The EIP-712 domain is shared with ADR-0211/0213. SignatureTransfer
uses full uint256 unordered nonces rather than allowance nonces.

Decision: add explicit splitTransferNonce, transferNonceUsed, bitmap read
and strict decode, and single-bit invalidation. Split the big-endian
uint256 into a uint248 word and a uint8 bit; use bounded byte arithmetic
for the single-bit mask, including bit 255. Invalidation is a passive
owner-sent operation and does not clear ordinary allowances.

SignatureTransferReview captures an immutable single-token direct-owner
profile. Spender must be the owner on the same chain. Validate exact
positive finite amount, unused nonce in an authenticated owner-specific
bitmap, matching domain and block, and deadline within 120s of block time.
Compute the reference TokenPermissions and PermitTransferFrom EIP-712
hashes, including spender, nonce and deadline. At preparation, require
identical observation, monotonic fresh time, explicit approval and
canonical external EOA signature recovered to the owner. Emit zero-value
passive calldata with an explicit required transaction sender; requested
amount equals the signed cap.

Recipient is NOT an EIP-712 field of the standard SignatureTransfer
message. The actual owner must separately authorize the exact transaction
recipient and amount. No third-party spender profile is exposed by this
increment; a future delegated profile requires qualified recipient-binding
contract behavior, explicit authorization and independent execution evidence.
No signature generation, signing keys, broadcast, automatic approval,
batch SignatureTransfer, witness profile, EIP-1271 or EIP-2098.
Caller independently authenticates deployment, token approval, observations,
signer providers and actual transaction sender. Local review is not an
execution-time nonce reservation. See VERIFICATION.md for evidence.
