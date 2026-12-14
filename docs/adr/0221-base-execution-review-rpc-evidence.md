# ADR-0221 — Correlated RPC evidence for Base execution review

Status: provider-observation integration implemented; E05 remains open.

Decision: add optional BaseExecutionReviewRpc above BaseExecutionReview,
existing TransactionRpc simulation and BaseOracleRpc. Keep default
economic review independent of transport. AccountReadSession checks the
selected Base chain, obtains balance and transaction count using the
same EIP-1898 requireCanonical block hash, then rechecks height/hash
and projects timestamp and baseFeePerGas from the block header.
Reject malformed quantities, uint64 overflow, missing fields, changed
block and transport/protocol/remote errors. Serialized caller-driven
progress, no retries, fallback to latest, background work or dispatch
of transactions. Accepted I/O must be drained.

Correlate an existing SimulationResult with the exact immutable
prepared transaction, sender, account nonce, and block. Require
supplemental gas estimate and ordered gross token effects explicitly
bound to the same simulation capture. Reconstruct both expected
oracle calls from the exact unsigned preimage and estimated gas;
require matching Isthmus API profile, chain, target, calldata and
block for L1 and operator fee observations. Compute the observed
effective EIP-1559 price as base fee plus priority capped by the
remaining max-fee headroom. Delegate final validation, arithmetic
and immutable capture to BaseExecutionReview; approval remains separate.

This is provider-attested evidence, not consensus, an execution
trace, a trusted deployment registry or a proof of complete effects.
The supplemental gas estimate/effects remain caller-authenticated;
eth_call output alone does not establish them. The caller must inspect
the simulation output and verify all evidence provenance, exact
semantics, block, token behavior and sender. The observed fee price
is not a future quote; L1/operator budgets remain local. No signer,
broadcast, automatic approval, new dependency or native refund/debt/NFT
model. Scripted transport exercises real SDK RPC sessions offline;
no live endpoint compatibility or contract execution is claimed.
