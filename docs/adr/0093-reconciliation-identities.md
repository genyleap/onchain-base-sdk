# ADR-0093: Preserve settlement reconciliation identities

- Date: 2026-12-13
- Status: Bounded development contract verified; production qualification open.
- Authority: efea260e0e1412bf476f5b90ec66551ec159e6af.
- Scope: V3 pre-release X402Settlement result refinement.

## Decision

Extend the existing passive Result aggregate with chain ID, optional reported transaction and optional observed block identity. Keep absent fields absent and retain fork identity rather than discarding it on a noncanonical classification. Keep the existing three independent statuses; no inferred settlement, retry or resource delivery. The caller still retains the historical verified intent for application correlation. The aggregate layout and structured-binding arity change, so consumers must rebuild against the current interface. Add direct regression coverage for the observation count boundary, duplicate selected-token events and invalid unrelated-token event identities. No new dependency.

## Next receipt decoder boundary

The existing BaseReceiptRpc fee projection requires type-2 fees, which are not required for a settlement evidence observation. Reuse the shared bounded JSON parser and event identities, but do not infer block time from a receipt or reuse fee-specific assumptions. Require independent correlated receipt and block observations, validate selected-token event topics and canonical ABI fields before projecting typed events. Missing/null receipt remains unobserved; completeness and chain authenticity remain caller responsibilities. No decoder implementation in this increment.

## Verification

V3 public result refinement at base 562430018af797e8a7a2c2bc432c8c028b2d8a7a. Retain owning chain ID, optional reported transaction and optional observed block identity in all successful reconciliation results, including missing receipts, reverted receipts and noncanonical blocks. Original three status members remain in order. This changes the pre-release aggregate layout and structured-binding arity; rebuild consumers. The event budget accepts 128 and rejects 129 observations, rejects duplicate selected-token Transfer and AuthorizationUsed observations, and rejects invalid transaction/block identities and zero emitters even on unrelated-token observations. Initial normal and sanitizer builds failed in the new test because Event contains non-default-constructible Hash256 and Address values; corrected the test fixture to initialize a bounded vector from an existing valid event, without changing production value types (sessions 554ce651-2f25-4642-9226-9ef772c8514a and 29330472-1eeb-48ee-9bfe-5eb09cce7203 exit 1). Clang 23 RPC full build and CTest PASS 137/137, actual and negative architecture with --profile rpc PASS, install to build/p02-rpc-prefix and independent existing tests/consumer/x402-settlement in build/p07-reconciliation-consumer build/CTest PASS 4/4; session 843c47c5-d453-4ec6-908a-353770008064 exit 0. Clang 23 sanitizer build/p03-rpc-sanitizer target onchain_x402_settlement_tests; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^payment\.x402\.settlement\.' --output-on-failure --no-tests=error PASS 4/4, session 5851d712-f539-48b6-909a-8344afb3ec28 exit 0. GCC, raw receipt/log decoding, live test-chain, full optional combinations, formatting, leak-enabled/TSan, non-Linux and full engineering-authority audit remain open. No transaction submission or independent consensus proof.
