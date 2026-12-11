# ADR-0027 — Single-attempt submission reconciliation tracker

Status: Accepted for bounded development at 24a0aa2; hosted run 48810821501 passed. Not production approval.
Date: 2026-12-11.
Authority: ai-for-modern-cpp efea260e0e1412bf476f5b90ec66551ec159e6af.
Related: P03, ADR-0021–0026, Q03, Q05.

## Decision

Add caller-driven SubmissionTracker to the signing module. It owns a copy of the immutable signed transaction and is noncopyable/nonmovable. Reserve one local attempt only after distinct explicit submission authorization and the existing exact-block approval check. AwaitingOutcome is a local reservation, not evidence of network activity. Accept one terminal delivery observation: NotSent, UnknownDelivery or Acknowledged with the exact signed hash. Wrong acknowledged hash returns an error and leaves Unknown. No attempt can be started again on the tracker, even after NotSent; there is no automatic retry or new nonce selection.

Receipts are caller-attested observations of execution, not finality. After acknowledged/unknown delivery, accept matching hash and chain with known success/revert outcome; identical receipt is idempotent. Reject conflicting receipt while inclusion is recorded. A same-height different block hash on the same chain explicitly invalidates inclusion and records the observed replacement; reject stale receipt at that height unless the replacement observation is updated. Allow reinclusion with matching identity after reorg. Preserve signed wire, hash, sender and nonce through every state. The tracker retains only current inclusion and most recent replacement observation; no historical canonicality or multi-block finality inference. Caller must provide fresh authenticated observations, serialize access and persist exact identity before dispatch. A new tracker cannot prove absence of previous attempts; durable crash recovery, cross-instance replay prevention, nonce reconciliation queries and actual RPC submission remain open. No network or signer call; no dependency edge change.

## Acceptance

Test rejected or stale authorization, duplicate begin/delivery, mismatched acknowledgement leaves Unknown, exact chain/hash receipt, conflicting receipt and changed-block invalidation, stale receipt rejection, reinclusion/revert, exact preserved identity and NotSent/Unknown/Acknowledged paths. Neutral, installed, ASan/UBSan, actual/negative graph and hosted baseline/formatter required. No production or test-chain broadcast.
