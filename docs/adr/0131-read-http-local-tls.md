# ADR-0131: Local TLS qualification of the Earn/Stocks HTTP bridge

- Date: 2026-12-13
- Status: Local fixture implemented; verification evidence recorded separately.
- Base: 9f7f425523770dd4a84fbe9f65f822f8eca91e0e.
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af.

## Decision

Exercise the existing ReadHttp bridge through the concrete HttpsHttpTransport
using the existing disposable loopback TLS fixture. No production code, public
API, ABI, transport, dependency or trust configuration changes. The fixture
uses its existing ephemeral localhost identity and test-only public certificate.
It binds solely to loopback, uses numeric loopback routing, and does not resolve
or contact the public service hosts. The bridge must reject the actual localhost
origin declaration. To exercise the rest of the integration, the fixture then
uses the plan's expected service origin as an explicitly synthetic declaration.
This is **not** evidence of authentication of api.base.org or api.coinbase.com,
nor proof of actual configured origin from the abstract bridge. No such
declaration mismatch is acceptable in production. The concrete adapter
authenticates localhost for the positive fixture, and rejects a mismatched
hostname before an HTTP request is read by the server.

Register the tests only in the existing combined RPC/HTTPS profile; provide
an independently configured installed-package consumer. Exercise both service
catalog plans, exact GET target including encoded continuation, Accept header,
empty body, absence of authorization and payment headers, single terminal
completion, and owning results after teardown. Test preservation of the 302
service status without redirect, duplicate Content-Type rejection, bounded
response size, and TLS hostname mismatch with NotSent evidence. The fixture
does not execute financial actions, use service credentials, or retrieve
documents. Existing dependency and trust boundaries are unchanged.

## Qualification limits

Local TLS identity, HTTP framing and bridge integration are distinct from live
service access, real origin association, deployment authenticity, credential
management and current service schema. Tests do not establish production
origin binding. Comprehensive manual engineering-authority audit, other
platforms and production release gates remain open. See VERIFICATION.md
for executed evidence.

Executed: Clang 23 targeted combined RPC/HTTPS configure/build and local TLS CTest 3/3 (2.16 s), session 0904601c-80fb-4866-a1c0-6c17d355f02c exit 0. Pinned formatter/layout and lexical architecture checks PASS. Installed consumer registration added but not executed; no new full combined build/test, actual combined architecture gate or sanitizer result.
