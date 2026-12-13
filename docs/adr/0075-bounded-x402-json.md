# ADR-0075: Shared bounded JSON parser and x402 wire projection

- Date: 2026-12-13
- Status: Bounded development increment verified; production qualification open.
- Authority: efea260e0e1412bf476f5b90ec66551ec159e6af.
- Scope: P07 incremental V3; move a reusable implementation and add a bounded wire adapter.

## Decision

Use the existing Boost.JSON 1.83.0 candidate and strict SAX tree implementation rather than a second JSON parser or fabricated RPC envelope. Move its parser, node ownership, duplicate-key checks and field lookup to `onchain.encoding.json` / Json. Preserve the RpcCodec public interface and failure enum through an exhaustive typed mapping; preserve numeric tokens, parsing bounds, and the existing RPC serializer and projections. Static assertions keep old public bounds equal to shared bounds. Shared parse allows smaller depth/node budgets but rejects attempts to increase them. The tree is passive owned data, not an approval artifact.

Add `onchain.payment.x402.json` / X402Json depending on Json and X402, not RpcCodec or any network transport. For this increment both JSON components are under the existing explicit experimental RPC provider selection and export group. This is a build-profile grouping, not a domain dependency on RPC. Provider-neutral X402 is still default and has only Core as dependency. No new provider version, system installation or network behavior. Future independent JSON-profile selection can be qualified separately.

Pin x402 to [5a7491165101cfeb52125fed3e7dd364978ed236](https://github.com/x402-foundation/x402/blob/5a7491165101cfeb52125fed3e7dd364978ed236/specs/x402-specification-v2.md), section 5.1. Decode complete JSON only, at most 16 KiB, 8 nested containers and 128 value nodes. Require one accepts entry; reject empty or multiple alternatives rather than silently select. Reject all unknown fields and nonempty extensions. Allow required resource URL and optional description/mimeType, and optional top-level error as strings; these display-only values are not returned or used for authorization. Other valid upstream discovery metadata (serviceName, tags, iconUrl) is deliberately unsupported in this narrow profile. Require extra.name/version and optional method/flow of exact string type. Parse version and timeout from exact unsigned integer numeric tokens (not floats, exponent spelling, strings, negative or out-of-range tokens); amount remains an exact string passed to X402. Delegate domain/amount/address/chain/timeout/resource policy to the existing validator. No URL parser, base64 or HTTP header handling, signer, facilitator, settlement or implied approval.

## Verification

Clang 23 full RPC profile 104/104; GCC 16.2 neutral 68/68 and targeted combined RPC/X402Json 13/13; Clang ASan/UBSan targeted 13/13; standalone installed X402Json 3/3 and installed RPC/X402Json 13/13; architecture positive/negative and explicit provider prefix rejection PASS. See VERIFICATION.md. No full P07 acceptance.
