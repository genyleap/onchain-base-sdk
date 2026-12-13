# ADR-0148: Earn position net-value and expected-vault coverage

- Date: 2026-12-13
- Base: 488b97c
- Authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Implemented and locally verified; installed Clang and targeted ASan/UBSan pass. Independent GCC 16.2 Earn consumer passes; live wallet qualification remains open.

## Decision

Reviewed official Base Earn List Positions and Get Position (https://docs.base.org/sdks/base-earn/api-reference/list-positions and https://docs.base.org/sdks/base-earn/api-reference/get-position) on 2026-12-13. Net valuation is reported for Upshift, and its absence does not establish zero fees. Add independent decodePositionObservation and decodePositionsObservation projections, reusing existing validation and exact UInt256 subtraction. Preserve missing net as unknown, including distinction from an explicitly reported zero difference. Report unmatched independently expected vault IDs in policy order and retain response order and continuation. A missing row does not establish a zero balance, including on a terminal page. No total portfolio completeness, fee schedule, future proceeds, implicit traversal or financial action. Existing public layouts, success decoders and transport behavior unchanged. No new dependency.

## Verification

V3 additive API. Test exact gross-minus-net, absent/zero net, underflow rejection and maximum UInt256, partial/empty/all-observed policy coverage, order, ownership, continuation, duplicate policy/row and remote rejection. Run affected targets and verify installed/sanitizer profiles separately. See VERIFICATION.md for actual results.
