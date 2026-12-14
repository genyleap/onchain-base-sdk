# ADR-0163: Restricted Base Verify Onchain request preparation

- Date: 2026-12-14
- Base: 01bad32
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Implemented; targeted Verify server regression passed 13/13. Independent cryptographic and service qualification remains open.

## Reference and scope

Official reference https://docs.base.org/sdks/base-verify/verify-users-onchain (read 2026-12-14) describes a separate testnet-only POST /v1/onchain_verifications, a mandatory statement, a consumer contract identified by an eip155 resource, and a short-lived EIP-712 service attestation response. It does not require an API key; the user signature is the credential. This is distinct from Social Verify and its token store.

Implement a restricted, explicit EOA request profile. Require Base Sepolia chain 84532, independently selected nonzero wallet and consumer, exact required service statement, exactly one final eip155:84532 resource with the canonical lowercase consumer address, existing SIWE origin/URI/nonce/time checks, and explicit signed expiration. The example in the public guide does not require an expiration field; the SDK intentionally requires it for bounded replay control. No ERC-1271/6492, arbitrary URI resources, optional fields, mainnet, or claim execution. Do not silently widen the existing general SIWE HTTPS resource profile.

## Decision

Add OnchainRequestPolicy, validateOnchainRequest, PreparedOnchainRequest and prepareOnchainRequest to existing Verify module. The validator preserves the original complete message. Reuse the existing ERC-55/191 recovery implementation and atomic challenge consumption mapping, retaining Social Verify behavior and public layouts. Preparation checks exact signed bytes, current account observation, and the independently authenticated scope, then constructs an owning JSON payload before one confirmed challenge consume. The store matches the full original text and digest using the common relying-party nonce namespace. Return the matched consumer and account observation snapshot alongside the payload. No payload on any failure or uncertain commit; no retry. No dispatch, signing, secret handling, identity hash claim, response signature verification, eligibility proof or external effect. Caller supplies trustworthy providers, scope, clock, contract selection, account evidence and durable storage. Returned public aggregate is passive, not a capability or authorization token. No new dependency or graph edge.

## Qualification boundaries

Targeted Verify regression and new onchain-preparation case exercise exact request validation, EOA provider invocation over the full ERC-191 preimage, policy/time/account rejection, invalid scope, ambiguous commit, exact JSON and replay. Scripted historical signature and account fixtures are not cryptographic evidence for the new resource-bearing request. No live credentialed or signed request, deployment trust, registry signer or policy-hash qualification. Existing passive response inspection is unchanged; separate read-only verification against independently selected registry and consumer policy remains future work. No hosted CI, release or production mutation.
