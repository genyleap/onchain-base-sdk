# ADR-0139: Public Stocks metadata and prospectus compatibility

- Date: 2026-12-13.
- Base: b80e1ce5ce7377288680e14700fddc043678f0f1.
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af.
- Status: Implemented; executed evidence recorded separately.

## Evidence

Official documentation rechecked:
- https://docs.base.org/sdks/tokenized-stocks/api-reference/get-token-metadata
- https://docs.base.org/sdks/tokenized-stocks/api-reference/list-cached-prospectuses

The installed opt-in public fixture now exercises eleven independent scenarios,
including discovery/detail consistency with the first reported vault/token.
Initial expanded run: 9/11; cached prospectuses returned local SizeLimit
and metadata returned InvalidSchema, both with HTTP 200. Bounded diagnostic
GETs observed 498 ticker entries, 502 document occurrences and 130028 bytes
in the cache, plus multiline UTF-8 metadata description. A subsequent
diagnostic found three identical document occurrences within their respective
tickers (same URL, type and approval date). These are observations of the
service, not verified legal document contents or deployment identity.

## Decision

Retain the existing 256 KiB body, 4096 JSON node and per-ticker 32
document budgets; raise the local prospectus entry cap from 256 to
512. The shared JSON budget remains independently binding. Accept
nonempty JSON-validated UTF-8 metadata descriptions up to 4096 bytes,
including LF; reject other ASCII controls and DEL. This is untrusted
text, not sanitized display markup. Keep names, ticker, identity,
ISIN syntax, stable API links and path validation unchanged.

Within a ticker, coalesce identical projected document references
(same URL, document type and approval date), preserving first occurrence.
Reject conflicting metadata for the same URL and repeated ticker
entries. The pre-coalescence document count is still bounded.
Unknown fields remain unprojected. No document download, URL traversal,
economic inference, wallet data, transaction construction, signing,
or service credentials. No new dependency or public type layout change.

The discovery response provides a correlation seed for the subsequent
fixed-service request, not an independent deployment trust anchor.
No automatic pagination, retries, or redirect following. Default
SDK tests do not contact public services. Each live scenario is opt-in,
has at most two bounded GETs, and reports only aggregate/typed outcomes.
Local synthetic tests cover 512 accepted and 513 rejected entries,
multiline escaped Unicode, ASCII controls, length and identical versus
conflicting document references. See VERIFICATION.md for executed results.

Executed: final full Clang 23 RPC+Keccak+HTTPS 239/239, actual architecture, updated install, installed Stocks 13/13 and public smoke 11/11 (session a4fc14aa-0dd0-4a66-96bc-aa00f80a2ba2 exit 0); ASan/UBSan 13/13 (session 1d846f02-c8f5-42cc-a979-1ddf120965d2 exit 0; leaks off). Earlier live 9/11 then 10/11 identified the bounded compatibility fixes. P08 remains open.

Follow-up: expanded opt-in fixture to 13 scenarios with one explicit Catalog continuation and one correlated Corporate Action detail; installed Clang 23 consumer 13/13 PASS (4.85 s), session c3305035-30bb-4e76-bbb1-cf343fb7fea5 exit 0. No production source change or new full SDK/sanitizer run. All ten public Stocks GET routes observed; scope remains bounded and same-service.
