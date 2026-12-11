# ADR-0013 — Asynchronous single-request RPC composition

Status: accepted experimental development increment.
Date: 2026-12-11.
Authority: ai-for-modern-cpp efea260e0e1412bf476f5b90ec66551ec159e6af.

Compose the existing RPC codec and caller-selected Transport in onchain.rpc.client. Use a noncopyable, nonmovable Client with a local monotonic uint64_t sequence; zero denotes exhaustion, max is used once, no wrap/reuse. Consume IDs after local control/callback preflight even on encoding or submission rejection. The caller serializes submission/destruction and prevents cross-client ID collisions on multiplexed transports. No background worker, global ID registry or implicit retry.

The transport owns the request and terminal callback after acceptance. The callback captures the exact request ID, copied controls and owning move-only completion, never the Client. It can run inline and can outlive Client; external callback captures and the borrowed transport must remain valid. Transport is responsible for actual cancellation/deadline scheduling, bounded I/O and exactly-once behavior. The Client checks controls around bounded synchronous codec work, verifies the reply ID, enforces the reply size before decoding, and converts reply exceptions at the nonthrowing completion boundary to typed failures. No active interruption of synchronous parsing is promised. Synchronous allocation failure may propagate before acceptance.

Keep local, codec and transport errors in a discriminated variant with delivery evidence. Immediate rejection means NotSent and no callback. Preserve backend failures verbatim, even when cancellation is concurrently requested. Complete replies that fail decoding/control checks are ReplyReceived, not proof of transaction execution. Correlated remote errors remain normal RPC outcomes. Never retry a request automatically.

Additive public interface; no changes to existing codec or transport exports. Module imports only codec and transport; no provider headers or Core dependency. Share the optional experimental RPC profile with RpcCodec and expose RpcClient installed component. Ordinary consumers do not discover Boost. SYN-013 owning namespace, explicit sibling-module names, narrow fixture aliases. No actual I/O, subscriptions, thread-safety of arbitrary backend or network/production security qualification inferred from offline tests.
