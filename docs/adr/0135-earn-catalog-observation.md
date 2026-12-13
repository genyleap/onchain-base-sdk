# ADR-0135: Enriched Earn catalog observations

- Date: 2026-12-13
- Base: ec846953a2638da65a145346c2dded10d815081b.
- Status: Implemented; verification recorded separately.
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af.

## References

Reviewed official Base documentation on 2026-12-13:
- https://docs.base.org/sdks/base-earn/api-reference/list-vaults
- https://docs.base.org/sdks/base-earn/api-reference/get-vault
- https://docs.base.org/sdks/base-earn/concepts
- https://docs.base.org/sdks/base-earn/faq

The catalog documents APY windows, TVL and Upshift incentive status. The
campaign array element schema and a structured fee schedule are not
specified in these references. The Morpho wrapper's stated zero management
and performance fees are distinct from underlying curator fees. Missing
fee-adjusted amounts cannot establish zero fees.

## Decision

Add CatalogEntry, CatalogObservation and decodeCatalogObservation as an
additive enriched catalog projection. Reuse the bounded catalog parser,
row identity grammar, duplicate detection, pagination and existing metrics
and incentive status validation; parse the response once. Preserve old
Catalog, ReadResult and decodeCatalog behavior, including ignoring
unprojected metrics and incentives. Factor incentive status validation
shared with decodeVaultObservation. Missing values remain unknown.
Preserve signed exact basis-point sums, decimal USD text, atomic
underlying amounts, UTC timestamps and independent incentive availability
and stale flags. The campaign count is only the number of array elements
reported; do not infer any element schema, eligibility or completeness.
Limit the campaign array to 128 elements as in the detail decoder.
Morpho incentive objects remain outside the restricted enriched profile.

Do not infer a fee schedule, encode a permanent fee constant, or add
financial execution. The existing HTTP plan still returns the legacy
Catalog variant; callers may use the new decoder on an associated reply.
No new dependency, provider, network access or public layout change.

## Verification scope

Synthetic tests cover mixed providers, missing observations, exact large
decimal USD values, signed basis points, timestamp validation, incentive
flags, count bounds, duplicates, non-success status and legacy projection
compatibility. See VERIFICATION.md for executed evidence.

Executed: Clang 23 RPC+Keccak+HTTPS 235/235, actual architecture, installation and standalone Earn consumer 12/12 (session 565e543e-da79-4852-b15f-f99858ab950b exit 0); targeted ASan/UBSan 12/12 (session 5fb093ec-5125-42f0-ad84-efee1629de9f exit 0; leaks off). Pinned source layout, lexical architecture and diff checks PASS.
