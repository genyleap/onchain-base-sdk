# ADR-0011 — Bounded asynchronous transport contract

Status: accepted for P02 development increment.
Date: 2026-12-11.
Authority: ai-for-modern-cpp efea260e0e1412bf476f5b90ec66551ec159e6af.

## Decision

Introduce onchain.transport as an independent standard-library-only module. It owns a validated Request with copied message bytes, explicit monotonic deadline, shared stop_token and bounded response budget. Use std::expected for recoverable local/transport failures and an owning std::move_only_function<void(Result) noexcept> for one terminal completion after acceptance. A synchronous rejection implies no send and no callback. A successful submission is acceptance, not remote success. Completion may occur inline; callers must be prepared for this and keep the adapter alive and any external capture valid. Backends must document scheduling, shutdown, concurrency, queue bounds and cancellation/deadline enforcement. There is no implicit worker, thread, endpoint, retry or redirect. The initial test fixture has one deferred slot and is not an actual network implementation.

Use a 4 MiB maximum message and 1 MiB default reply cap as conservative initial configurable resource policies (not latency/SLO or protocol requirements). Validate size before copying; adapters must cap reads before materializing the complete reply. Require a nonempty message and nonempty complete reply, positive reply limit and a future absolute deadline; cancellation wins over deadline expiry. An explicit clock time parameter supports deterministic validation tests. Request payload access is a borrowed lvalue view with rvalue access deleted; moved-from requests are only for assignment/destruction. Allocation errors before acceptance can propagate; adapters must convert failures after acceptance into a terminal completion.

Failure delivery is Unknown by default, NotSent only with proof, or ReplyReceived for a complete reply even if late/invalid. A reply does not prove remote execution or canonical chain state. This distinction is required to prevent future ambiguous transaction submission retry errors. No credential or payload logging.

Alternatives: a synchronous blocking transport would impose unsuitable scheduling on GUI/mobile and cancellation flows; standard futures alone do not express bounded cancellation, acceptance versus completion or executor behavior. A project-specific coroutine runtime is not justified for this increment. The owning callback interface supports later platform-specific adapters and composition without leaking native library handles. Existing ABI/Crypto/Core are unaffected. No Core dependency needed for transport; update planned/actual graph. Feature-probe the standard callable and cancellation support; no draft execution/contract facility or blanket using-directives.

## Consequences

The public interface is additive and testable offline. It does not itself enforce backend resource/concurrency correctness; concrete HTTP/TLS/WS adapters require fault, cancellation, queue, lifecycle and integration tests. JSON validation and RPC correlation belong above this boundary. No network or production readiness claim. See docs/API.md and docs/VERIFICATION.md.
