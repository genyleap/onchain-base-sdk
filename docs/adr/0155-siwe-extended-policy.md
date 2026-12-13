# ADR-0155: Explicit extended SIWE policy throughout the identity flow

- Date: 2026-12-13
- Base: c7f5320
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Implemented; consolidated Clang SIWE/Verify 34/34 and module architecture pass. Independent production qualification remains open.

## Decision

Expand the supported ERC-4361 grammar (https://eips.ethereum.org/EIPS/eip-4361) by adding an explicit ExtendedPolicy with independently expected optional statement, not-before, request ID and ordered resource references. Preserve the existing Policy, Message, VerifiedMessage and Store request layouts and legacy restricted behavior. Require mandatory expiration, Base or Base Sepolia, exact existing origin/URI/nonce/account/chain policy, canonical UTC seconds and 4096-byte input bound. Statement is at most 512 ASCII bytes using the ERC-4361 statement character profile; request ID is a nonempty bounded ASCII pchar subset without percent encoding, up to 128 bytes. At most 16 distinct resource URIs, each at most 2048 bytes and restricted to HTTPS lowercase DNS/simple path; exact ordered matches, no retrieval. Bound aggregate suffix size before appending. The not-before instant must be at or after issue and strictly before expiration; current time must not precede it. Missing, unexpected, reordered and malformed fields fail closed. No implicit widening of legacy acceptance, full RFC 3986/RFC 3339 conformance, arbitrary resource schemes or smart-contract wallet signature support.

The extended validator removes only the exact independently specified optional fields for reuse of the existing base validation, then returns the entire original input as owned message bytes. The shared ERC-55/ERC-191 implementation hashes those full bytes; no signature over a reduced or normalized message. The explicit extended account and challenge paths revalidate the full current policy and pass the exact original text/digest to the existing application-owned atomic store. Its authoritative commit-time check must not precede checkedAt (which is already at or after not-before). No automatic retry, resource access, session issuance, credential generation, production mutation or third-party dependency.

## Verification

V3 additive public contracts and private implementation sharing. Test the extended message fields, ordered resources, invalid policy, time and legacy rejection; verify the scripted provider receives the entire original preimage and is not called on a mismatch. Verify the composed account check and consume reject changed expected fields and invalid account evidence before store invocation, accept the exact issued record and preserve replay rejection. Historical synthetic signature/provider fixtures are not independent real signatures for the extended message. Consolidated SIWE/Verify verification at delivery boundary; actual evidence in VERIFICATION.md. Full standard interoperability, live relying party, independent extended signature and production session integration remain separate gates.
