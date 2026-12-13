# ADR-0080: Local authenticated x402 HTTPS projection qualification

- Date: 2026-12-13
- Status: Bounded development integration verified; production qualification open.
- Authority: efea260e0e1412bf476f5b90ec66551ec159e6af.
- Scope: V3 integration tests and installed consumer; no public production API change.

## Decision

Exercise the existing Http, Https and X402Http components together over an actual loopback TCP/TLS exchange using the existing ephemeral test-only TLS identity and fixture. The shared test-only header retains the pinned x402 HTTP example (5a7491165101cfeb52125fed3e7dd364978ed236); the test constructs an independent caller policy with expected Base Sepolia chain, asset, recipient, amount ceiling, timeout and domain. Both the raw-header and TLS integration tests use the same canonical fixture without duplicating the encoded payload.

The numeric route and opt-in localhost system resolution must return a single owning 402 response, and the x402 decoder must return the expected requirement after the TLS adapter and fixture have been destroyed. Mixed-case duplicate header occurrences, missing header even with a challenge body, unexpected status, lower independent amount ceiling and wrong TLS hostname are negative cases. Wrong identity must fail before sending the request; no Payment-Signature field is sent. All traffic remains local. The example resource URL is passive fixture data; the loopback test does not establish production origin/resource binding, deployed token identity, approval, signature, facilitator behavior or settlement.

The combined optional profile and installed consumer test the same public components with explicit existing provider prefixes. Do not introduce a network dependency in X402Http or another public abstraction. Preserve the earlier RPC/HTTPS regression tests and exercise the shared engine under ASan/UBSan where supported.

## Verification

See VERIFICATION.md for actual observed outcomes. Do not count this passive integration as acceptance of P07 or a payment test-chain exercise.
