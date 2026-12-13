# ADR-0149: Owning Earn position observation read plans

- Date: 2026-12-13
- Base: 4b2f45c
- Authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Implemented and locally verified; installed Clang and targeted ASan/UBSan pass. Independent GCC 16.2 ReadHttp consumer passes; GCC HTTPS and live wallet qualification remain open.

## Decision

Expose PositionReadRequest and PositionReadResult as an opt-in owning wrapper for the two existing position routes. Reuse ReadRequest factories and owned policy, with narrowly scoped friendship in the owning module. Correlate through ADR-0148 decoders. Do not modify existing ReadResult alternatives, ReadRequest fields or route contracts. Add submit and submitDetailed overloads to ReadHttp and ReadHttps, sharing existing media checks, limits, origin binding, completion and diagnostic handling. No implicit dispatch, traversal, credentials, retries, financial effects or new dependency. Missing vaults remain page observations, not zero balances. Wallet targets remain sensitive. Local TLS tests simulate the service association and do not prove live service identity.

## Verification

V3 additive API. Test both routes, copied policy lifetime, request target, origin rejection before acceptance, exact net difference, missing-vault metadata, typed service rejection and terminal completion through scripted and local TLS adapters. Verify actual outcomes separately in VERIFICATION.md.
