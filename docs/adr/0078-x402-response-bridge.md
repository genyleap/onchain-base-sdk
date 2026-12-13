# ADR-0078: Typed HTTP response-to-x402 projection

- Date: 2026-12-13
- Status: Bounded development increment verified; production qualification open.
- Authority: efea260e0e1412bf476f5b90ec66551ec159e6af.
- Scope: V3 additive overload and import/link edge.

## Decision

Add an overload accepting the owning Http Response and independent X402 Policy by const reference. Preserve the original borrowed Header API. Bound the count before populating a fixed-size array of transient Header views; preserve every occurrence and its order and delegate to the existing status/header/Base64/JSON/policy decoder. No body fallback, no new parsing, no additional dynamic allocation for the projection. Return owning passive Requirement or original layered error. The response does not prove origin authentication or approval. X402Http gains a dependency on provider-neutral Http, not a concrete network or crypto adapter. Default X402 remains Core-only.

## Concrete HTTPS integration review

The existing HTTPS exchange owns a single request, callback, socket, outgoing POST and incoming parser. Its implementation binds a fixed endpoint target and maps non-2xx responses into RPC-specific failures, including 402 and 429. Its TLS setup, routing, asynchronous state machine, cancellation/drain and delivery semantics are useful but must not be duplicated or exposed as a second competing provider implementation. A future V3 increment should extract a shared private exchange mechanism, with protocol-specific request construction and completion projection, rather than alter the existing body-only public contract. The HTTP adapter must preserve initial headers independently of body parsing, reject unsupported trailers/upgrades and EOF-delimited framing, enforce bounded buffers and verify origin. Keep existing RPC tests and add local authenticated fixture coverage for GET/POST, 402, duplicate fields, cancellation and invalid framing. No redirect or retry; no public traffic or payment is authorized by this decision.

## Verification

Offline parsed response fixture, mixed-case header, ownership after source destruction, duplicate/missing fields, body-only challenge rejection, wrong status, invalid Base64 and caller amount ceiling. See VERIFICATION.md for actual build/test counts. No network adapter or payment acceptance.
