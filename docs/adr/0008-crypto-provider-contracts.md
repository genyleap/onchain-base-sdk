# ADR-0008 — Explicit crypto providers and canonical wire values

Status: accepted for the provider-independent P01 slice.
Date: 2026-12-11.
Authority: ai-for-modern-cpp efea260e0e1412bf476f5b90ec66551ec159e6af.

Keep Core, ABI and RLP independent of external crypto. Add onchain.crypto as a Core-dependent module with a canonical compact low-S Signature value, 0/1 recovery parity and uncompressed SEC1 PublicKey wire value. Check r and s against the curve order using bounded lexicographic comparisons; check s <= floor(order/2). A valid wire shape is not cryptographic validity. PublicKey only checks prefix and size. Providers must perform curve and recovery validation. No historical high-S signatures, legacy v normalization, EIP-155 transaction chain parsing, EIP-2098 compact conversion or secret signing are implied by this API.

Explicit KeccakProvider and RecoveryProvider references allow native and platform-specific adapters without provider-specific public types. Calls synchronously borrow data; no ownership, background activity, global provider registry, default fallback or secret custody. RecoveryProvider must honor parity and return a valid uncompressed curve point. verifyRecoveredKey recovers and compares against the expected key; false denotes key mismatch, provider errors propagate. The expected key is a wire value, not an independent curve-validation result. recoverAddress hashes recovered x||y without the SEC1 prefix and uses the last 20 digest bytes. deriveFunctionSelector hashes caller-supplied canonical signature text (size and printable non-space ASCII checks only) and extracts the first four bytes. No canonical signature parser or hashing substitute. The caller is responsible for the trust, identity and concurrency properties of the selected providers.

Test-only scripted providers exercise delegation, exact slicing, parity and failure propagation. They never supply a production fallback; passing these tests is not Keccak/ECDSA conformance or proof of authenticity. Actual adapters require independently qualified provenance, known-answer vectors, package/build qualification and security review. See ADR-0004 and docs/DEPENDENCIES.md.

Namespace policy: owning crypto namespace, explicit cross-module core names, private helper scope and selective consumer declarations. No unrelated public API changes.

References:
- https://eips.ethereum.org/EIPS/eip-2
- https://docs.soliditylang.org/en/latest/abi-spec.html
- https://github.com/bitcoin-core/secp256k1
