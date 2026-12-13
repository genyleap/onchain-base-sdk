# ADR-0133: Passive Stocks asset redirect observations

- Date: 2026-12-13
- Base: 6ae9d6b55724f0623407cc4de5da426c6e9856ee.
- Status: Implemented, with retrieval and live qualification separate.
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af.

## References

Official documentation reviewed 2026-12-13:
- https://docs.base.org/sdks/tokenized-stocks/api-reference/get-token-icon
- https://docs.base.org/sdks/tokenized-stocks/api-reference/get-token-prospectus

Both routes are GETs returning HTTP 302 and Location rather than JSON.
The icon route documents 404 and 503; the prospectus route documents 400
and 404. The ticker includes its token suffix. File extensions are optional.

## Decision

Introduce an additive owning AssetReadRequest in the existing Stocks
module with independent Base mainnet token and ticker policy, validated
asset kind, and fixed Coinbase origin. Reuse the existing restricted
ticker grammar. Use extensionless origin-form targets for the two
documented routes. Preserve the token policy and ticker by value.

Interpret status and all caller-associated Location field values, without
reading or trusting an error body. A 302 requires exactly one Location.
The icon reference is bounded to 2048 printable ASCII bytes, has an
HTTPS prefix and no spaces; it is opaque untrusted text, not a validated
URL or destination allowlist. The prospectus reference reuses the
existing restricted ADGM document path profile. A Location on a
non-302 response is rejected. Distinguish documented unavailable
outcomes and unsupported statuses. Retain the reported location by
value. The service does not echo token identity; the caller must
authenticate origin, associate the response, and collect every
case-insensitive Location header without merging duplicate fields.

No automatic HTTP dispatch, redirect following, DNS resolution, file
download, PDF/image processing, legal or provenance verification,
credentials or financial effects. The existing JSON request and HTTP
bridge contracts are unchanged. No new external dependency.

## Verification

Synthetic cases exercise both targets, owned input and output lifetimes,
the documented unavailable outcomes, missing and repeated Location,
bounded reference text, the restricted prospectus path, invalid
policy and unsupported status. See VERIFICATION.md for executed results.

Executed: full Clang 23 RPC+Keccak+HTTPS 232/232, actual architecture and install PASS; initial consumer failed due stale package directory, corrected installed consumer 13/13 and targeted ASan/UBSan 13/13 PASS (leaks off). Sessions 543e4383-d8d5-4ac6-8826-efb26e0d5824 and b8fed8a6-018d-4dfa-8121-89cf63b773e3. Source layout, lexical graph and diff checks PASS.
