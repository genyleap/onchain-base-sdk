# ADR-0073: Canonical exact decimal raw-unit conversion

- Date: 2026-12-13
- Status: Bounded development increment verified; production qualification open.
- Authority: efea260e0e1412bf476f5b90ec66551ec159e6af.
- Scope: P07 first increment; V3 additive public module API.

## Decision

Keep unsigned integer representation and conversion in `onchain.core::UInt256` rather than duplicate arithmetic in payment adapters. Add `fromDecimal` and `toDecimal` with a separate typed `DecimalError`. The spelling is canonical: ASCII digits only, one zero or no leading zero, maximum 78 digits and exact range 0 through 2^256 - 1. Reject signs, fractions, exponents, whitespace, embedded NUL and overflow. These are raw integer units, not a decimal-point/display-scale or token metadata policy.

Parsing performs bounded multiply-by-ten/add on the existing 32-byte big-endian representation and detects nonzero final carry before returning a value. Formatting uses bounded long division by ten on an owning copy; at most 78 output digits. Both loops are bounded by 32 bytes and 78 digits, with intermediates at most 2559. Parsing allocates nothing; formatting returns an owning string and may allocate. No change to object layout, existing APIs, import graph or dependencies.

Payment and protocol layers will independently validate asset, chain, recipient, exact amount, version and caller authorization. No signer, network request, transaction submission, implicit token precision or x402 conformance claim is introduced by this increment. No production release gate is waived.

## Verification

GCC 16.2 neutral SDK 64/64, standalone installed core consumer 1/1, Clang 23 instrumented Core 5/5, lexical/actual/negative architecture and pinned knowledge contract PASS. See VERIFICATION.md for exact commands and limitations. Formatter blocked by server policy; leak detection disabled. No whole-phase acceptance.
