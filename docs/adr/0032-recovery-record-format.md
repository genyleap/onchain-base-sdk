# ADR-0032 — Versioned reconciliation-only recovery record

Status: Accepted for bounded development at e76924f; hosted run 48825090018 passed. Not production approval.
Date: 2026-12-11.
Authority: ai-for-modern-cpp efea260e0e1412bf476f5b90ec66551ec159e6af.
Related: P03, ADR-0026–0031.

## Decision

Add RecoveryRecord to the existing provider-neutral signing module. Capture the immutable signed identity as chain ID, sender, nonce and transaction hash, with no signed wire, signature, approval or key material. Define one explicit versioned fixed-size byte format, independent of C++ object layout:

| Offset | Size | Field |
|---:|---:|---|
| 0 | 4 | ASCII OBTX magic |
| 4 | 1 | Version 1 |
| 5 | 32 | Chain ID, big endian |
| 37 | 20 | Sender address bytes |
| 57 | 8 | Nonce, big endian |
| 65 | 32 | Signed transaction hash |
| 97 | 32 | Keccak-256 of bytes 0 through 96 |

Total exactly 129 bytes. Decode checks size, header, supported version, nonzero chain and checksum with explicitly selected provider; preserve provider errors. No trailing bytes, object-layout serialization, allocation of wire bytes or unchecked indices. Record is a passive value only, never convertible to SignedTransaction or approval. No new dependency or existing class layout changes. The checksum detects accidental corruption with a correct provider; it is not a MAC or authentication of an attempt, sender or storage. Caller owns storage authenticity, synchronization and durability.

This is the data contract for a durable journal, not a storage implementation. A later store must atomically reserve chain/sender/nonce before dispatch, fail closed on ambiguous commit, and allow read-only recovery from this identity without reconstructing signed wire or granting a new attempt. No storage write, signer or network submission is introduced here.

## Verification

Exact layout, maximum uint64 nonce, round trip, empty/truncated/oversized records, magic/version/zero-chain errors, single-byte corruption in sender/nonce/hash/checksum, provider failure propagation and nonconvertibility. Synthetic checksum tests for failure injection; installed combined real-provider fixture checks independent Keccak vector over 97-byte v1 payload. Neutral, installed, ASan/UBSan, real candidate and graph gates plus hosted baseline/formatting. No production claim.
