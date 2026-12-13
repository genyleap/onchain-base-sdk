# ADR-0151: Explicit UTF-8 primary-name correlation

- Date: 2026-12-13
- Base: 622621c
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Implemented and locally verified; installed Clang and targeted ASan/UBSan pass. Ordinary GCC 16.2 resolver RPC tests pass. Concrete normalizer/live and installed GCC qualification remain open.

## Decision

Extend ADR-0144 with confirmPrimaryNameNormalizedUtf8, explicitly accepting the NameNormalizer of ADR-0150 and the existing Keccak provider. Share the existing private correlation algorithm through a local forward-hash callable, preserving its validation order and strict/extended ASCII behavior. The reverse record must be byte-identical to the normalized result; never substitute a transformed record for the observed bytes. Recompute both nodes and match all four observations, exact chain/block/target/calldata, record kinds and account. The existing Basenames dependency becomes public on BasenamesResolverRpc because its exported API names the normalizer type. No new dependency edge, concrete provider, implicit network operation, authorization or proof of identity. Borrow synchronously, own the result. Caller qualifies both providers and observation provenance.

## Verification

V3 additive interface and public dependency visibility. Exercise synthetic UTF-8 confirmation, both legacy profile rejections, decomposed/noncanonical and malformed text, normalization-provider failure, owning output, and the existing complete observation mismatch matrix. Verify affected SDK targets and independent installed consumer and sanitizer profile. Full ENSIP-15 conformance and live resolver qualification remain separate gates.
