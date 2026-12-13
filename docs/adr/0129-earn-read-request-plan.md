# ADR-0129: Owning Earn read request plans

- Date: 2026-12-13
- Status: Implemented; transport and live qualification remain separate.
- Base: 76d10e4d73c8dafc2f0e0e4ea0f8cdae937e1405.

## Decision

Reviewed the official Base Earn List Vaults, Get Vault, List Positions, Get Position, Get Earnings and Get Redemption reference pages on 2026-12-13 (https://docs.base.org/sdks/base-earn/api-reference/list-vaults and the adjacent API-reference navigation). Add an owning passive ReadRequest plan for all six GET routes, with fixed HTTPS origin api.base.org and origin-form targets. Use the existing VaultObservation decoder for detail, including incentive status. Preserve independently selected wallet, vault identity, asset/share addresses and decimals, earnings period and bounds, and UTC redemption date. Reconstruct borrowed policy views only during correlation, so copies and moves of valid plans do not retain dangling references. Validate the same restricted policy before creating paths, and percent-encode colon separators in validated custom timestamps. Reuse the existing bounded response decoders; caller owns actual response association and authenticated origin. Targets containing wallet addresses are sensitive and should not be logged.

The documented list responses contain nextPageToken, but the query parameter for continuation is not documented in these pages. Retain response metadata without inventing a continuation route. List-position plans require an independently supplied bounded set of vault policies, reject duplicate IDs, and reject unrecognized response rows rather than implicitly approve them. Missing rows are not zero. No network dispatch, credential handling, automatic retry, transaction preparation, signing, or financial effects. Existing decoder layouts and target graph are retained; no new external dependency.

## Verification

Synthetic request tests cover all six routes, owning policy lifetimes, custom timestamp encoding, typed response selection, wrong wallet/period/date, invalid policy and non-success status. Live schema, actual transport association, undocumented continuation, write endpoints, platform and full authority audit remain open. See VERIFICATION.md for executed evidence.

Executed: Clang 23 RPC+Keccak 207/207, actual architecture, installation and standalone Earn consumer 11/11 (session 1a86681f-1bf0-4b71-b243-a495531b7b46 exit 0); targeted ASan/UBSan 11/11 (session a268447a-d1be-40df-86db-3a72ce7f30d1 exit 0; leak detection disabled). Lexical architecture, pinned source layout and diff checks PASS. Initial sanitizer dispatch encountered the shared session limit and was successfully retried without disrupting other work.
