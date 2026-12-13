# ADR-0116: Verify challenge consumption boundary

- Date: 2026-12-13
- Status: Implemented; durable application-store qualification for Verify remains open.
- Base: a9c18b9ce25f82af0dac6c916d5f60df576430d6.
- Authority: efea260e0e1412bf476f5b90ec66551ec159e6af.

## Decision

Add consumeRequest to the optional Verify component. Reuse the existing SIWE challenge Scope, Request, Store, Outcome and Error contract without changing the SIWE API. Check nonzero authenticated scope, revalidate the entire originally signed message against the current backend policy and time, and forward the exact message, digest, identity fields, nonce and lifetime to the application-owned atomic compare-and-consume boundary. Treat only a reported confirmed commit as success. Preserve distinct policy, missing/mismatch, expiry, duplicate, unavailable and indeterminate outcomes; unknown store outcomes fail closed. No automatic retry. Use a common relying-party nonce uniqueness namespace across SIWE and Verify; do not substitute a prefix or digest-only comparison for exact signed bytes.

This is challenge consumption, not consumption of a service-issued verification token. It does not authorize or construct a network request. Caller must independently establish provider trust, EOA eligibility, authenticated scope, current policy and durable atomic store behavior. The existing VerifiedRequest retains the passive message/signature projection; serialization, secret handling and authenticated dispatch remain independent work. No new external dependency, signing or network I/O.

## Verification scope

The test double checks every forwarded field, stale and changed policy rejection before store access, invalid scope, mismatched authenticated scope, all store failure outcomes including an unknown outcome, successful consumption and repeat rejection. It is deliberately synchronous, not a durability or concurrency fixture. Positive real-crypto Verify qualification from ADR-0115, durable Verify-store qualification, authenticated service access and comprehensive manual authority audit remain open.

Executed: Clang 23 RPC+Keccak 182/182, installed consumer 8/8, targeted ASan/UBSan 8/8, actual and lexical architecture and pinned source layout PASS. Sessions 082ea8f8-6fa6-4838-8914-7e1e9ef6f934 and 8a8ddcfe-4e4c-47d3-88be-2a5cc4827dbf exited zero; leak detection disabled.
