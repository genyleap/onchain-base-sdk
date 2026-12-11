# ADR-0017 — Persistent WebSocket session boundary

Status: partially implemented by ADR-0019 (sequential session) and ADR-0020 (bounded caller-driven routing); concurrent I/O and automatic dispatch remain proposed.
Date: 2026-12-11.
Authority: ai-for-modern-cpp efea260e0e1412bf476f5b90ec66551ec159e6af.

## Context

ADR-0016 introduced a one-shot WSS transport. Its first received text message is passed to the single-envelope RPC codec; this is safe only when the peer is expected to reply directly. It cannot implement a long-lived subscription stream. A notification or unrelated response must not complete an RPC successfully. The RPC/WSS loopback composition fixture covers this boundary.

## Proposed design

Keep the existing one-shot Transport and WssTransport contracts unchanged. Introduce a distinct caller-polled message session, with transport-level states connecting, open, closing, closed and failed; expose independent send and receive operations and explicit close. Only one underlying write and one underlying read may be active; provider callbacks must retain the owned buffers through completion. No background SDK thread or automatic reconnect. Establish absolute deadlines and cancellation semantics for connect, send, receive and close. Closing or failure terminates accepted operations exactly once; preserve NotSent vs Unknown for writes. Distinguish a clean peer close from an interrupted frame. Test control frames, fragmented text, TLS close, idle deadlines, abort and destruction before accepting persistent mode.

Start with a bounded single-flight RPC coordinator above the message session rather than treating every inbound frame as a request reply. Parse once using the existing strict bounded JSON tree machinery; classify correlated responses and narrowly supported eth_subscription notifications. Reject malformed or ambiguous mixed envelopes, duplicate decoded keys, wrong version and invalid ID/subscription type. Keep numeric result token spelling. A notification must never consume a pending response. Require an explicitly known subscription ID for routing; handle unknown IDs under a documented fail-closed policy. Do not invent an event queue: first design callback backpressure, maximum subscriptions, outstanding requests and message processing budget. Preserve nonwrapping request IDs for a logical connection; after connection loss return terminal failure, never replay a request or silently resubscribe.

ADR-0019 implements the narrower sequential persistent transport, and ADR-0020 implements the first explicit routing slice. This historical design does not establish concurrent send/receive, automatic subscription dispatch, reconnection, production TLS/security qualification or external network access. Consult the later ADRs and verification records for actual acceptance scope.
