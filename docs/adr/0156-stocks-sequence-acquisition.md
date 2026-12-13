# ADR-0156: Bounded Stocks sequence acquisition through HTTP

- Date: 2026-12-13
- Base: f77a8ec
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Implemented; consolidated Clang Stocks and read bridges 32/32 and architecture pass. Live composed TLS and independent production qualification remain open.

## Decision

Compose the existing validated Stocks read plans, single-exchange HTTP bridge and typed catalog/action results into StocksSequenceSession. Two factories create initial catalog or corporate-action plans with a caller-selected 1–8 page budget. The HTTP origin declaration must match the fixed Coinbase origin; concrete HTTPS factories additionally require configured TLS identity api.coinbase.com:443. No generic external plan, callback injection of decoded DTOs, or mutable filter selection after creation. Each advance dispatches or consumes one page, not both. Carry one absolute deadline and cancellation token through the session. The underlying validated plan owns filter strings and percent-encodes the opaque continuation using nextPage; every reply passes the existing decoder, media and size constraints. Cross-page checks reject repeated nonempty cursors, repeated contract addresses for catalog or action UUIDs for history, including when the last page reaches the budget. Stop on absent/empty continuation or the explicit budget; preserve optional continuation and ordered owned results. No partial result after failure. No network or decoding while constructing, no retries, redirects, financial actions, market completeness or consistent-time guarantee. Shared pending ownership permits safe callback completion after session destruction; the caller serializes callbacks/advances and drains accepted I/O. The caller selects trusted origin/configuration and controls polling. No new dependencies or module edges. Existing passive raw sequence decoders and single-page APIs unchanged.

## Verification

V3 additive ReadHttp/ReadHttps API. Scripted scenarios cover exact initial/next request targets, policy ownership, bounded completion, terminal missing/empty/nonempty cursor, duplicate record and cursor, HTTP status, cancellation/deadline after reply, no extra dispatch, invalid factories, destruction/drain and inline completion. HTTPS factory tests verify configuration binding without sending a request. Consolidated Stocks and read bridge qualification only; live multi-page composed HTTPS session remains independently unqualified. Actual evidence in VERIFICATION.md.
