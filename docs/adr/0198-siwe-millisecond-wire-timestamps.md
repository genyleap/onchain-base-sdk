# ADR-0198: Accept bounded millisecond SIWE wire timestamps

- Date: 2026-12-14
- Scope: SIWE validation, Verify request compatibility, existing whole-second downstream contracts.
- Authority: project-pinned ai-for-modern-cpp efea260e0e1412bf476f5b90ec66551ec159e6af, including SAFE-003, SAFE-004, SAFE-013, API-002 and SYN-013.
- Base: ee49bcc.

## Context and decision

ERC-4361 specifies RFC 3339 date-time values. The Base Verify reference demo
uses Date.toISOString() for issue and expiration times, producing UTC timestamps
with three fractional digits. The existing SDK only accepted UTC seconds.

References:
- https://eips.ethereum.org/EIPS/eip-4361
- https://github.com/base/base-verify-demo/blob/70053381a43b63b0c377618ba1a2818b355f9351/docs/integration.md

Accept the original YYYY-MM-DDTHH:MM:SSZ form and exactly
YYYY-MM-DDTHH:MM:SS.sssZ. The bounded 1970–9999 calendar, valid date,
no leap seconds, UTC Z, independently expected origin/account/nonce/chain,
mandatory expiration, ordered optional fields, and exact Verify resource
policy remain unchanged. Do not claim unrestricted RFC 3339 syntax.
No new external library, language runtime, clock source, network operation,
signature generation or persistence migration.

Parse to std::chrono::sys_time<std::chrono::milliseconds> using a validated
calendar and bounded digit fields. Convert the day to milliseconds before
adding smaller durations; require enough representation digits for the entire
calendar at compile time. Evaluate positive exact wire lifetime and maximum
lifetime before accepting any projected interval. Never convert an arbitrary
caller-provided whole-second clock to milliseconds (it may be an extreme
representable value). Instead project the bounded issue time upward and
expiration downward to the existing sys_seconds contract. Reject empty
projected intervals, a clock before the projected start, or a clock at/after
the projected expiration. This can conservatively shorten the usable window
by less than one second at each boundary; it never widens it. Not-before
ordering is checked on exact parsed instants, and activation is rounded up
for comparison with the trusted whole-second clock.

The returned Message retains the original signed bytes, including decimal
digits, resources and statement. Public member types, layout, function
signatures, error enums and store/session interfaces are unchanged.
Whole-second callers retain their previous exact behavior. Any backend using
these values receives the conservative effective bounds, not the exact
fractional instants; the original text is the source for signed wire values.
This is local validation compatibility, not authenticated Base Verify service
qualification or a replacement for signature validation and atomic replay
consumption.

## Qualification

See the corresponding entry in VERIFICATION.md for exact executed commands,
results, compiler and scope limitations. Independent authenticated service,
non-Linux platform and release security gates remain open.
