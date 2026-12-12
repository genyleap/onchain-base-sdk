# ADR-0071 — Caller-driven asynchronous Qt signing lifecycle

Status: superseded by ADR-0072; lifecycle semantics migrated into framework-neutral TransactionSigning. Historical evidence only.
Date: 2026-12-12.
Authority: ai-for-modern-cpp efea260e0e1412bf476f5b90ec66551ec159e6af.
Related: ADR-0025, ADR-0070.

## Decision

Extend the existing optional Qt module with a noncopyable, nonmovable single-use
AsyncSession owning the original approval and caller-unique non-null QUuid.
Before returning the owning binary request, validate the block and recompute
the immutable preimage digest. Handoff is conservatively treated as potentially
dispatched. Complete only in AwaitingReply, set RequiresReconciliation before
processing a reply, reject correlation mismatch, reuse canonical signature
parsing and the existing VerifiedSignature::request using an internal signer
that returns the already received signature without external action. Check
fresh caller-attested block and digest and recover the original expected address.
Trusted explicit rejection is terminal; every other post-handoff failure or
exception requires reconciliation. Preflight failures are terminal NotDispatched;
cancel before handoff is CancelledBeforeDispatch, after handoff requires
reconciliation. Late, duplicate and early replies cannot produce a verified result
outside the single awaiting state. No automatic retry or reset.

The caller owns identifier uniqueness, authenticated routing, event scheduling,
provider lifetime during each call, serialized single-thread access, external
cancellation and durable evidence. No UUID security/authentication guarantee,
worker, retained callbacks/provider references, timer, remote cancellation,
process recovery, custody or broadcast. Do not discard an unresolved attempt
or infer that signing did not occur from local cancellation. Keep the existing
synchronous adapter and base SDK unchanged. Share request and signature decoding
helpers between both Qt interfaces.

## Evidence

Qt 6.12.1 / Clang 23.1.6 Linux x86_64: 17 new lifecycle cases using real Qt event
loop deferred reply delivery, real Keccak/recovery and a public non-executable
fixture; normal and instrumented totals 29/29 each, neutral build without
providers passes. See VERIFICATION.md. External live wallet, independent package
export, native mobile/WASM, formatter, leak-enabled and production gates remain
unverified.
