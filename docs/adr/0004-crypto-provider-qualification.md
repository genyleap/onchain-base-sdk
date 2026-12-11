# ADR-0004 — Cryptography provider qualification

Status: accepted qualification strategy; production provider selection incomplete.
Date: 2026-12-11.
Authority: ai-for-modern-cpp efea260e0e1412bf476f5b90ec66551ec159e6af.

## Decision

Cryptographic primitives are supplied by maintained external providers, not reimplemented in the SDK. Keep provider headers and native handles behind implementation units. Preserve dependency-free Core, RLP and ABI consumption; qualify optional crypto packages separately before enabling them. No silent fallback from Ethereum Keccak-256 to standardized SHA3-256. Do not fetch or install dependencies as an implicit configure side effect.

Before adding a production provider, run independent compile/link/runtime known-answer probes with the exact headers, library and toolchain. Record package version, provenance and applicable license; qualify cross-platform builds separately. For secp256k1, require compact ECDSA verification and recovery, strict scalar and parity checks, canonical low-S handling, and no secret custody in the public verification module. Signing policy and signer integration belong to P03. Passing sample vectors is not equivalent to a security audit.

## Observations

On current Linux x86-64 / Clang 23.1.6: OpenSSL 3.0.13 failed the KECCAK-256 known-answer test; it compiled/linked but returned failure at runtime. Crypto++ and ethash Keccak headers/libraries were not found using the host's default CMake search. This does not establish that no usable provider exists elsewhere. System libsecp256k1 package metadata reports 0.2.0; recovery headers and library were found. Public verification/recovery known-answer probes passed, including high-S rejection and wrong-digest rejection. The older installed version is evidence of availability, not automatic production approval. CMake config package was not found on this host.

Reproducible probe: configure tests/providers with a fresh build directory. Configuration reports each provider PASS or UNQUALIFIED; successful configure alone does not mean both passed. The fixture is isolated from the production SDK. It requires no network calls, funds or real signing keys.

Next: select a maintained version and auditable dependency packaging for Keccak and secp256k1, qualify the actual providers, and implement typed verification/recovery and Ethereum digest interfaces; then verify package boundaries and vectors. No system package changes performed.

References:
- https://docs.openssl.org/master/man7/EVP_MD-KECCAK/
- https://github.com/bitcoin-core/secp256k1
