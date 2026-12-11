# ADR-0036 — Bounded connection-local notification queue

Status: Accepted for bounded development at 05097fa; hosted run 48844310001 passed. Not production approval.
Date: 2026-12-11.
Authority: ai-for-modern-cpp efea260e0e1412bf476f5b90ec66551ec159e6af.
Related: P06, ADR-0018–0020, Q04.

## Decision

Add NotificationQueue within the existing optional RpcCodec module, independent of I/O and without a new dependency edge. Caller serializes operations and supplies notifications successfully routed by SessionRouter, transferring a bounded logical copy into an owning FIFO. It is not a second JSON parser. Reuse the existing visible-ASCII subscription ID validation without altering parser/router semantics. The initial limits are 64 items and 1 MiB of combined decoded subscription ID/result JSON bytes; allocator overhead and application-owned copies are excluded. Check count and remaining byte budget before copying; no wraparound. Preserve FIFO and duplicates, including identical payloads, since their semantic identity cannot be inferred at this layer.

Any invalid admission, capacity exhaustion or resource failure permanently closes ingress and records a sticky typed cause; earlier queued items remain drainable. Explicit close is graceful and preserves any prior fault. A failed admission is an explicit stream gap, not successful delivery or a retry opportunity. Caller aborts the associated connection and reconciles using an independently maintained checkpoint before opening a new queue. No reset, silent eviction, implicit reconnect or replay, callbacks, threads or network. No changes to existing public class layouts or signatures. No independent ABI comparison.

## Verification

Separate queue case: routing while a request is pending, exact large numeric token preservation, copied ownership, duplicate/FIFO preservation, exact count and byte budgets, sticky faults, drain after failure, graceful closure and invalid ID/empty result. RPC and installed consumers, ASan/UBSan, neutral and graph/profile checks; hosted baseline/formatting plus combined RPC/journal diagnostics. Allocation failure injection, actual replay/checkpoint and WSS orchestration remain separate.
