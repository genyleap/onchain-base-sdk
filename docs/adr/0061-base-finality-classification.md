# ADR-0061: Passive Base finality classification

- Status: Implemented; verification recorded separately
- Date: 2026-12-12
- Scope: P05 provider-attested L2 block classification

## Decision

Add onchain.base.finality / OnchainBaseSdk::BaseFinality, reusing the existing Events BlockPosition and Core identities. Accept explicit coherent unsafe, safe and finalized heads on Base Mainnet or Sepolia. Check chain equality, nonzero hashes, ordered heights and consistency of same-height identities and repeated hashes. Require an exact matching head identity or an explicit same-view canonical block identity at the candidate height before classifying membership. Without this evidence, return Unknown, not a height-based finality claim. Mismatching hashes at an attested height yield Noncanonical. Inconsistent observations fail with typed errors.

The caller attests that the heads share a canonical ancestry and that the optional height observation belongs to the same coherent view. The classifier is not an ancestry verifier, consensus client, L1 light client or independent proof. A classification is relative to the supplied view, not a durable guarantee. No Flashblocks/pending classification, confirmation-time heuristic, withdrawal settlement claim, network dependency or automatic reorganization handling.

References:
- https://docs.base.org/base-chain/specs/protocol/consensus/derivation
- https://specs.optimism.io/glossary.html
- https://specs.optimism.io/protocol/derivation.html

Next: explicit RPC observation and rechecks; no assumption that sequential tag reads are atomic.
