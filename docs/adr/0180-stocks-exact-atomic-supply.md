# ADR-0180: Exact normalized-to-atomic Stocks supply conversion

- Date: 2026-12-14
- Base: 3daf986
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Clang 23 affected build and targeted tests PASS 2/2; lexical and affected scanner checks PASS, full regression and installed consumer not requalified.

## Decision

The existing TotalSupply observation (ADR-0125) preserves a normalized
JSON numeric lexeme, including exponents, without binary floating-point
conversion. Add the separate, passive toAtomicSupply function in the owning
Stocks module so consumers can compare independently acquired atomic
ERC-20 supply values without rounding or changing the existing DTO.

Revalidate the Base mainnet token policy and nonnegative JSON number grammar.
Limit the lexeme to 512 bytes. Accumulate the decimal significand, fractional
digit count and bounded signed exponent. Scale by the independently supplied
uint8 token decimals. Exponents saturate at magnitude 1024: given the input
and precision bounds, any nonzero significand beyond that range either
overflows uint256 or has a fractional atomic unit. Zero stays exact even
with a large valid exponent. Remove leading zeros and discard trailing
digits only if all discarded digits are zero. Bound positive zero-padding
before allocating, then reuse core::UInt256::fromDecimal for the exact
256-bit limit. Distinguish policy, syntax, size, fractional-unit and
overflow failures. No floating point, implicit rounding or multiplier
application. No additional dependency or existing DTO layout change.

The caller independently establishes decimals, deployment identity and
response association. This is a numeric conversion, not an onchain
observation, proof of synchronous service values, or economic assurance.
No wallet, signing, transaction, network dispatch or financial action.

## Verification

The new atomic-supply case exercises exact high-precision values, exponents,
zero, 255 decimals, the maximum uint256 and overflow, invalid numeric
grammar and policy, and rejection of sub-atomic values. Register the
case in the existing installed Stocks consumer as well as the SDK test
suite. Record actual affected build and test evidence before qualification.
No broad regression or prior live test repetition required for this increment;
the full P08, platform and independent security gates remain open.
