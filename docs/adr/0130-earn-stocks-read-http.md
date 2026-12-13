# ADR-0130: Abstract Earn and Stocks HTTP read bridge

- Date: 2026-12-13
- Status: Implemented; concrete transport and live service qualification remain separate.
- Base: a5027f174ff14d43a9c69be2e71fce7879471d4f.

## Decision

Introduce optional onchain.base.read_http / OnchainBaseSdk::ReadHttp, depending on the existing Earn, Stocks and abstract Http owners. Keep the passive decoder and request plan owners unchanged. The bridge accepts only a typed owning read plan, explicit caller-declared configured origin, operation controls and owning nonthrowing completion. Require an exact match to the plan origin before submission. The origin declaration is not evidence of actual adapter configuration or authentication; a conforming adapter must authenticate the declared origin and associate the reply independently.

Create an owning origin-form GET with Accept application/json, no body, no credentials and a reply limit capped to the existing service decoder bound. Retain cancellation and deadline controls. Reject invalid start conditions before acceptance; forward adapter rejection without invoking completion. On acceptance, the adapter owns the request and callback; the callback owns the plan and typed completion, including for inline delivery. The caller keeps the adapter and externally captured callback state alive. The bridge relies on the documented exactly-once transport contract and does not add automatic dispatch, retry, redirect, pagination, logging or financial effects.

For HTTP 200 require exactly one Content-Type field with application/json, case-insensitive ASCII comparison, optional UTF-8 charset (quoted or unquoted) and boundary whitespace. Other media types or parameters fail the restricted profile. Non-200 responses go to the existing service decoder without demanding a JSON media type. Preserve transport failure and delivery evidence separately from service decoder failure and final HTTP status. Map decoder exceptions to a typed local DecodeUnavailable terminal error. No claim of service provenance, freshness or execution. No new external dependency.

## Verification scope

Local scripted adapter tests cover deferred and inline ownership, exact GET target and header, response limit, origin mismatch, invalid controls, adapter rejection, transport delivery evidence, service failure with final status and media-type validation. No real networking, service credentials, TLS authentication, document retrieval or financial action. See VERIFICATION.md for executed evidence.

Executed: Clang 23 RPC+Keccak 210/210, actual architecture, installation and standalone ReadHttp consumer 3/3 (session 8ce779a3-893a-41f6-811a-6803e6d5510a exit 0); targeted ASan/UBSan 3/3 (session e64c6e53-f3ed-4e94-8a0f-35f0d74bc7c1 exit 0; leak detection disabled). Lexical architecture, source layout and diff checks PASS.
