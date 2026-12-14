# ADR-0178: Bounded queued redemption calendar projection

- Date: 2026-12-14
- Base: 815433e
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Clang 23 affected build and targeted tests PASS 2/2; lexical and affected scanner checks PASS, full actual graph and installed consumer not requalified.

## Decision

The published Base Earn Request Withdraw reference and Concepts page
(reviewed 2026-12-14) distinguish a pre-inclusion estimated claim date
from the actual queue date associated with the mined transaction and
redemption lag:

- https://docs.base.org/sdks/base-earn/api-reference/request-withdraw
- https://docs.base.org/sdks/base-earn/concepts

Add projectQueuedClaimDate to the owning Earn module. Restrict the
independent vault policy to Upshift, accept an independently established
Unix timestamp and full UInt256 lag, and compute the UTC calendar day of
their sum. Check each big-endian accumulation against the remaining
bounded timestamp range before multiplying or adding; do not truncate
a 256-bit value. The local date range is Unix epoch through
9999-12-31T23:59:59Z, using Gregorian calendar arithmetic, no local time
zone or leap seconds. Validate an optional estimated date with the
existing UTC grammar and classify unavailable/equal/different with
ValueComparison. Return an owning date and distinct typed failures.

This is a candidate calendar projection only. The documentation does not
establish the deployed queue implementation's exact rounding, historical
lag or event schema. The caller must independently establish both
inputs and confirm the actual queue record and receipt. No claimability,
eligibility, ownership, receipt authenticity, automatic redemption query
or claim construction is established. No signing, dispatch, write,
new dependency or change to existing DTO layouts.

## Verification

Use the existing Earn consumer cases plus new boundary vectors for
epoch, leap-day and year rollover, maximum supported date, full-width
lag rejection, invalid estimate and provider mismatch. Verify the
affected Clang 23 build, lexical and actual graph, and pinned formatting.
No repeated unrelated live tests. Record actual results before claiming
the increment verified. Full P08, other platform and production gates
remain open.
