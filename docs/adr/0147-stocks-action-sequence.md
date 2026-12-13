# ADR-0147: Bounded Stocks corporate action sequence

- Date: 2026-12-13
- Base: 35d0507
- Authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Implemented and locally verified; installed Clang and targeted ASan/UBSan pass. Independent GCC 16.2 consumer passes; bounded two-page public service observation now passes; authoritative history and independent deployment qualification remain open.

## Decision

Add decodeCorporateActionSequence for already received corporate action pages, using the existing per-page decoder and one optional independent token policy across all pages. Share the bounded cursor and aggregation algorithm with ADR-0146 inside the owning module, retaining the existing catalog API, error types and record identity. Limit action sequences to eight pages and 800 actions. Reject duplicate UUIDs, repeated cursors and incorrect cursor progression. Multiple distinct actions for one contract remain valid. Preserve order, terminal continuation and per-page failures. Inputs borrowed only during the call; result owns data and is returned only on complete validation of supplied pages. Caller authenticates and associates replies with unchanged request filters. No automatic traversal, dependency, economic adjustment, authorization or snapshot/chain proof.

## Verification

V3 additive API and shared internal implementation. Exercise both sequences, policy mismatches on subsequent pages, UUID identity, multiple actions for one token, cursor cycles, ownership, bounds and failure propagation. Build affected SDK importers and verify package consumers and sanitizers separately. See VERIFICATION.md for actual results.
