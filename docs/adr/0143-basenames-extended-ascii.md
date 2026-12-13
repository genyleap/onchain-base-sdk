# ADR-0143: Opt-in extended ASCII Basenames profile

- Date: 2026-12-13
- Base: dc952b8
- Authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Implemented and locally verified; five independent punctuation-bearing namehash vectors now pass. Full ENSIP-15 remains open.

## Decision

ENSIP-15 (https://docs.ens.domains/ensip/15/, reviewed 2026-12-13) describes ASCII label validation including leading underscores and the reserved pair of hyphens at positions three and four. Its examples also show dollar signs. Introduce explicitly named normalizeExtendedAsciiName and nameHashExtendedAscii APIs for this subset. The ASCII alphanumeric legacy APIs and their callers remain unchanged. Lowercase only ASCII A-Z; preserve the root and local 255-byte name/63-byte label limits, reject empty labels, non-ASCII bytes, unsupported punctuation, misplaced underscores and the reserved hyphen pair. Hashing requires canonical lowercase input and validates before provider calls. Share private validation, normalization and namehash implementations; no new dependency, module edge, implicit normalization, network or registration behavior. No claim of complete ENSIP-15, Unicode support, independent registration eligibility or deployment trust. Primary-name confirmation retains the previous strict profile.

## Verification

V3 additive public API. Exhaustively test single-byte input, positional restrictions, ownership and idempotence, root, size bounds, provider failure and unchanged strict behavior. Compare both hash entry points with the existing independent real Keccak vectors; these frozen vectors do not contain the new punctuation. Rebuild affected resolver targets, independent consumer and sanitizer tests. Record observed evidence separately.
