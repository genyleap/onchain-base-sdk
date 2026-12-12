# ADR-0066: Base receipt fee observations

- Date: 2026-12-12
- Status: Implemented; qualification recorded separately
- Scope: P05 Base RPC extensions, type-2 receipt profile

## Decision

Introduce optional onchain.base.receipt.rpc / OnchainBaseSdk::BaseReceiptRpc under the RPC component family, with only Core and RpcCodec dependencies. Reuse strict JSON field projection with duplicate-key and resource checks. A caller supplies the expected Base Mainnet or Sepolia chain, transaction hash and correlated eth_getTransactionReceipt success result. Literal null yields no receipt; a present result must contain matching transaction hash, nonzero block identity, canonical block number, type=0x2, gasUsed, effectiveGasPrice, l1Fee and status=0x0 or 0x1. Return an owning FeeObservation retaining the explicit L1 fee and execution inputs. A reverted transaction may still incur fees. Missing L1 fee is not zero; malformed or unsupported replies are typed errors.

No transport, chain lookup, canonicality/finality proof, operator-fee or refund inference, automatic total, signing or submission. Scope is deliberately type-2 transactions with explicit L1 fee; deposits, legacy and later transaction types are not qualified. The caller must correlate the request and attest chain identity. Do not infer the active fork from receipt fields. Operator pricing changes between protocol versions (e.g. Isthmus and Jovian); a partial observation must not be represented as a full charged fee.

References: https://specs.optimism.io/protocol/exec-engine.html and https://specs.optimism.io/protocol/jovian/exec-engine.html. Next: read-only deployed receipt qualification and explicit versioned operator-fee accounting. ERC-8021 third-party qualification remains open; attempted isolated Python dependency setup denied by server command allowlist, no workaround applied.
