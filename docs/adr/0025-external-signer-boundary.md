# ADR-0025 — Explicit external signer and recovered-address verification

Status: Accepted for bounded development at 454b2cb; hosted run 48807464966 passed. Not production approval.
Date: 2026-12-11.
Authority: ai-for-modern-cpp efea260e0e1412bf476f5b90ec66551ec159e6af.
Related: P03, ADR-0021–0024.

## Decision

Introduce a synchronous caller-selected Signer interface in the existing signing module. The SDK neither chooses an implementation nor owns private keys, credentials or custody; signer implementations must independently enforce authorization and document blocking/concurrency. Request receives an owning approval and observed block by value; validate block equality and recompute the exact immutable preimage digest using the explicitly selected Keccak provider before one signer invocation. Propagate typed approval, digest-provider, signer and recovered-address failures without retry. Use existing canonical crypto::Signature and recoverAddress, compare the recovered address to the expected signer. Return an invariant-bearing VerifiedSignature retaining the approval and signature, not a wire envelope, transaction identifier or submission authorization. No default construction or assignment. Exceptional failures may propagate.

This boundary is caller-trust dependent: an observation is an attestation, not independent fresh chain evidence, and a trusted signer/recovery/hash provider can fail or misbehave. No autonomous signing, freshness proof, replay protection or guaranteed cancellation. Unknown outcomes are not retried. The caller must reconcile them and separately verify fresh observations before dispatch and submission. Signer can block; future platform adapters own async/cancellation and custody. No new external dependency.

## Verification

Scripted providers and signer: stale block, changed digest and hash failure before invocation, unknown signer outcome with one invocation, recovery failure, wrong recovered address, success bound to original capture; nondefault/nonassignable compile checks. Installed combined crypto consumer uses public deterministic static low-S ECDSA fixture and real EthashKeccak/Secp256k1Recovery for the fixed unsigned type-2 preimage (gas 1, intentionally not executable). Simulation evidence is synthetic and not a real RPC simulation. No private key implementation or broadcast. Neutral, installed, sanitizer, actual/negative graph, combined experimental provider integration and hosted formatting/baseline required. Separate production provenance remains open.
