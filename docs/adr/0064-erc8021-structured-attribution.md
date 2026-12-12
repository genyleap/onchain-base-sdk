# ADR-0064: Bounded ERC-8021 schema 2 CBOR attribution

- Date: 2026-12-12
- Status: Implemented for the documented SDK profile
- Reference: ERC-8021 draft PR 1209, reviewed 2026-12-12, https://github.com/ilikesymmetry/ERCs/blob/457532f5c064a4619868ee5e4950f0cc32a7917e/ERCS/erc-8021.md (immutable draft revision, not final; see ADR-0069).

## Decision

Extend BaseAttribution without changing the compact schema 0/1 API. StructuredAttribution has optional application and wallet codes, service codes, optional application and wallet Registry identities, and optional owning raw CBOR metadata map. encodeStructured/decodeStructured use the schema 2 map followed by its two-byte big-endian byte length, schema byte 02 and the existing marker. The encoder emits fixed top-level/registry field order; decoder accepts other field orders. Empty top-level map is valid. Empty service arrays and registry maps normalize to absence. Metadata bytes are preserved verbatim after validation; no general deterministic CBOR encoding claim. Compact decode still rejects schema 2; structured decode rejects other marked schemas. No automatic dispatch, calldata mutation, signing, RPC or registry resolution.

## Bounded SDK profile

Accept definite-length minimally encoded CBOR integers, byte strings, UTF-8 text, arrays, text-keyed maps, booleans and null within metadata; reject duplicate keys, trailing bytes, invalid UTF-8, indefinite lengths, floating-point numbers, tags and other simple values. Unknown top-level or registry role fields fail closed (not a forward-compatible generic decoder). Codes are nonempty printable ASCII excluding comma, registry chain IDs are canonical nonzero UInt256 quantities, registry addresses are exact 20-byte hex. Payload maximum 65535 bytes, 4096 parsed nodes, metadata depth limit 16 (metadata root counted as depth one). Metadata must be exactly one map. These are deliberate local restrictions, not the full ERC or RFC 8949 acceptance space. Metadata is public untrusted data.

## Qualification

Draft single-app and services reference vectors, mixed field order, two custom registries, nested UTF-8 metadata, negative and unsigned integer examples, exact byte budget, aggregate node and nesting boundaries, malformed lengths, duplicate keys, reserved keys, unsupported CBOR types, invalid codes and registry IDs. Existing compact vectors remain unchanged.

Next: explicit attribution integration into unsigned transaction preparation and versioned interoperability evidence; Base RPC extensions remain open.
