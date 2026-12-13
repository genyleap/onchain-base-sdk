# ADR-0122: Restricted Earn positions and earnings

- Date: 2026-12-13
- Status: Implemented; live service and independent onchain qualification remain open.
- Base: 2afb5b08f5b23669ffbf7aa0755fc5581bfd3e0e.

## Reference

Official documentation retrieved 2026-12-13:
- https://docs.base.org/sdks/base-earn/api-reference/list-positions
- https://docs.base.org/sdks/base-earn/api-reference/get-position
- https://docs.base.org/sdks/base-earn/api-reference/get-earnings

## Decision

Add passive decodePosition, decodePositions and decodeEarnings to the existing Earn owner. Validate independently configured wallet and vault ID, network, and the asset/share metadata actually echoed by the service. The response does not echo the vault contract or provider, so these remain policy inputs, not independently verified onchain identity. For list responses require a bounded independently selected vault-policy set, reject unknown/duplicate rows and ambiguous policy IDs, and retain opaque continuation metadata without fetching pages. Missing rows are not zero balances.

Keep position shares and assets exact unsigned UInt256 atomic units. Upshift net assets, when present, cannot exceed gross assets; reject this field for Morpho. Queue balances are not inferred. For position rewards, only an explicit true availability flag establishes a complete list (missing list then means empty); otherwise suppress the unavailable empty list and reject contradictory nonempty lists. Upshift cannot report complete position reward data. For earnings, availability is distinct from current value and from separately reported reward entries. Amounts retain signed magnitude for returns, unsigned magnitude for current value and rewards, and optional bounded signed/unsigned exact USD text; no rounding or floating point. Reject negative atomic zero, malformed signed magnitude and UInt256 overflow. Reward token metadata is reported, not an approved asset. No summation of reward entries or conversion between different tokens.

Support lifetime, 7d, 30d and custom period tags. Correlate supplied custom start/end against reported windows if present; restrict timestamps to valid Gregorian UTC whole seconds and ordered start/end. No inferred window or freshness assertion when period data is missing, and no independent rolling-window duration validation. Reject lifetime period-return payloads and inconsistent availability. A missing optional amount is unavailable, not zero. No new external dependency, service dispatch, signing, withdrawal, reward claim or financial effect.

Synthetic fixtures exercise zero/unavailable distinctions, exact signed quantities, provider-specific net amounts, wallet/token mismatches, duplicate and unknown rows, pagination, malformed amounts, date and period policy correlation. See VERIFICATION.md for executed results. Production service access, deployment and timestamp provenance, full schema compatibility, platform and complete manual authority audit remain independent gates.

Executed: full Clang 23 RPC+Keccak 192/192, actual architecture, install, installed Earn consumer 8/8 (session ce23208d-ef8d-4b15-b9e2-fbc5947eae42 exit 0); targeted ASan/UBSan 8/8, lexical architecture and diff checks (session 91574f61-121c-4a98-ade3-a4d8dfe24874 exit 0; leak detection disabled). Pinned source layout three files PASS.
