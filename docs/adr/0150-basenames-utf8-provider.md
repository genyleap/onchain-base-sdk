# ADR-0150: Explicit UTF-8 Basenames normalization provider

- Date: 2026-12-13
- Base: 479174d
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Implemented and locally verified; installed GCC and targeted ASan/UBSan pass. Concrete ENSIP-15 provider and corpus qualification remain open.

## Decision

ENSIP-15 (https://docs.ens.domains/ensip/15/) requires specific Unicode data, tokenization, normalization and conformance tests. A generic Unicode normalizer is not a substitute. Expose a caller-selected NameNormalizer with synchronous borrowing and owning result, normalizeUtf8Name and nameHashNormalizedUtf8. No default implementation, external runtime or new dependency. Bound raw input to 255 bytes and reject malformed UTF-8, overlong encodings, surrogate scalar values and C0/C1 controls/DEL before provider invocation. Empty raw input is the root; nonempty input must not normalize to the root. Validate output UTF-8 and existing 255/63 byte budgets and nonempty dot-separated labels. Malformed provider output returns ProviderFailure, size excess SizeLimit. Provider semantic validity, data revision, resource use, idempotence, concurrency and exceptions are independently qualified by the caller. No claim of full ENSIP-15, display safety or registration eligibility. Hashing checks byte-identical normalized output before calling Keccak and reuses the existing internal label hash algorithm. Legacy ASCII APIs and resolver correlation unchanged. No implicit normalization of reverse records, network or financial effect.

## Verification

V3 additive API. Unit cases cover explicit normalization versus canonical-only hashing, ownership, root, malformed input/output, bounds and provider failure; frozen independent UTF-8 namehash vectors validate real Keccak byte handling, not ENS normalization conformance. See VERIFICATION.md for actual results. Explicit UTF-8 primary-name correlation is implemented separately in ADR-0151. A production normalizer with pinned Unicode/ENS data and official corpus remains open.
