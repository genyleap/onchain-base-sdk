# ADR-0125: Stocks protocol, NAV feed and normalized supply observations

- Date: 2026-12-13
- Status: Implemented; live service and onchain qualification remain open.
- Base: 11b94920532f86cd916dc1e6c7c6e94d282ea42f.

## References

Official Base endpoint documentation reviewed 2026-12-13:
- https://docs.base.org/sdks/tokenized-stocks/api-reference/list-protocol-contract-addresses
- https://docs.base.org/sdks/tokenized-stocks/api-reference/list-nav-feed-addresses
- https://docs.base.org/sdks/tokenized-stocks/api-reference/get-token-total-supply

## Decision

Add three passive decoders to the existing Stocks owner. Select protocol addresses by an independently supplied nonzero numeric chain ID, parsed from canonical decimal text in the response. Validate every row, require all three nonzero addresses and a bounded printable chain label, and reject duplicate numeric chain IDs. Limit the chain list to 64 entries. Missing selected chain is a typed failure; chain label and reported addresses are not independent deployment proof.

For NAV feeds require an independently selected Base mainnet (8453) nonzero token address. Match binary addresses rather than ticker or spelling, reject malformed/zero addresses and duplicate token entries, bound the list to 256 entries, and retain absence as an optional empty feed. EIP-55 checksum is not validated; no ordering assumption, feed round reading, price, freshness or contract authenticity is asserted. Empty default object or explicit empty array means no reported matching feed.

The total supply endpoint returns a bare JSON number with no identity echo. Require Base mainnet token policy and caller-owned request/response association, preserve its exact nonnegative wire number spelling (including exponents) without conversion, and label the observation with the caller's selected identity. It is already normalized by decimals, not atomic units or underlying shares; never normalize twice. Non-200 responses remain typed unsupported status errors, not zero supply. No arithmetic, chain/provider discovery I/O, custody, eligibility, financial action or external dependency. Existing catalog layout and behavior remain unchanged.

All decoders use the bounded existing JSON owner; the local body cap is 256 KiB. Synthetic fixtures cover identity selection, missing/duplicate/malformed rows, address case normalization, exact numbers, wrong policy/status and bounds. Live schema, independent transport association, onchain code/proxy/feed state and freshness, platform and complete manual authority audit remain open. See VERIFICATION.md for executed evidence.

Executed: Clang 23 RPC+Keccak 201/201, actual architecture, install and standalone Stocks consumer 7/7 (session 22e8ab41-7d5e-4dc5-bef4-81a3b9c80bd1 exit 0); targeted ASan/UBSan 7/7 (session 88fa654c-2a7b-4152-bc25-edd341fd3ada exit 0; leak detection disabled). Lexical architecture, pinned source layout and diff checks PASS.
