# ADR-0076: Canonical Base64 and passive x402 HTTP projection

- Date: 2026-12-13
- Status: Bounded development increment verified; production qualification open.
- Authority: efea260e0e1412bf476f5b90ec66551ec159e6af.
- Scope: V3 additive public modules and installed components.

## Decision

No existing project Base64 owner was found. Add dependency-free `onchain.encoding.base64` / Base64 using [RFC 4648 sections 3, 4 and 10](https://www.rfc-editor.org/rfc/rfc4648.html). Canonical padded standard alphabet only, reject non-alphabet characters, misplaced padding and nonzero unused bits. Binary-safe owning strings, no retained views. Local decoded-size ceiling 1 MiB; caller may lower it, including zero. Check encoded and decoded lengths before allocation. No third-party provider.

The pinned [x402 HTTP transport specification](https://github.com/x402-foundation/x402/blob/5a7491165101cfeb52125fed3e7dd364978ed236/specs/transports-v2/http.md) locates PaymentRequired JSON in a Base64 header on HTTP 402. Add `onchain.payment.x402.http` / X402Http under the existing optional JSON provider profile. Compose Base64, X402Json and X402 without importing a transport or crypto provider. Require status 402 and exactly one case-insensitive PAYMENT-REQUIRED field; allow outer SP/HTAB and reject combined or noncanonical values. Local budget: 128 fields, 32 KiB total field name/value bytes, 16 KiB decoded JSON. Preserve layered failure categories. The input is an independently parsed complete HTTP response projection retaining duplicate occurrences, not raw HTTP syntax or trusted origin evidence. No HTTP request or payment authorization.

The existing message transport owns complete reply body bytes and classifies non-2xx HTTP responses as rejection. Preserve that contract; do not change JSON-RPC behavior or infer HTTP 402 headers from a body. A future reviewed HTTP adapter must expose status and bounded headers and retain duplicate occurrences. No implicit retries, signing or settlement. The existing strict X402Json subset remains unchanged.

## Verification

RFC 4648 vectors, binary round trips, bounds and malformed cases; pinned upstream HTTP example and status/header/limit/policy failures; default/optional builds, installed consumers and sanitizer tests. See VERIFICATION.md for observed results. No production qualification or phase acceptance.
