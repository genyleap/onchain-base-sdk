# ADR-0120: Restricted Base Earn vault discovery

- Date: 2026-12-13
- Status: Implemented; live service/schema and onchain deployment qualification remain open.
- Base: 21019df17eecb061c1c25beb3dbde2c7ef2a16e2.
- Authority: efea260e0e1412bf476f5b90ec66551ec159e6af.

## Reference and decision

Reviewed official Base documentation on 2026-12-13:
- https://docs.base.org/sdks/base-earn/overview
- https://docs.base.org/sdks/base-earn/api-reference/list-vaults
- https://docs.base.org/sdks/base-earn/api-reference/get-vault

The service is a developer preview: Morpho and Upshift Earn are early access; Morpho Borrow and Aave v4 are described as forthcoming. Use the documented credential-free Base mainnet catalog GET only. Do not treat sample addresses, rates or identifiers as deployment trust anchors.

Add optional onchain.base.earn / OnchainBaseSdk::Earn in the existing RPC/JSON profile. Decode one catalog page from a caller-supplied HTTP 200 response into owning vault identity, separate asset/share token address and decimals, provider-specific withdrawal mode, optional pause flags, optional exact redemption lag and optional continuation token. Restrict the local profile to lowercase UUID-shaped identifiers, printable ASCII names/symbols, nonzero addresses, consistent documented provider/mode pairs, distinct asset/share token addresses and equal Morpho vault/share addresses. Retain exact atomic-unit integer lag; no floating-point conversion. Limit body to 256 KiB, rows to 128, pagination token to 1024 characters, and reuse the bounded duplicate-rejecting JSON owner. These are local restrictions, not a claim of complete service schema. Reject duplicate vault IDs within one page. Unknown fields are ignored after structural validation; missing projected optional values stay unknown, never zero or false. No APY, TVL, incentive or fee projection in this increment; no pagination traversal or implicit selection.

Caller owns trusted HTTP transport, independently approved vault identity, onchain verification and current state. The catalog is an untrusted observation, not an authorization, financial recommendation or executable transaction. No credentials, network dispatch, write routes, lending, withdrawal, signing or financial effects are introduced. No new external dependency.

## Verification scope

Synthetic fixtures exercise both provider modes, independent decimals, omitted and explicit fields, pagination metadata, wrong types/network/provider/mode/address, duplicate IDs/keys, HTTP status and size bounds. Actual API access and live deployments remain unverified. Complete engineering-authority audit and other platforms remain open. See VERIFICATION.md for executed evidence.

Executed: Clang 23 RPC+Keccak 188/188, standalone installed Earn 4/4, targeted ASan/UBSan 4/4 (leak detection disabled), actual and lexical architecture and pinned formatter/layout PASS. Sessions 1ce4cd8f-0c05-4dbb-9450-684e74a3b555 and f55447c6-df7a-41cb-96fb-3e9c4209bc79 exited zero. Initial test optional comparison compilation error corrected. No live-service qualification.
