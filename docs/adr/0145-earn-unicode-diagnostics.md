# ADR-0145: Bounded Unicode Earn error messages

- Date: 2026-12-13
- Base: df974ef
- Authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Implemented and locally verified; installed Clang/GCC Earn and ReadHttp and targeted ASan/UBSan passed. Live service and leak-enabled qualification remain open.

## Decision

Extend the diagnostic message field of ADR-0141, not the identifier fields or successful response contracts. The existing strict JSON decoder validates UTF-8 and decodes JSON escapes. Preserve the decoded message without normalization, including non-ASCII text, within the existing 2048-byte limit and 16 KiB body cap. Reject C0/C1 controls, DEL and Unicode line/paragraph separators; keep type and correlation ID printable ASCII and bounded. The result is untrusted text, not safe log content or markup; callers must redact and contextually escape it. No new parser, dependency, transport behavior, retry or financial action. This deliberately relaxes only the previous ASCII diagnostic-message restriction, with no signature or layout change.

## Verification

V2 existing API behavior extension. Exercise escaped and literal UTF-8, malformed byte sequences, exact byte limit, prohibited control characters, identifier restrictions and legacy unsupported-status handling. Verify preservation through the existing detailed HTTP path, and regression-test Earn, ReadHttp and ReadHttps on the authorized server. Record actual results and unverified gates separately.
