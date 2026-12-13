# ADR-0141: Bounded Earn service error projection

- Date: 2026-12-13
- Base: c7581a1
- Authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Implemented and locally verified; live rejection qualification remains open.

## Decision

The official Base Earn error contract (https://docs.base.org/sdks/base-earn/errors, reviewed 2026-12-13) documents eight unsuccessful HTTP statuses and three diagnostic fields. Add an independent passive `decodeServiceError` operation and owning `ServiceError` aggregate with a status enum. Preserve existing success decoders, layouts, dependencies and transport behavior. Callers must associate the actual response and authenticate the service separately. No retry, signing, transaction preparation or execution is introduced.

Reuse the bounded JSON parser and existing printable-text validation. The local profile limits the body to 16 KiB and the nonempty ASCII strings to 128, 2048 and 128 bytes respectively. These are SDK limits, not service guarantees. Reject unsupported statuses, invalid field types, missing fields and duplicate keys; ignore unprojected metadata. Return owned untrusted text for caller-controlled redaction; never log automatically. Parsing and validation are bounded by input size and existing JSON budgets; no additional external dependency.

## Verification

V3: additive public API in the existing module. Check documented and unsupported statuses, malformed fields, duplicate keys, size bounds, lifetime and unchanged success-decoder semantics in the SDK and independent installed consumer. Rebuild affected Earn and read transport surfaces. Record actual results in VERIFICATION.md; live error envelopes remain unqualified.
