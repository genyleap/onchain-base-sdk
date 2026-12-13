# ADR-0074: Passive x402 V2 exact EVM requirements

- Date: 2026-12-13
- Status: Bounded development increment verified; full protocol and production qualification open.
- Authority: efea260e0e1412bf476f5b90ec66551ec159e6af.
- Verification level: V3, additive default installed module and component.

## Reference and decision

Pin the upstream x402 specification to revision
[5a7491165101cfeb52125fed3e7dd364978ed236](https://github.com/x402-foundation/x402/tree/5a7491165101cfeb52125fed3e7dd364978ed236).
Relevant core [specification sections 5.1 and 6.1](https://github.com/x402-foundation/x402/blob/5a7491165101cfeb52125fed3e7dd364978ed236/specs/x402-specification-v2.md)
and [exact EVM EIP-3009 profile](https://github.com/x402-foundation/x402/blob/5a7491165101cfeb52125fed3e7dd364978ed236/specs/schemes/exact/scheme_exact_evm.md)
were consulted at this revision. The example resource, asset, recipient, amount
and domain values drive an offline fixture; they are not live configuration.

Create `onchain.payment.x402` with one inward dependency on Core. Reuse
Address::fromHex and UInt256::fromDecimal, with numeric comparison of the
fixed-width big-endian bytes. No new dependency, provider, or network action.
CAIP-2 identifiers are explicitly limited to Base Mainnet/Sepolia. Only version
2, exact, EIP-3009 and authorization flow are accepted. Missing method/flow
resolve to the pinned default; present empty or unsupported values fail closed.

The projected input and independent caller policy are borrowed synchronously.
Reject invalid policy before comparing an option, including zero addresses,
amount ceiling or timeout. Require exact chain, asset, recipient, resource and
domain identity, positive canonical amount not exceeding the caller ceiling,
and positive timeout not exceeding its explicit uint32 ceiling. Text limits
are local profile restrictions, not general protocol requirements: resource
2048 printable non-whitespace ASCII bytes, domain fields 128 printable ASCII
bytes. Resource comparison is byte-exact and does not perform URL validation,
normalization, routing or origin authentication. Returned strings are owned;
the result is mutable passive data, not an invariant-bearing approval token.

## Boundaries and remaining work

This is a projected-field validator, not a parser of PaymentRequired JSON,
accepts arrays, extensions or HTTP headers. Input projection must independently
check schema, duplicate/unknown fields and extensions without silently
discarding semantics. Typed integer fields do not establish wire numeric type
or range validation. Trusted token domain/capability and chain evidence are
not inferred from a merchant response. No signature, authorization payload,
nonce, payment dispatch, balance verification, facilitator or settlement.
Permit2, ERC-7710, other networks/schemes/flows and non-ASCII domain strings
are outside this bounded profile. Full x402 conformance and P07 exit remain
unverified.

## Verification

GCC 16.2 neutral full suite 68/68; new installed consumer 4/4; Clang 23
ASan/UBSan targeted X402 4/4 (leaks disabled). Lexical/actual/negative graph
checks PASS. Exact commands and remaining gates are in VERIFICATION.md.
