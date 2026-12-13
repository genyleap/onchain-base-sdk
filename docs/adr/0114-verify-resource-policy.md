# ADR-0114: Restricted Verify resource policy validation

- Date: 2026-12-13
- Status: Implemented; signature verification over the complete message and backend integration remain open.
- Base: e6c83e5c7488d0023553681e9844cb0297a497b9.
- Authority: efea260e0e1412bf476f5b90ec66551ec159e6af.

## Reference and decision

Reviewed official base/base-verify-demo documents at master: docs/security.md blob 7472e99df19554d216134c6479034e477ad12ce4, docs/integration.md blob 1d77de177de3e2f11ebfa61fb728d868f69081f7, docs/traits.md blob 556de719e3ab1b8371a13e097aca4684b80c0cab, and lib/trait-validator.ts blob 2f03871b3b83903ab811d458e3ef9d0dad243ac7. The documented request uses one provider, action and explicit trait URNs. Require the exact backend-owned resource set rather than permissive extraction or normalization.

Add validateRequest to the optional Verify module, reusing the existing restricted SIWE validator for the prefix. Accept only the final LF-delimited Resources section, one provider and one action, and exactly the independently configured traits, in any order. Reject missing, duplicate or additional resources and malformed or unsupported policies. Recognize X, Coinbase, Instagram and TikTok; the local catalog includes only the documented boolean and unsigned decimal integer traits with their allowed operations. String-valued traits and list operations are intentionally excluded. Limit to eight traits and 20 decimal digits; preserve original signed bytes, never silently rewrite the message. Reject the reserved action base_verify_token. No changes to general SIWE validation behavior.

The returned SIWE Message is a passive owning projection, not a VerifiedMessage, and is not an authenticated request. Caller must verify the complete original signed message (including Resources), establish account type, authenticate the backend policy and consume replay state before any network dispatch. No credential handling, signing, service request, authorization or reward grant is implemented. The existing SIWE subset rejects the statement and fractional timestamps used in the demo example; this remains a documented compatibility limitation, not full official demo compatibility. Further work should add explicit resource-aware signature and replay handling without weakening the default SIWE profile. No new external dependency; Verify adds an internal Siwe dependency.

## Verification

Test exact set correlation, order independence, missing/duplicate/extra resources, malformed policy, altered trait comparison, nonce mismatch, original bytes, empty trait policy and bounds. Existing SIWE behavior must remain unchanged. See VERIFICATION.md for executed evidence.

Executed: Clang 23 RPC+Keccak 180/180, installed consumer 6/6, targeted ASan/UBSan 6/6, actual and lexical architecture and pinned source layout PASS. Sessions 8607fb42-c819-42ac-959b-9110f71c3a6f and 38b15998-e12e-4c79-95c6-06bc167bb225 exited zero; leak detection disabled.
