# ADR-0090: Typed passive payload matching

- Date: 2026-12-13
- Status: Bounded development integration verified; production qualification open.
- Authority: efea260e0e1412bf476f5b90ec66551ec159e6af.
- Scope: V3 additive optional component.

## Decision

Add X402Payload as a composition boundary above X402Json and X402Verification. Keep raw JSON parsing and current approval policy at their existing owners. Require the immutable VerifiedAuthorization record plus independent current observation and policy; reject invalid current approval before parsing. Derive the exact comparison values from the approved capture and its canonical signature, using a private temporary hex comparison representation. Preserve layered errors, no returned payload, signer, network or payment. Caller authenticates evidence and clock, and the check is not a replay or settlement guarantee. Preserve the existing JSON-only and provider-neutral verification components.

## Verification

V3 additive opt-in X402Payload component at base d4c1eec73e4f7530b5425b67dd548bfd21264a22. Separate composition module preserves X402Json and X402Verification dependency directions. Recheck current approval using its existing owner before parsing; derive exact expected requirement and authorization fields from the immutable verified record, not independent caller-supplied signature text. Private temporary signature comparison representation only; no returned payload or signature, signing or request submission. Synthetic provider fixture (not cryptographic integration) exercises matching, changed parity, changed amount, changed block, stale observation and changed policy. Clang 23 RPC configure/build and full CTest PASS 133/133; actual and negative graph with --profile rpc PASS; install to build/p02-rpc-prefix and independent tests/consumer/x402-payload configure in build/p07-typed-payload-consumer, Ninja Debug /usr/bin/clang++-23, explicit installed prefix and OnchainBaseSdk_BOOST_JSON_PREFIX=/usr; build --parallel 1 and CTest PASS 2/2, session 72cf1d3f-cc5e-483a-a463-8458a84646d3 exit 0. Clang 23 ASan/UBSan configure build/p03-rpc-sanitizer, build target onchain_x402_payload_tests --parallel 1, ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^payment\.x402\.payload\.' --output-on-failure --no-tests=error PASS 2/2, session 4c685e6d-9443-4820-821c-60660c999a3e exit 0. Lexical graph, pinned knowledge contract and diff check PASS. No GCC, concrete-provider payload integration, full optional suite, full authority audit, formatter, leak-enabled/TSan or non-Linux qualification. No live payment or settlement.
