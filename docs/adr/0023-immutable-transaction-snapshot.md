# ADR-0023 — Immutable prepared transaction snapshot

Status: Accepted for bounded development at 87bb14f; hosted run 48803762592 passed. Not production approval.
Date: 2026-12-11.
Authority: ai-for-modern-cpp efea260e0e1412bf476f5b90ec66551ec159e6af.
Related: P03, ADR-0021, ADR-0022.

## Decision

Add PreparedTransaction to the existing signing module. A checked factory captures the expected chain, explicit intended signer, canonical unsigned type-2 preimage, and digest from the caller-selected Keccak provider. Validate before dispatch. Capture metadata before crossing the provider boundary and move the owned preimage into private const shared state. No exposed mutable views: preimage returns a separate owning copy; fixed-width values return by value. Copy construction is cheap and nonthrowing; no default construction or assignment; construction from an rvalue copies the immutable state handle, so the source remains valid. No null state can be constructed through the public API. Allocation or exceptional provider failures can throw. No new dependency or change to existing signing digest or preparation contracts.

This snapshot is not approval, simulation evidence, verified signer identity or independent chain evidence. A caller-selected provider is trusted; digest alone cannot establish the identity of the full snapshot or distinguish equal digests from faulty providers. Subsequent authorization must bind chain, signer, exact bytes and simulation evidence, with explicit approval and freshness policy. Do not invoke a signer before that boundary exists.

## Acceptance

Exact canonical preimage delivered to scripted provider including nonempty calldata, error propagation and no provider invocation on chain mismatch, mutation of input and returned copy cannot change captured bytes, copy/rvalue construction preserves state. Compile-time nondefault/nonassignable and nothrow copy checks. Neutral and installed tests, ASan/UBSan, actual and lexical dependency checks and hosted formatting/baseline required. No live signing or submission.
