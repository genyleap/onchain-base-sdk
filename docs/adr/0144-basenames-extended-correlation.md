# ADR-0144: Extended ASCII primary-name observation correlation

- Date: 2026-12-13
- Base: 58a56b1
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Implemented and locally verified; independent punctuation-bearing namehash vectors now pass. End-to-end live resolver qualification remains open.

## Decision

Expose an explicitly named `confirmPrimaryNameExtendedAscii` operation in the existing BasenamesResolverRpc owner. Share the private correlation implementation with the strict `confirmPrimaryName` operation, selecting only the existing ADR-0143 hash profile. Retain the original signature and all checks, record types, block and chain binding, exact target and calldata equality, absent-record handling, and matching forward account. The reverse candidate must already be canonical; do not normalize a returned record implicitly. Inputs are borrowed synchronously, and the result owns its name. No additional dependency, module edge, dispatch, registration, identity authentication, authorization or full ENSIP-15 claim.

## Verification

V3 additive public API. Run the existing mismatch matrix against both strict and extended canonical names, including invalid punctuation/case, strict rejection, ownership, missing and wrong record types and provider failure. Rebuild installed consumer and run the targeted sanitizer profile. The test-only hash stand-in does not establish independent cryptographic correctness of punctuation-bearing names; that oracle remains a separate open gate. Record actual outcomes in VERIFICATION.md.
