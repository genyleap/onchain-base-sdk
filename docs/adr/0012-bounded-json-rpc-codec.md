# ADR-0012 — Bounded JSON-RPC single-envelope codec

Status: accepted experimental development increment; provider qualification pending.
Date: 2026-12-11.
Authority: ai-for-modern-cpp efea260e0e1412bf476f5b90ec66551ec159e6af.

## Decision

Use Boost.JSON SAX basic_parser with number_precision::none rather than its ordinary DOM parser. DOM last-key-wins behavior and floating-point conversion are unsuitable at a trust boundary. The SAX handler uses the original numeric token parts, never the numeric callback values, rejects repeated decoded object keys using bounded ordered sets, and collects an owning bounded private tree. Boost owns JSON grammar, UTF-8/escape validation and string serialization; no independent JSON lexer or float-based financial value conversion. Normalized result/error data preserves numeric spelling. Full input consumption is mandatory. Limit complete wire to 1 MiB, 32 container levels, 4096 nodes, 1024 members per container, 256 decoded key bytes, 256 KiB decoded string bytes and 128 number token bytes; account for the four enclosing request nodes and one envelope level before validating params. Input and output limits bound sizes but not an exact allocator byte quota; a bounded string serialization temporary can be larger than its decoded string. Provider exponent restrictions may be tighter. Allocation failure may propagate from the synchronous codec.

Single-request profile uses a caller-supplied uint64_t RequestId encoded as a decimal JSON string to avoid JSON-number precision and type ambiguity. Require exact decoded string ID, jsonrpc 2.0, exactly one of result/error, structured remote error with signed 64-bit integer code and string message. Data absence differs from literal null. Return owned Success or RemoteError in a variant; malformed/oversized/correlation failures use expected. Unknown fields are validated then ignored. Methods limited to 1–128 ASCII letters, digits, underscore and dot excluding reserved rpc. prefix. Params are object/array only. No batch/notifications or automatic ID allocation yet; future dispatch owns correlation and transport delivery propagation. No actual network, credential or signing functionality.

Use the installed exact Boost 1.83.0 distribution package as a reproducible host candidate, disabled by default and selectable only via explicit prefix. Upstream tag IDs recorded in dependencies.json, but no claim that installed binary was built from observed tag. Newer 1.92.0 tag observed; select/qualify maintained full Boost dependency tree and provenance before production use. No system installation on development runner. Private provider headers in module implementation global fragment; no third-party types exported. Separate RpcCodec installed component and rpc architecture profile; regular consumers do not load Boost. No default/implicit fetch. Hosted CI provisions distribution package only on disposable runner, independently tests candidate under SDK/SAX-template sanitizers and leak detection; prebuilt Boost shared library is not separately instrumented. No provider security review or full upstream tests inferred.

Alternatives: DOM parse silently coalesces keys and can round numeric tokens; writing a standalone parser adds unnecessary grammar/security burden; general-purpose JSON public types would leak provider ABI and broaden scope. Bounded private event tree simplifies duplicate detection and preserving results with explicit size/count/depth budgets. No claims of optimal memory or latency.

References:
- https://www.jsonrpc.org/specification
- https://www.boost.org/doc/libs/1_83_0/libs/json/doc/html/json/ref/boost__json__parse_options/numbers.html
- https://www.boost.org/latest/libs/json/doc/html/ref/basic_parser.html
- https://github.com/boostorg/json/tree/boost-1.83.0
