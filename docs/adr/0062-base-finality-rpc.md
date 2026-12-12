# ADR-0062: Bounded Base finality RPC observation

- Date: 2026-12-12
- Status: Implemented; verification evidence recorded separately
- Scope: P05 read-only finality observation

## Decision

Introduce the opt-in C++26 module `onchain.base.finality.rpc` (`OnchainBaseSdk::BaseFinalityRpc`) under the existing RPC profile. Reuse the passive finality classifier, EventsRpc header decoder and correlated RPC Client. No new transport or runtime provider.

A caller-driven ReadSession owns its candidate block identity, validates it before I/O, checks eth_chainId and reads eth_getBlockByNumber for finalized, safe and latest in that order. It checks height order, exact same-height identities and adjacent parent links. When a candidate is historical and not at a captured head height, obtain its canonical header by number. Recheck each captured head by number and, when applicable, the historical candidate header. Only then publish a typed status and owning evidence. At most nine read-only requests; one request per advance. No retries, fallback to latest on unsupported tags, partial results, signing or submission. Changed observations, malformed headers and contradictory links fail closed.

A single deadline and cancellation token govern the session. Caller serializes callbacks and advance, exclusively borrows the Client and drains accepted I/O even after abandoning the session.

## Limitations

Sequential RPC reads and rechecks do not constitute an atomic snapshot. Normal head advancement is allowed as long as the captured identities are unchanged at their heights. The provider's tag semantics and non-adjacent ancestry remain trust assumptions. The observation is not independent proof of consensus, L1 finality, withdrawal settlement, or Flashblocks preconfirmation. No live finality RPC qualification is implied until the separate installed TLS smoke is executed.

References: ADR-0061, https://specs.optimism.io/glossary.html and https://ethereum.org/en/developers/docs/apis/json-rpc/#the-block-parameter.
