# ADR-0026 — Immutable signed EIP-1559 envelope and reconciliation identity

Status: Accepted for bounded development at f84445b; hosted run 48809354328 passed. Not production approval.
Date: 2026-12-11.
Authority: ai-for-modern-cpp efea260e0e1412bf476f5b90ec66551ec159e6af.
Related: P03, ADR-0021–0025, Q05.

## Decision

Add SignedTransaction to the signing module. Accept only a VerifiedSignature, not arbitrary external signed bytes. Use the exact immutable unsigned type-2 preimage, decode its canonical RLP list using the existing bounded codec, validate type byte and nine-item shape, decode the nonce as uint64, recheck the original digest using the caller-selected Keccak provider, append canonical unsigned parity/r/s as three RLP items, encode the twelve-item signed list and prepend type 0x02. Derive a distinct TransactionHash from the complete signed wire. Preserve original approval and verified signature, nonce, wire and hash in private const shared state; no default or assignment, rvalue construction copies the handle, wire returns a separate owning copy. Provider errors distinguish digest and envelope hash stages; no signer invocation or retry.

Add direct private RLP import/link edge to signing implementation; no change to public imports, dependencies or previous contracts. Empty access list restriction and calldata budget are inherited from PreparedTransaction. The output is not authorization to submit, proof of inclusion or live chain validity. Explicit caller-selected providers remain trusted. Actual simulation, fresh chain evidence, submission delivery classification/reconciliation, receipt/reorg state remain open. No live transaction or custody.

## Acceptance

Exact scripted signed bytes including zero parity, trimmed r/s, nonempty calldata, digest and hash errors, nonce, immutable ownership, original capture and no signer reinvocation. Independent signed fixture hash checked using installed real Keccak and secp256k1 providers. Neutral, installed, sanitizer, combined candidate, actual and negative graph and hosted formatting/baseline required. No new external dependency.
