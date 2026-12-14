# ADR-0185: Caller-driven Upshift queue RPC acquisition

- Date: 2026-12-14
- Base: d02e876
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Affected Clang 23 build and EarnRpc tests PASS 6/6; installed and live qualification open.

## Decision

Extend the existing EarnRpc VaultReadSession with explicit createQueue and
createQueueComparison factories, retaining the independent Upshift EVM-2
identity and precision policy of ADR-0184. Own the policy ID, prepared
seven-call plan and optional associated Get Vault response. Reject invalid
policy or response before dispatch. Reuse the existing asynchronous state
machine, transport correlation, deadline, cancellation and terminal-state
contract rather than adding another RPC coordinator. The plan variant
distinguishes the six-call Morpho and seven-call Upshift profiles.
Append QueueChainObservation and QueueComparison to the existing Observation
variant; preserve the prior alternative order and explicit factory behavior.
The class layout changes; rebuild module importers and review exhaustive
variant visitors.

The queue path issues exactly ten successful sequential application reads:
chain ID, selected height header, seven EIP-1898 canonical block-hash calls,
and unchanged header recheck. Use the shared strict ABI and identity
correlation of ADR-0184. The optional comparison returns equal, different
or unavailable for pause flags and lag, not a proof of simultaneous service
state. No wallet-position mode for Upshift; no receipt or queue maturity
verification, signer, write, retry or financial action. Caller authenticates
provider, contract ABI/deployment, canonical block and service association.
No new dependency or module/target edge change.

## Verification

Reconfigured existing Clang 23 RPC/Keccak/HTTPS Debug build and rebuilt
onchain_earn_rpc_tests. Session 97513d8f-bc88-47e7-8e99-6a8a8f523b41 exit 0
(22.608 s), EarnRpc CTest 6/6 (0.05 s). Queue scenario covers exact ten-read
success and owned comparison, changed parent, mismatched share, noncanonical
bool, malformed lag word and mismatched reply ID. Invalid policy/response
rejected before I/O. Existing Morpho read, comparison, position, failure and
lifecycle cases passed because their shared state machine changed. Pinned
formatter/layout, lexical module boundaries, affected compiler scans and
diff check PASS. Registered standalone consumer scenario but did not rebuild
or execute it in this increment. No full SDK regression, fresh sanitizer,
non-Linux qualification, actual deployed Upshift comparison, independent
provenance or comprehensive manual authority audit claimed. No hosted CI.
