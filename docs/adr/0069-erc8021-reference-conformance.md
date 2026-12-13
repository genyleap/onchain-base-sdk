# ADR-0069: Immutable ERC-8021 reference profile and external vectors

- Date: 2026-12-12
- Status: Published-vector conformance and bounded executable external implementation qualification verified on 2026-12-13.
- Draft: https://github.com/ilikesymmetry/ERCs/blob/457532f5c064a4619868ee5e4950f0cc32a7917e/ERCS/erc-8021.md (blob 443368270ba61fcb0f67bd08c0a82d333c31e72f), PR 1209 open and unmerged at observation.
- External tests: https://github.com/wevm/ox/blob/bc7121d8daaefdb99dd572cdb6265a2dc21e2a33/src/erc8021/_test/Attribution.test.ts (blob cd9bbbc98d51fcb817dbed10968e7a85235c16e2).

## Decision

Retain the existing bounded SDK wire profile and public interfaces. Pin the specification revision and replay published test vectors from an independently maintained implementation. The original vector-only increment required no runtime dependency, package installation or execution of downloaded code. The new reference_vectors case checks five schema-0 exact suffixes, one schema-1 cross-chain registry suffix, the shared full schema-2 registry/metadata vector and explicit rejection of the upstream empty-list snapshot. Earlier single-app and service-array draft examples remain tested. Verify original calldata boundary and decoded value; schema-2 re-encoding preserves semantic values and raw metadata, not map order or address text casing.

The SDK deliberately rejects empty compact code lists and other inputs outside its documented bounded profile. Do not claim exhaustive ERC-8021 or Ox equivalence. Published snapshots (including draft-derived examples) are external fixtures, not a fresh run of the external library. The standalone installed bridge at tests/consumer/base-attribution-interop exposes four fixed shared-profile cases and an opt-in pinned Ox runner. After explicit owner approval, the independent Ox runtime was built in an isolated build directory from the pinned source using TypeScript 5.8.3, matching upstream lock integrity; no lifecycle scripts were executed. GCC 16.2 ASan/UBSan bridge and external CTests PASS 2/2 (8/8 directional checks). Broader conformance and independent production provenance remain open. No system dependency installation or policy bypass. No production code, public API, ABI or dependency graph change. See VERIFICATION.md and P05_EXIT_REVIEW.md.
