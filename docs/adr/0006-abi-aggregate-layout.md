# ADR-0006 — Bounded recursive ABI aggregate layer

Status: accepted for P01.
Date: 2026-12-11.
Authority: ai-for-modern-cpp efea260e0e1412bf476f5b90ec66551ec159e6af.

Introduce an independently linkable aggregate module depending on the established scalar codec. Preserve all existing ABI entry points and value alternatives. Schema and value are separate owning trees; the schema must describe a root tuple. Fixed arrays must declare one element schema and a positive count, dynamic arrays one element schema and no declared count, tuples ordered child schemas. Node represents either a scalar value or ordered aggregate children. Validate all schema descendants even for empty dynamic arrays. The borrowed layout plan is local to one operation and never escapes.

Compute static widths recursively and dynamic head widths of 32 bytes. Encode each enclosing tuple's canonical contiguous head/tail data; dynamic arrays prepend a length word, with their element tuple offsets relative to the byte after that word. Decode sequentially using the next canonical tail position, checked subspans and actual child consumption; reject aliasing, gaps, malformed padding and trailing data. Delegate scalar operations to the existing public strict codec, including UTF-8 and integer/fixed-width validation. No duplication of scalar validation. Scalar schema validation is additive to the prior API.

Limit schema depth and expanded value depth to 32 levels including root, both schema node and expanded value count to 4,096 including root, and encoded data to 1 MiB. Count even zero-width tuple instances. Validate a bounded layout before using it; check wire lengths/offsets before subspan and allocation. Recursive parsing uses schema-bounded depth and expanded-node limits. Temporary copies are bounded but not zero-copy; performance/fuzz gates are separate. Reject zero-length fixed arrays to match compilable Solidity types. Empty tuples and dynamic arrays remain valid.

SYN-013: owning aggregate namespace, qualified parent ABI calls to avoid accidental lookup, explicit standard names, scoped aliases/selective declarations in tests and consumer. No re-export or external provider type introduced. CMake File API may observe the transitive core link edge; module imports stay aggregate -> ABI -> core.

Reference: https://docs.soliditylang.org/en/latest/abi-spec.html. Not a complete Solidity parser, packed codec, selector implementation or full external conformance certification. Fixed-point and function types remain open.
