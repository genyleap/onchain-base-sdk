# ADR-0165: Caller-driven Verify SignerRegistry RPC read session

- Date: 2026-12-14
- Base: 818a21b
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Implemented; targeted server and standalone installed consumer checks passed 3/3 each. Independent deployed registry and real service attestation remain unqualified.

## Decision

Add optional VerifyRpc component (onchain.identity.verify.rpc) with an owning RegistryReadSession factory over the ADR-0164 candidate ABI. Factory validates and copies the bounded response, explicit registry/wallet/consumer/block/time policy and caller-attested coherent heads before any I/O. It borrows the caller's RPC client exclusively. Four sequential correlated read-only requests: eth_chainId, latest header, EIP-1898 eth_call with requireCanonical, latest header again. Both header identities and timestamps must match the selected head and timestamp; the final header including its parent must equal the first. Canonical ABI true is required before the recheck and again before returning a historical result. Caller supplies nondecreasing authoritative Unix seconds at each advance; reject rollback, expiration and excessive block age. One monotonic absolute deadline and cancellation token, no retries or alternate targets. No exposed raw response or arbitrary dispatch, credential handling, transaction signing/submission, deduplication or privilege decision.

Reuse Verify's exact preparation and response correlation, EventsRpc header decoder, Core canonical hex/quantity parsing, RpcClient request-ID correlation and existing Transport controls. Session completion callback holds independent shared pending storage, not the session. Caller serializes advances and callbacks, keeps transport alive and drains any accepted I/O after terminal failure or destruction. Sequential reads are not atomic consensus evidence. Safe/finalized ancestry, clock, provider trust, deployed proxy-to-implementation linkage, consumer policy and service-response association remain caller-owned. No independent deployment/cryptographic attestation verification is claimed.

## Packaging and qualification

Add separate experimental RPC-profile module/target/export/component, manifest edges and target profile; no new third-party dependency. The standalone installed consumer requests only VerifyRpc and rejects unexpected concrete providers. Synthetic scripted tests cover exact method sequence, full calldata and canonical block hash, owned inputs, malformed/false replies, incorrect request IDs, wrong chain, changed header or timestamp, stale block time, rollback, expiry, cancellation, terminal behavior and destruction with pending I/O. No real signed attestation, live registry operation, hosted CI, or production mutation. Record actual build and test results before claiming qualification.
