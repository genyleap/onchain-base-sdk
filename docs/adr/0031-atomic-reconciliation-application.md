# ADR-0031 — Atomic application of reconciliation observations

Status: Accepted for bounded development at 4db80fc; hosted run 48823481227 passed. Not production approval.
Date: 2026-12-11.
Authority: ai-for-modern-cpp efea260e0e1412bf476f5b90ec66551ec159e6af.
Related: P03, ADR-0027–0030.

## Decision

Keep network observations passive until explicitly applied. Add SubmissionTracker::reconcile in the existing signing module and applyReconciliation in the optional TransactionRpc module. The composition validates original transaction hash, expected sender, exact nonce and nonce-observation chain. The tracker rejects pre-attempt, awaiting-outcome and definitely-not-sent states, stages the optional replacement-block and receipt transitions in a private candidate sharing the immutable signed handle, and commits only when both transitions pass. Reuse observeReorg/observeReceipt, preserving their existing validation and semantics. A missing receipt does not invalidate inclusion; a replacement is an explicit caller-attested same-height different block observation, not inferred from nonce or receipt absence. Return only local state and numerical relation between observed account nonce and original transaction nonce. No allocation of new wire, network, new attempt, or automatic retry. No layout or existing signature change; no new dependency edge.

Callers authenticate observations and replacement blocks and serialize access. This operation is atomic only with respect to its serialized in-memory tracker transition; it is not a database transaction or independent canonicality/finality proof. Observations from separate requests can be stale. The replacement evidence is caller-supplied, not automatically acquired by this increment. Durable attempt journaling, restart recovery and cross-process exclusion remain open. No live signing or broadcast.

## Verification

Apply actual scripted RPC observation for success/revert to an unknown tracker. Compare below/equal/above nonce with no receipt; reject wrong hash, sender, nonce and chain; preserve known inclusion on null; reject conflicting receipt and atomically roll back invalid combined replacement/receipt; verify explicit reorg, stale receipt rejection and reinclusion, including one combined successful replacement/receipt. Prove no second attempt or signer invocation. RPC, installed, neutral, ASan/UBSan, graph and hosted checks.
