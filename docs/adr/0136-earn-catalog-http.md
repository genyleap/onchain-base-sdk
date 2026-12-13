# ADR-0136: Enriched Earn catalog HTTP integration

- Date: 2026-12-13
- Base: 75c324c (Add enriched Earn catalog observations).
- Status: Implemented; qualification evidence recorded separately.
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af.

## Decision

Add the stateless CatalogReadRequest and separate CatalogResult and
CatalogCompletion types. Reuse the existing fixed GET catalog route,
bounded JSON bridge, status/error classification, completion ownership
and concrete api.base.org:443 origin binding. The legacy ReadRequest,
ReadResult and Catalog layouts and semantics remain unchanged.
The enriched plan is explicitly selected by the caller; no second GET,
automatic continuation, additional headers or credentials are introduced.

The decoder retains reported APY, TVL and incentive availability/staleness
with exact numeric representations and bounded campaign count. No inference
of campaign eligibility, fee schedule, freshness or onchain provenance.
No new dependency or financial operation.

## Verification

Scripted and local TLS fixtures cover the fixed GET, owned enriched result,
exact USD text, continuation metadata, mismatched origin, non-200 service
failure, invalid media type and malformed enriched response. Local TLS
uses the existing synthetic origin declaration; no production service
authentication or live traffic. See VERIFICATION.md for executed evidence.

Executed: Clang 23 RPC+Keccak+HTTPS 237/237, actual architecture, installation, standalone ReadHttp 5/5 and ReadHttps 6/6 (session b79db9ad-664e-4af2-8bed-c13722f00d07 exit 0); targeted ASan/UBSan 11/11 (session ff379880-676f-4584-8acb-3f3d0492f086 exit 0; leaks off). Pinned source layout, lexical architecture and diff checks PASS.
