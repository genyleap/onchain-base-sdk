# ADR-0010 — Experimental standalone Keccak provider

Status: candidate integration accepted; production source/security qualification pending.
Date: 2026-12-11.
Authority: ai-for-modern-cpp efea260e0e1412bf476f5b90ec66551ec159e6af.

OpenSSL 3.0.13 on the host fails Ethereum Keccak known-answer vectors; the pinned 3.5.10 candidate cannot be built under the current perl/make restrictions. Do not bypass the restrictions, reimplement a hash primitive, or substitute standardized SHA3-256. Select the standalone ethash::keccak 1.1.0 candidate as an additional optional adapter, not a replacement for the TLS provider. The official release tag/commit is locked in dependencies.json; tag signature authenticity remains unverified due a missing trusted key. Evmone's use of the library is relevant ecosystem evidence, not external audit.

Expose onchain.crypto.keccak / EthashKeccak implementing the existing KeccakProvider. Keep native C header in the implementation unit and no native handle in public API. Hash borrowed binary input synchronously, reject above the initial 1 MiB resource limit (not a protocol limit), use a non-null sentinel for empty spans, verify uint8_t is unsigned char, copy the C union object representation with memcpy into the owning Hash256 bytes rather than read an inactive union member. No mutable provider state, network, keys or fallback.

Enable only via ONCHAIN_ENABLE_EXPERIMENTAL_KECCAK and explicit ONCHAIN_KECCAK_PREFIX, exact 1.1.0 config inside the explicit prefix. Installed component Keccak uses its own export and requires explicit OnchainBaseSdk_KECCAK_PREFIX. No discovery during ordinary or Secp256k1-only consumption; no secp dependency in the Keccak-only build or consumer. Allow multiple explicit architecture profiles and reject unexpected enabled/missing targets. SYN-013 retains owning crypto namespace and scoped test aliases.

Tests cover actual independent digest vectors, multi-block and unaligned inputs, bounds, selector extraction, and installed combination with the actual secp adapter for a known EVM address. External release libraries are not instrumented by SDK sanitizers. No upstream Ethash full tests, independent source signature verification, security review, fuzz completion or other-platform qualification claimed.

References:
- https://github.com/chfast/ethash/tree/v1.1.0
- https://github.com/ipsilon/evmone
- https://github.com/noir-lang/keccak256/blob/main/src/keccak256/tests.nr
