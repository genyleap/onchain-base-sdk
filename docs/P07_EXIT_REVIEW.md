# P07 — Payments and x402 development exit review

Date: 2026-12-13. Authority: efea260e0e1412bf476f5b90ec66551ec159e6af.
Reviewed revision: 60e823fa279201a2d40c9d10eb7dae2fe5a1add8.

Decision: accept the bounded P07 functional development package under the
owner-approved development/security split. This is not full x402 conformance,
a production payment client or release qualification.

| Original criterion | Observed evidence |
|---|---|
| Exact token payments | ADR-0073, d2c0b91: canonical UInt256 raw decimal range and overflow, GCC neutral 64/64. ADR-0098, 60e823f: actual isolated fixed-vector EVM execution, exact balance changes, consumed nonce, replay and independently expired unused authorization rejected. |
| x402 protocol validation | ADR-0074 through ADR-0080: pinned V2 exact EIP-3009 requirement, bounded JSON/Base64 and HTTP headers; independent caller policy, local authenticated TLS, wrong domain/chain/resource/asset/amount and malformed message rejection. ADR-0087 through ADR-0091: passive settlement report and typed payload match against verified record; real provider integration. |
| Explicit approval | ADR-0081 through ADR-0086: immutable preparation, EIP-712 digest, explicit decision and independent evidence, stale/changed policy and nonce rejection, real EOA recovery. ADR-0097: independent EVM hash/recovery. ADR-0098: installed SDK preflight before successful local fixture execution. |
| Test-chain integration | ADR-0092 through ADR-0096: exact receipt/log projection, identity, canonical classification and actual loopback TLS integration. ADR-0097 and ADR-0098: pinned network-disabled Anvil with isolated chain ID 84532, actual mined success and replay receipts matched/reverted by installed SDK; no public chain writes. |

## Scope and limits

The supported development slice is passive Base EOA x402 V2 exact EIP-3009
validation and independent historical reconciliation, with actual isolated
fixed-vector test execution. The application owns authorization, origin and
evidence authentication, nonce/session persistence, signer and submission.
The fixed-vector test contract is not a general ERC-3009 token. No public
facilitator interoperability, full scheme/extension coverage, smart-account
signature support, automatic submission, public token deployment, resource
delivery, independent Base consensus/finality or retry safety is established.

## Verification and independent gates

Reviewed 60e823fa279201a2d40c9d10eb7dae2fe5a1add8. Owner-approved development/security split and original P07 criteria remain unchanged. Production source, root CMake, architecture graph and package config are unchanged since combined 4ccd34a qualification; the intervening changes are test-only and documentation. V0 documentation/state transition with existing V3 functional evidence and fresh installed regressions; not a V4 release or fresh all-profile build. cmake --build build/p07-x402-evm-consumer --target onchain_x402_settlement_evm_consumer onchain_x402_verification_crypto_consumer --parallel 1 PASS; ctest --test-dir build/p07-x402-evm-consumer -R '^installed\.payment\.x402\.' --output-on-failure --no-tests=error PASS 5/5; ctest --test-dir build/p07-settlement-https-crypto-consumer --output-on-failure --no-tests=error PASS 3/3, session 15d58dfb-7a19-444c-910d-5a74d0d0d5d1 exit 0. Existing combined Clang 23 RPC+HTTPS+crypto 170/170 and actual/negative graph results apply to unchanged production inputs (ADR-0096); stateful installed consumer-only ASan/UBSan 1/1, not full SDK instrumentation (ADR-0098). No new toolchain/platform qualification or independent production audit.

Full SDK-instrumented stateful test, full updated GCC/optional/platform matrix,
leak-enabled/TSan, independent trusted-key provider provenance, production
token/facilitator behavior, formatter and full engineering/SYN-013 audit remain
open; carry to P10/P11 without waiver. No release authorized. P07 counts 1/1;
overall development acceptance-package coverage 8/12 (66.7%). P08 eligible.

Evidence: [VERIFICATION.md](VERIFICATION.md), [ROADMAP.md](ROADMAP.md),
[ADR-0073 through ADR-0098](adr/).
