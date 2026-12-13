# ADR-0117: Verify passive backend request preparation

- Date: 2026-12-13
- Status: Implemented; authenticated transport and live service qualification remain open.
- Base: 6b8b7ea7d81979b6447a888aa8a3b6403107d222.
- Authority: efea260e0e1412bf476f5b90ec66551ec159e6af.

## Decision

Add a move-only owning PreparedRequest to the existing Verify owner. Construct the two-field JSON projection (signature and exact original message) before invoking the existing current-policy challenge consumption boundary. Release the payload only after a reported confirmed commit. No credential field, header, URL selection, transport, automatic retry or token consumption. Serialization uses the conventional 65-byte EOA hex representation with final byte 27 or 28; live acceptance of this encoding remains unverified. JSON escaping preserves exact signed bytes on decoding. The request body is sensitive and must not be logged.

Correlate a caller-associated response using the wallet and action owned by the prepared object, rather than extracting policy from response data. The documented service response does not echo provider, nonce or digest. This is not independent request/response binding or authentication; the backend must establish authenticated transport, correct association, EOA eligibility and valid dispatch timing. Move-only ownership does not prevent callers copying borrowed body bytes or dispatching them more than once. Do not retry on an uncertain challenge commit. Serialization precedes store access to avoid allocation failure during payload construction after consumption. No new external dependencies or changes to the existing SIWE owner.

## Verification scope

Round-trip the JSON with the existing strict parser and compare the full original text and signature representation. Exercise confirmed consumption, no payload on indeterminate outcome, policy mismatch before store access, replay rejection, and response wallet/action mismatch. Use synthetic provider and store doubles only; no live network or secret is used. The store's production durability, real resource-bearing signature fixture, independent service schema/encoding acceptance, token consumption, full platform and manual authority audit remain open.

Executed: Clang 23 RPC+Keccak 183/183, installed consumer 9/9, targeted ASan/UBSan 9/9, actual and lexical architecture and pinned source layout PASS. Sessions 7ee89534-7676-4c93-8e6c-bfef6c9e36a8 and 09766137-2469-45de-b2b2-86e0c2fb5568 exited zero; leak detection disabled.
