# ADR-0021 — Offline EIP-1559 transaction preparation boundary

Status: Accepted for bounded development (not production approval).
Date: 2026-12-11.
Authority: ai-for-modern-cpp efea260e0e1412bf476f5b90ec66551ec159e6af.
Related: P03, Q01–Q03, Q05, ADR-0002, ADR-0008, ADR-0011, ADR-0013.

## Context

The SDK already owns exact address, hash and UInt256 values, bounded canonical RLP, and caller-selected cryptographic providers. P02 established a read-only RPC chain identity check; it does not authenticate chain state independently. Transaction intent must not be confused with approval, a signed envelope, or evidence of delivery.

## Decision

Introduce an independently testable EVM transaction module (candidate name onchain.evm.transaction) with explicit Core and RLP edges only for its first increment. Retain the existing owners of exact quantities and canonical integer/list encoding. No network, concrete crypto provider, signer, key storage, Qt or implicit global state in this initial boundary. Return owning preimage bytes after validation; no mutable alias to the caller's calldata. The bytes are mutable and are not an immutable approval artifact; the later lifecycle must bind and validate approval independently.

The first slice accepts an explicit expected chain ID and unsigned EIP-1559 fields, validates equality of the supplied chain ID with that expected value, rejects a zero chain ID under SDK policy, rejects a zero gas limit and a priority fee above the maximum fee. Nonce and gas limit use explicit unsigned 64-bit values, chain ID and monetary fields use exact UInt256. No inference of fees, nonce or chain from defaults. Represent contract creation separately from the zero address; do not coerce either into the other. For the first slice support only an empty access list, stated as a restriction (not silently discard entries). Bound calldata before copying or encoding; choose and test an explicit budget below the RLP payload cap.

The output is the unsigned type-2 signing preimage, type byte 0x02 followed by the canonical RLP list of nine unsigned fields in the order defined by EIP-1559. It is not a broadcastable signed transaction and no signing digest, signature, transaction hash or validity on a live chain is claimed by this slice. All provider integration and stateful orchestration remain subsequent increments.

## Alternatives

Putting preparation into the RPC client couples wire/intent invariants to network access. Adding all transaction types and a signer immediately enlarges the initial verification surface. Reimplementing RLP or UInt256 duplicates existing owners. A bounded, pure first increment allows independent deterministic qualification without network or credentials.

## Subsequent lifecycle requirements

A later composition boundary must bind simulation evidence and explicit approval to an immutable intent, chain, signer identity and exact payload; distinguish a signing digest from a signed transaction identifier. Recheck the expected chain before signing and submission. Use a caller-selected signer, validate the returned signature and recovered expected address; never silently sign or store keys. Submission must preserve the signed identity and classify unknown delivery conservatively, reconciling by hash/nonce rather than automatically creating a new transaction. Reorg handling requires explicit state transitions. EIP-1559 execution fees alone do not bound Base L1 data fees or other L2 costs; P05 owns chain-specific fee semantics.

## Acceptance for the first increment

- Independent golden type-2 unsigned serialization vectors, canonical zero and large exact values; distinguish creation from an explicit zero destination.
- Wrong/zero chain, invalid gas, inverted fees, calldata boundary and ownership tests; non-empty access lists explicitly unsupported.
- Default and sanitizer build/tests, installed consumer, lexical and actual CMake/P1689 graph plus negative-edge tests, formatter and final diff review. No added external dependency and no broad using-directives (SYN-013).
- Checkpoint, evidence and roadmap update; only verified increments may be committed and pushed. No live signing/submission or real-money operations.

## References and revisit

EIP-1559: https://eips.ethereum.org/EIPS/eip-1559 (consulted 2026-12-11). Revisit the narrow access-list policy and resource budget with independent conformance vectors before expanding the codec. Initial preparation delivered at f87f830; hosted baseline and formatting run 48799283860 passed. Local ASan/UBSan 25/25 (leaks off), installed consumer 1/1 and actual/negative architecture passed. Production approval and full P03 exit remain pending.
