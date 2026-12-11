# ADR-0033 — Explicit durable attempt reservation boundary

Status: Accepted for bounded development at 55a1b7b; hosted run 48828010969 passed. Not production approval.
Date: 2026-12-11.
Authority: ai-for-modern-cpp efea260e0e1412bf476f5b90ec66551ec159e6af.
Related: P03, ADR-0029–0032.

## Decision

Expose a caller-selected AttemptJournal interface in the existing signing module. Its reserve operation must atomically reserve the chain/sender/nonce key across processes and durably commit the exact RecoveryRecord before reporting success; duplicate attempts, including the same hash, are rejected. Unknown commit is not a retryable result. No release operation or default storage. Implementations own authentication, concurrency and actual storage durability and may block or throw.

Add opt-in JournaledSubmissionSession in TransactionRpc, composing rather than modifying existing SubmissionSession. Exclusively borrow journal, Client and tracker on one serialized context. Check tracker readiness, explicit authorization, block equality and current operation controls before synchronous journal reservation. Mark local failure before crossing the journal boundary; only explicit successful reservation permits first RPC dispatch. Propagate errors and exceptions without retry. Delegate chain verification, second explicit authorization, delivery and acknowledgement semantics to existing session. Preserve the record even if later write is definitely not sent or the session is abandoned. No automatic release, signer, nonce selection or resend. This is additive; existing manual submission remains caller-persistence-dependent.

The interface and scripted tests cannot prove actual durable storage, cross-process exclusion, crash recovery or data authenticity. An actual qualified adapter and recovery-only RPC path are still required. No new dependency, live signing or broadcast.

## Verification

Scripted journal double: denied/stale/expired requests never reserve, unavailable/invalid/unknown commit and exceptions never dispatch, duplicate across reconstructed local trackers rejected by the shared test double, exact captured identity, single reservation, abandonment, revoked authorization and successful matching acknowledgement. Required RPC, neutral, installed, sanitizer and graph gates plus hosted baseline/formatter. At entry, initial build was blocked by shared process session capacity; no passing test claimed.
