# ADR-0188: Independent age policy for reported Earn metrics

- Date: 2026-12-14
- Base: 1943f883eefe38d1c3757e52ec3ace49a0c422fc
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Affected Clang 23 build and Earn tests PASS 19/19.

## Decision

The published Base Earn Get Vault and List Vaults responses carry separate
APY and TVL update timestamps and distinguish missing values from zero.
References reviewed 2026-12-14:
- https://docs.base.org/sdks/base-earn/api-reference/get-vault
- https://docs.base.org/sdks/base-earn/api-reference/list-vaults

Add assessMetricsAge in the owning Earn module. Accept an independently
selected Unix UTC reference time and inclusive maximum ages for APY and
TVL; do not silently choose a freshness threshold or query a clock.
Classify APY when at least one window is present, and classify USD and
underlying TVL separately even though they share a reported timestamp.
Distinguish unavailable values, missing timestamps, within-age-limit
observations, stale observations and future timestamps. Only compute
a nonnegative age for present values with valid nonfuture timestamps.
Zero-valued metrics are present, not absent. Validate supplied timestamp
grammar even if no associated value exists. The bounded four-digit
Gregorian calendar and signed day-count arithmetic support timestamps
before the Unix epoch; the independent reference clock is restricted
to 1970 through the end of 9999. No local timezone or leap-second handling.
Reuse the previous UTC grammar and the existing maximum reference-time
constant instead of maintaining another date parser.

Age classification is based on reported timestamps and the supplied
clock, not proof of authentic time, data completeness, correctness,
APY forecasts or actionable investment information. The function does
not revalidate arbitrary manually constructed numeric metric values;
use the existing validated wire decoders. Existing public DTO layouts
and dependency graph are unchanged. Rebuild importers for the additive
module interface. No network calls or financial actions.

## Evidence

V3 additive public API. Existing Clang 23 RPC/Keccak/HTTPS Debug tree
reconfigured and onchain_earn_tests rebuilt; session
6a8cc4d5-8e7b-4f8d-b900-6c83258a0bfb exit 0 (19.969 s).
The CTest expression ^base[.]earn[.] matched 25 cases, all passed
(0.12 s), but only the 19 direct Earn cases were rebuilt and count as
new evidence. Six previously built RPC cases were inadvertently
included by the broad expression; do not count them as fresh
qualification. Future direct-Earn-only filter: ^base[.]earn[.][^.]+$.
The new case covers leap-day boundary, exact threshold, zero values,
missing values and timestamps, future timestamps, invalid dates,
pre-epoch date and maximum reference time. Independent Python datetime
check confirmed fixture epoch and pre-epoch interval. Existing UTC
decoder and queued date projection cases passed. Pinned formatter/layout,
lexical graph, affected compiler scan and diff checks PASS.
Standalone installed case registered but not executed. No fresh
sanitizer, full SDK regression, non-Linux, complete manual authority
audit or live freshness claim. No hosted CI.
