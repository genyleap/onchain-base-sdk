# ADR-0022 — Provider-independent transaction signing digest

Status: Accepted for bounded development at dfe896c; hosted baseline and formatter 48801236354 passed. Not production approval.
Date: 2026-12-11.
Authority: ai-for-modern-cpp efea260e0e1412bf476f5b90ec66551ec159e6af.
Related: P03, ADR-0008, ADR-0021.

## Decision

Responsibility: derive the EIP-1559 unsigned signing digest using validated fields and an explicitly selected Ethereum Keccak-256 provider. The new onchain.evm.transaction.signing module depends on the existing transaction, core and crypto modules; the original preparation module remains independent of crypto. Reuse transaction::prepare and crypto::KeccakProvider::digest rather than duplicate encoding or select a default provider. The synchronous call borrows fields and provider, retains no views, and returns an owning distinct SigningDigest value. This passive value is not proof of approval, chain-state verification or a signed transaction identifier. Preserve preparation and provider errors as a variant; no provider call for rejected preparation, no fallback or retries. Allocation or exceptional provider failure may throw. No signer interface, custody, live signing or submission in this increment.

Alternatives: adding a crypto dependency to the preparation module would couple the pure codec to a provider contract; accepting arbitrary preimage bytes would allow callers to bypass its validation. Keep the separate composition boundary and only accept explicit fields in this increment.

## Verification

Scripted provider tests exact type byte and canonical preimage, returned digest bytes, zero provider calls on chain mismatch, and exact provider failure propagation. Independent installed consumer and neutral ASan/UBSan, observed import/target graph and negative tests, hosted clang-format-18 and baseline are required. A scripted provider is not cryptographic conformance. Add a real independent Keccak vector in the opt-in candidate profile before claiming integration qualification; provider provenance and production gates remain separate.

Revisit before immutable approval and signer lifecycle are implemented; distinguish signing digest and transaction hash, bind chain, intent, simulation evidence and explicit approval, and validate returned signatures. No new external dependency.
