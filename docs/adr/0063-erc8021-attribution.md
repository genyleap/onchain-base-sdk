# ADR-0063: ERC-8021 compact attribution suffix codecs

- Date: 2026-12-12
- Status: Implemented for schemas 0 and 1; P05 remains open
- Reference profile: ERC-8021 draft PR 1209 cross-chain registry layout, reviewed 2026-12-12 (https://github.com/ilikesymmetry/ERCs/blob/457532f5c064a4619868ee5e4950f0cc32a7917e/ERCS/erc-8021.md). This is an immutable draft revision, not a finalized standard. Pin and external reference-vector evidence recorded in ADR-0069.

## Decision

Add onchain.base.attribution / OnchainBaseSdk::BaseAttribution with only Core dependency. Explicit encode returns an owning suffix; decode detects the trailing marker, returns an owning parsed attribution and original data boundary, and does not mutate any transaction. Schema 0 uses canonical registry implicitly; schema 1 includes a 20-byte registry address and minimally encoded big-endian chain ID with its one-byte length. No legacy address-only schema 1 heuristic. Exact reference examples are retained in tests.

SDK profile limits: nonempty printable ASCII codes, no embedded comma, total code list including delimiters at most 255 bytes; nonzero registry chain IDs of at most 32 bytes, without leading zero padding. These are local restrictions, not a claim of all valid registry formats. Address syntax is not registry verification. Unknown schemas including CBOR schema 2 return UnsupportedSchema; marker-free input returns no attribution, malformed marked input returns typed failure. No registry lookup, registration, trust or ownership proof, automatic calldata mutation, signing, submission, ERC-4337 or ERC-5792 integration. Attribution is public untrusted metadata; caller checks whether the target accepts trailing bytes before using a suffix.

Next: bounded schema 2 CBOR profile, versioned conformance and explicit integration tests.
