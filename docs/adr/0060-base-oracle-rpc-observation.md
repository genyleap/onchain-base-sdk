# ADR-0060: Block-pinned Base oracle RPC observation

- Status: Implemented; verification evidence recorded separately
- Date: 2026-12-12
- Scope: P05 read-only RPC orchestration

## Decision

Introduce the opt-in `onchain.base.gas_price_oracle.rpc` module (`OnchainBaseSdk::BaseOracleRpc`) within the existing experimental RPC profile. Reuse the passive BaseOracle call builders and the existing correlated Client, codec and transport contracts. Keep the offline fee and oracle modules independent of RPC.

The caller supplies chain, capability profile, block number and hash, a typed L1 fee, upper-bound or operator-fee query, and a single absolute deadline/cancellation token. Creation validates and owns the exact prepared call before any I/O. Each caller-driven session issues at most three read-only requests: eth_chainId; eth_call with EIP-1898 blockHash and requireCanonical=true; and eth_getBlockByNumber for the supplied height. A complete observation is returned once only if chain, return-word format and final block identity match. The result retains the exact call, profile, block and fee. No generic arbitrary RPC method is exposed.

No fallback to latest, retry, implicit zero, transaction signing or submission. Errors remain terminal and preserve correlated remote/transport/codec failures. Destruction abandons observation, not accepted I/O; caller must drain transport. The caller serializes callbacks and advances and keeps the client alive. A provider's matching header recheck is not independent proof of finality, honest execution, active fork or durable canonicality. A later reorganization is still possible.

## References

- https://eips.ethereum.org/EIPS/eip-1898
- ADR-0059: passive version-aware oracle preparation

The next qualification step is read-only execution against deployed Base Sepolia oracle using the existing verified TLS adapter. No public write or live endpoint result is claimed by this ADR.
