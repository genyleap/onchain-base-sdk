# ADR-0091: Real-provider typed payload qualification

- Date: 2026-12-13
- Status: Bounded development integration verified; production qualification open.
- Authority: efea260e0e1412bf476f5b90ec66551ec159e6af.
- Scope: V3 optional test integration.

## Decision

Share the existing expired synthetic public signature vector across verification and payload tests. Add an independent test-only combined RPC/Keccak/secp256k1 architecture profile. Validate exact typed payload against a record verified by the actual existing crypto providers; changed signature parity, nonce observation and stale observation must reject. Preserve provider-neutral production dependency direction and the independent crypto-only profile. No new signer, network or submission API.

## Subsequent settlement evidence boundary

A remote success claim or successful receipt alone does not establish the exact payment. An independent reconciliation design must bind the receipt transaction and block identity to the reported transaction, approved token, payer, recipient, exact amount and authorization nonce, require coherent evidence of the token's transfer and authorization consumption, and use existing finality classification rather than inferring finality from height or time. Treat absence, contradictory observations and noncanonical blocks explicitly. Do not claim resource delivery or retry safety. No implementation of this reconciliation is delivered here.

## Verification

V3 integration-only qualification at base 1646b603e5348afe1746ae48ff4cf1e22dc35238. Shared existing expired synthetic offline signature fixture with the verification regression; new combined RPC/Keccak/secp256k1 test exercises typed payload match, changed signature parity, changed nonce observation and stale observation. No production API or implementation change. Clang 23 RPC tree temporarily enabled existing Keccak and secp256k1 providers using explicit local prefixes; full build --parallel 1 and CTest PASS 142/142. Actual and negative architecture checks PASS with profiles rpc, keccak, secp256k1, x402_crypto and x402_payload_crypto. Install to build/p02-rpc-prefix and independent tests/consumer/x402-payload-crypto configure in build/p07-payload-crypto-consumer with Ninja, Debug, /usr/bin/clang++-23 and explicit Boost.JSON, Keccak and secp256k1 prefixes; build and CTest PASS 2/2. Restored prior provider-disabled build configuration, session 1b4f8542-4c8d-4115-9ca8-d6e4b6fb0e22 exit 0. Clang 23 sanitizer tree temporarily enabled both existing providers, built onchain_x402_payload_crypto_tests and onchain_x402_verification_crypto_tests; ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/p03-rpc-sanitizer -R '^payment\.x402\.(payload|verification)\.crypto\.' --output-on-failure --no-tests=error PASS 5/5. Restored prior provider-disabled configuration, session b27904a0-41e2-4971-806a-471b2bb2fc46 exit 0. Lexical graph, pinned knowledge contract and diff check PASS. GCC, full optional profiles, independent provider-internal instrumentation, formatter, full authority audit, leak-enabled/TSan and non-Linux qualification not run. No live chain, signing, submission or settlement.
