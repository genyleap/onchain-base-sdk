# ADR-0113: Bounded Base Verify response contract

- Date: 2026-12-13
- Status: Implemented; authenticated request construction, access and service qualification remain open.
- Base: 96b6ddb506fd8bad30ac70bb824ac06454134552.
- Authority: efea260e0e1412bf476f5b90ec66551ec159e6af.

## Reference and decision

Base Verify is distinct from Coinbase's EAS Verifications product. Official Base announcement: https://www.base.org/blog/base-verify. Reference documents fetched from base/base-verify-demo master: docs/api.md blob 47e24f2a709f27fdb848f31e86416caae267fdbb and docs/core-concepts.md blob d3072db22a41550a6f7986b66c223fe3ca1bba70. The documented backend-only POST /v1/base_verify_token at verify.base.dev requires a bearer secret, signed SIWE message, and backend validation of expected trait requirements. The response describes token, action and wallet on HTTP 200; documented negative cases are 404 verification_not_found, 400 verification_traits_not_satisfied, and 401 unauthorized. Service access is not established. Existing restricted SIWE parser rejects resources; do not reuse it as a complete Verify request validator.

Add optional onchain.identity.verify / OnchainBaseSdk::Verify in the existing RPC/JSON profile. Reuse bounded JSON and Core, with no new external dependency or transport. Decode only the documented response subset; require exact wallet and action against caller-selected policy, exact types/fields and bounded nonempty opaque printable ASCII token. Use a local 16 KiB body, 128-byte lowercase ASCII action and 4096-byte token cap. Exact negative response projections are separate from a token report. Unknown status or schema is a failure; the documented empty details array is supported, nonempty details are rejected. These are conservative SDK-local restrictions, not assertions of service-wide schema constraints.

A token report is untrusted parsed data, not authorization, evidence of uniqueness, token authenticity, or permission to grant rewards. Caller owns authenticated backend transport, exact signed SIWE resource and trait policy, expected action and wallet, and atomic consumption of verification tokens. No credentials, request construction, logging, redirects, retries, provider account querying, or network dispatch are added. Do not accept frontend-supplied responses as trusted backend responses. Do not store token text in diagnostics. Live service access and complete resource-aware SIWE validation are separate gates. Complete manual authority audit remains open.

## Verification

Clang 23 RPC+Keccak full build, CTest 178/178, actual architecture check and install passed, session 4ee16733-8ae9-450c-a7f0-14c627f60c18 exit 0. Tests cover documented reports, wallet/action mismatch, malformed and duplicate fields, mismatched HTTP status and body limit. All data are synthetic; no live service called.

Installed consumer 4/4 and targeted ASan/UBSan 4/4 PASS, session 4b9fb40d-34aa-42f4-b8c1-cc9fc17e5f1d exit 0; leak detection disabled. Pinned formatter/layout and lexical architecture checks passed.
