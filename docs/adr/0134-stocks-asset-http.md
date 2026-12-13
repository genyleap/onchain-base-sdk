# ADR-0134: Stocks asset references through HTTP and HTTPS

- Date: 2026-12-13
- Base: a33743251786d9ba8c4ad9276a496c21be585592.
- Status: Implemented; local verification recorded separately.
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af.

## Decision

Extend the existing ReadHttp and ReadHttps components with additive
AssetReadRequest submit overloads and a separate typed AssetResult.
Preserve the existing JSON read contracts and target ownership. The abstract
adapter retains its declared fixed-origin contract; the concrete adapter
requires api.coinbase.com:443 from its retained endpoint configuration.
Both use a single owning GET with Accept: */*, no body or credentials.
The response body is ignored and capped at 16 KiB, retaining any smaller
caller limit and existing cancellation/deadline checks.

Collect all Location occurrences with case-insensitive field-name matching,
without joining or selecting among duplicates. The bounded Response contract
caps the header count. Borrow values only during correlation; the returned
reference owns its text. Delegate status interpretation to AssetReadRequest
without requiring JSON media type. Keep service failures with their actual
HTTP status, transport failures with delivery evidence, and decoder exceptions
as local DecodeUnavailable. Successful unavailable observations retain their
typed endpoint-specific outcome.

No redirect following, secondary request, DNS lookup for a Location value,
download, credential forwarding, PDF/image processing or trust decision.
The icon reference remains opaque untrusted text; the prospectus reference
uses the existing restricted ADGM path. A configured TLS identity is not
evidence of a completed handshake. No changes to existing public data layouts
or new external dependency.

## Verification

Scripted transport and loopback TLS cases exercise the new overloads,
owned reference lifetime, exact request shape, missing/repeated Location,
unavailable status, response cap and origin binding. Positive local TLS
uses the existing explicitly synthetic abstract-origin declaration; the
concrete overload rejects localhost, accepts a matching configured service
identity and is cancelled before network dispatch. No public service
traffic or financial effects. See VERIFICATION.md for actual evidence.

Executed: Clang 23 RPC+Keccak+HTTPS 234/234, actual architecture, installation, standalone ReadHttp 4/4 and ReadHttps 5/5 (session 7d3748ef-1b35-4668-a147-d9433a3dd3c8 exit 0); targeted ASan/UBSan 9/9 (session c3db8867-64b7-4170-ab9f-2bb92d01efeb exit 0; leaks off). Pinned source layout, lexical graph and diff checks PASS.
