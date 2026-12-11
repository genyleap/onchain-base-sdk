# ADR-0028 — Read-only RPC simulation composition

Status: Accepted for bounded development at f68beb5; hosted run 48815373733 passed. Main RPC diagnostics and real-node qualification are separate. Not production approval.
Date: 2026-12-11.
Authority: ai-for-modern-cpp efea260e0e1412bf476f5b90ec66551ec159e6af.
Related: P03, ADR-0023–0027, Q03.

## Decision

Add optional onchain.evm.transaction.rpc / OnchainBaseSdk::TransactionRpc to the existing experimental RPC build/export profile. The deterministic transaction and signing modules remain network-independent; the composition imports Core, RLP, Transaction, Signing, RpcClient/Codec and Transport. No new external dependency.

Use a caller-driven SimulationSession with an explicit Client and immutable PreparedTransaction. Reconstruct canonical type-2 call fields from the owned validated preimage using the existing bounded RLP decoder, preserving intended sender, chain ID, nonce, gas, fees, destination or creation, value, input and empty access list. No state overrides, implicit defaults, or fallback. Require exact local observed chain, dispatch eth_chainId through the existing correlated client, then dispatch eth_call only after a valid matching canonical quantity. Use EIP-1898 blockHash with requireCanonical true. Pass the same absolute deadline and stop token to both requests. Consume a valid hex DATA success response bounded to 64 KiB and return owning output plus evidence of a non-reverted call bound to the exact capture. Preserve remote and transport/protocol failures. No retry, signer or submission.

Use caller-serialized single-thread execution including callbacks, matching the polled transport contract. Client remains borrowed and alive for the session; callback captures shared pending state only. Advance after prior transport drain, not inside callback. Destruction abandons local result collection, does not cancel accepted I/O. Private construction transfers allocation directly to unique ownership. No concurrency or background work.

The caller supplies the observed block number and hash; provider must honor the canonicality selector. The hash/height relationship, provider truth, same endpoint chain throughout a load-balanced request sequence, nonce enforcement, affordability, semantic return value, fees and finality are not independently proven. An eth_call success is not full transaction validation or permission to sign; caller must inspect output and explicitly approve. Real node execution and negative-chain/receipt integration remain subsequent work.

## References

- https://eips.ethereum.org/EIPS/eip-1898
- https://ethereum.github.io/execution-apis/api/methods/eth_call/
Consulted 2026-12-11; EIP-1898 defines the canonical block-hash object. Do not silently downgrade to an unpinned block when a provider rejects it.

## Acceptance

Actual RpcClient against deterministic scripted transport; exact chain request and canonical call object, mutated source calldata cannot change call, wrong local/remote chain, malformed quantity, remote revert, invalid DATA, completion ownership after session destruction, pending/terminal states. RPC-enabled/disabled graph, installed component and isolation, ASan/UBSan, hosted format/baseline and hosted RPC diagnostics. No live signing or broadcast.
