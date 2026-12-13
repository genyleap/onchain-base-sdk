# ADR-0079: Shared private HTTPS engine and concrete HTTP adapter

- Date: 2026-12-13
- Status: Bounded development increment verified; production qualification open.
- Authority: efea260e0e1412bf476f5b90ec66551ec159e6af.
- Scope: V3 additive HTTPS public adapter and private engine refactoring.

## Decision

Keep the experimental Https component and existing provider versions. Retain HttpsTransport's fixed target, POST JSON construction, body-only result, status mapping (429 RateLimited, other non-2xx RemoteRejected), reply checks and callback API. Add HttpsOrigin and HttpsHttpTransport implementing the provider-neutral HTTP Transport contract. An internal closed variant holds the two typed operation/request/callback/result alternatives; shared Exchange and Engine own socket, TLS verification, routing, poll, cancellation, deadlines and drain behavior. No second TLS state machine or provider.

The new HTTP adapter uses each request's GET/POST target, allowed headers and body, supplies adapter-owned Host and framing, and returns owning final status and initial fields even for 402/429. Local raw header budget 32 KiB (RPC remains 16 KiB), Http field count and body limits apply. Initial profile accepts explicit length or bodyless final responses only; reject transfer codings (including chunked), trailers, upgrades, interim responses, EOF framing and non-identity content encoding. This intentionally avoids ambiguities between initial fields and trailers. Boost.Beast basic_fields can group repeated names; preserve individual parsed occurrences and same-name order, not raw interleaving across different names. No request/response credentials are logged. No redirect, proxy, automatic payment, reuse or application retry.

Existing explicit numeric route and opt-in DNS mode retain the same trust and serialized caller-poll requirements; native resolution is not hard-deadline bounded. No new provider installation or public network call.

## Verification

Retain existing HTTPS and RPC-over-HTTPS regression fixtures; add actual local TLS fixture tests for GET/POST, 402 with interleaved duplicate headers, 429 body, unsupported framing/coding, bounds, cancellation and wrong TLS identity. Verify installed Https-only consumer and relevant graph. See VERIFICATION.md for observed outcomes. No production or test-chain payment acceptance.
