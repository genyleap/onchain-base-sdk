# ADR-0142: Opt-in detailed Earn HTTP rejections

- Date: 2026-12-13
- Base: a69d1ac
- Authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Implemented and locally verified; live service qualification remains open.

## Decision

Compose ADR-0141 at the existing ReadHttp and ReadHttps boundaries. Add named submitDetailed entry points for ordinary Earn reads and enriched discovery, with independent result/completion aliases. Existing submit overloads and failure variants remain unchanged. Use the same owning request path, request bounds, media validation, exact origin binding and terminal callback contract. Only opt-in non-200 replies enter the bounded error decoder, after the same strict JSON media check. Retain HTTP status on invalid envelopes, unsupported statuses, invalid media and exceptional error decoding; preserve transport failure separately. A valid service rejection is always an unexpected result. No raw error body, implicit retry, redirect, credential handling or financial execution is added. No new dependency or module edge.

## Verification

V3 additive public API. Scripted and TLS fixtures exercise owned error metadata, media and malformed-envelope failures, status preservation, transport failure, origin mismatch, exactly-once callback and success regression. Local TLS fixture uses an explicit synthetic origin association, not a live Base service. Verify existing installed consumers and targeted sanitizers; record actual outcomes separately.
