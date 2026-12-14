# ADR-0194: Complete raw and bounded ENSIP-15 qualification inputs

- Date: 2026-12-14
- Base: 25762d8fc4745c8168475767ea425fcb149f0e7f
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Qualification harness compiled; native execution remains blocked.

Require the pinned corpus and an independently supplied SHA-256 for
the native archive. Compare actual archive bytes and canonical path
before linking. A digest is identification, not source provenance.
The separate synthetic ABI mode may not supply a native archive identity
or register a conformance test. No new provider or fallback.

Register raw and bounded corpus tests separately in native mode. Raw
tests use the pinned public C API with explicit input byte lengths
(including embedded NUL), the documented empty input convention and
RAII release. Accept exact normalized bytes or recognized semantic
errors with the documented result shape; allocation, unknown or
malformed results cannot satisfy a semantic rejection. The offline
fixture has a 128 KiB input/output cap covering the largest reference
input (101,376 bytes). The SDK limits of 255/63 bytes remain unchanged.
The raw test bypasses SDK bounds only within the pinned local corpus
qualification; it does not change or expose a production API. NFC/NFD
primitives are not exported by this C header and require separate
upstream native qualification. The existing independent reference
execution is not a substitute for native evidence.

Reused the Clang 23 standalone synthetic ABI build with the pinned
header and previously installed SDK prefix. Configure and build
of ensip15_corpus_cli_compile passed (7/7 steps); no raw executable
linked. Independent pinned reference data inventory passed, raw
38,613 cases, 21,466 valid, 17,147 invalid, zero exclusions; bounded
38,595 cases, 20,085 valid, 17,130 invalid, 1,380 output size
rejections, 18 excluded raw-size cases. Inventory only. Native
configure correctly rejected the missing archive, with no fallback
or author warning after checking existence before canonicalization.
The native archive identity check, raw and bounded CTest executions,
native NFC/NFD and provider provenance are NOT VERIFIED. No C++
production changes, Zig invocation, synthetic conformance run,
unrelated regression, hosted CI or release. Format and diff checked.
