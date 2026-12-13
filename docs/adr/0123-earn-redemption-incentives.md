# ADR-0123: Restricted Earn redemption and incentive observations

- Date: 2026-12-13
- Status: Implemented; service and deployment qualification remain open.
- Base: b49347eae3606a981315be1e7ab670c155748b76.

## Reference

Official documentation reviewed 2026-12-13:
- https://docs.base.org/sdks/base-earn/api-reference/get-redemption
- https://docs.base.org/sdks/base-earn/api-reference/list-vaults
- https://docs.base.org/sdks/base-earn/api-reference/get-vault

## Decision

Add decodeRedemption with independent wallet, vault policy and UTC calendar date. Only Upshift is accepted. Match the echoed wallet, vault ID, network and claim date; the service does not echo the contract address or token metadata in this response. Preserve canonical UInt256 shares and gross assets, optional net assets, and exact checked gross-minus-net difference. Reject net greater than gross. Missing net is unknown; the difference is not a fee schedule or a guaranteed cost. A false claimable flag requires a nonempty bounded printable ASCII diagnostic in this restricted profile; true forbids it. The service-reported simulation is not permission to claim or independent proof of maturity.

Add decodeVaultObservation and an owning additive VaultObservation wrapper, leaving existing VaultDetails layout and decodeVault semantics unchanged. Reuse the common detail projection after one bounded parse. For the documented Upshift incentive object, preserve available/stale flags and count of reported campaign array entries (maximum 128). Missing incentive object remains unknown. No invented campaign schema, eligibility, completeness, reward rate or fee schedule. Campaign contents are structurally parsed but not projected. The documented Morpho profile omits incentives; reject this object on Morpho in the new decoder. Existing catalog behavior remains unchanged.

No transport, signing, claim or other financial action. Caller establishes response association, freshness and onchain provenance. No external dependencies added.

## Verification

Synthetic cases cover ownership, leap dates, wallet/date correlation, unsupported provider, missing net versus zero difference, net underflow, diagnostic consistency, incentive availability/staleness and malformed objects. Full Clang 23 RPC+Keccak build/CTest 194/194, actual architecture, install and standalone Earn consumer 10/10 passed (session 0f189a69-bcce-43ae-b178-25f2565c4fe5 exit 0). Live service, deployment, full schema, campaign contents, fee schedule and full authority audit remain open.

Targeted ASan/UBSan 10/10 PASS, session 24ce3ac6-0f19-4c7b-b53e-7e0d76bcfc98 exit 0; leak detection disabled. Pinned formatter/layout, lexical architecture and diff checks passed.
