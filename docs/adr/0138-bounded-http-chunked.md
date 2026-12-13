# ADR-0138: Bounded HTTP/1.1 chunked response support

- Date: 2026-12-13
- Base: f5802a1882b9fa1193641093811688b6074d84e9.
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af.
- Status: Implemented; observed qualification recorded below.

## Evidence and decision

A fresh-prefix installed public catalog smoke (test-only, opt-in)
successfully decoded the Earn public vault catalog with two rows. The
Stocks read returned transport InvalidReply with Unknown delivery.
A single independent credential-free HTTP/1.1 GET of the documented
Stocks catalog showed HTTP 200, JSON media type and chunked transfer
framing. The existing explicit-length-only HTTP adapter profile
(ADR-0079) rejected this framing before its body parser ran.

Use the existing bounded Beast parser to accept a single case-insensitive
HTTP/1.1 chunked transfer coding, with no Content-Length, on responses
where body content is permitted. Other transfer codings, advertised
trailers, unexpected additional fields after body parsing, upgrades,
interim statuses, EOF-delimited bodies and non-identity content encoding
remain rejected. Preserve the original initial header occurrences as
observations; the returned body is dechunked and must not be forwarded
as a serialized wire response. Retain existing decoded-body budget,
provider header/buffer limits, deadline/cancellation, origin and
delivery classification. No new dependency, public type/layout,
request framing, retry, redirect, credential or payment behavior.
The separate RPC message operation keeps its existing behavior.

## Qualification scope

Local TLS fixtures cover exact decoded multi-chunk body at the configured
limit for GET and POST, empty non-2xx body, over-limit decoded body,
unsupported coding, trailers and invalid chunk framing. The public
catalog smoke uses only the two documented catalog GETs, not wallet
data, private credentials, transaction or document retrieval. Default
test execution remains network-free. The original clean-prefix
qualification is recorded against its actual source revision; follow-up
results for the changed HTTPS adapter are recorded independently.

Public service observations do not establish all-route availability,
production identity or deployment provenance, legal eligibility,
current chain state or security/release readiness. P08 remains open.
See P08_EXIT_REVIEW.md and VERIFICATION.md.

Executed: final Clang 23 RPC+Keccak+HTTPS 239/239, actual architecture, updated install and public catalog smoke 2/2 (session c8633709-29c7-42cc-ad7d-5ea873afd79f exit 0); ASan/UBSan HTTPS/ReadHttps/Verify 26/26 (session 1f20ba43-8f67-4d6e-b110-b27e8a38a870 exit 0; leaks off). Local chunked/rejection 2/2 and pinned source layout, lexical architecture and diff checks PASS. Public catalog result is limited to the two observed GETs.
