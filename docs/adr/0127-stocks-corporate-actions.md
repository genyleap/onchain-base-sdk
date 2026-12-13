# ADR-0127: Restricted Stocks corporate action observations

- Date: 2026-12-13
- Status: Implemented; live service and independent onchain qualification remain open.
- Base: cc86f0a7f01d6c8e51126c37f2cbed46ec6ef11e.

## References

Official Base documentation reviewed 2026-12-13:
- https://docs.base.org/sdks/tokenized-stocks/api-reference/list-corporate-actions
- https://docs.base.org/sdks/tokenized-stocks/api-reference/get-corporate-action
- https://docs.base.org/sdks/tokenized-stocks/overview

## Decision

Add passive decodeCorporateActions and decodeCorporateAction to the existing Stocks owner. The list accepts an optional independent Base mainnet contract/ticker filter and preserves the reported page order and opaque continuation token. Validate canonical lowercase UUID-shaped action IDs and exact official API URI ending in that ID; reject duplicate action IDs and mismatched selected tokens. The local limit is 100 rows and 256 KiB body, not the maximum supported by the service. Default-empty object and explicit empty list are supported. No pagination traversal or independent verification of ordering across pages.

Detail requires independently selected action UUID and token contract/ticker. Distinguish opaque announcement event IDs from action UUIDs. Only Announced and Applied states are accepted; unknown/unspecified states fail closed. Applied timestamp must be present only for Applied and not precede first announcement. Normalize neither the already normalized multiplier values nor their exact JSON number lexemes; omitted values remain unknown, including default-valued scalar omissions. Reject applied-only multiplier and execution metadata in Announced state. Execution transaction hash and block number must occur together if reported. This local profile is deliberately restrictive and does not independently infer application or execution from clock time.

Require a nonempty history of at most 64 announcements, bounded ASCII IDs/descriptions, nonzero 32-byte transaction hashes, canonical uint64 decimal-string block numbers and validated Gregorian UTC timestamps. Check nondecreasing block numbers and timestamps, compare fractional timestamps with zero padding to nanosecond precision, require first timestamp to match the summary, and compare the optional first transaction hash against the first entry. Event IDs are preserved as opaque text; they need not be unique. This is structural and internal correlation, not chain provenance, canonicality, receipt/log verification or proof of economic effects. The exact official URI, lowercase UUID and ASCII profile can reject other legitimate service representations.

No transport, automatic URI following, scheduling, share or balance adjustment, dividend calculation, execution or external dependency. Existing API layouts are retained. Synthetic tests exercise identity, status, timestamp ordering and equivalent fractional spellings, duplicate summaries, exact numeric spelling, history consistency and uint64 bounds. Live service, actual multiplier state, other platforms and complete manual engineering-authority audit remain open.

Executed: Clang 23 RPC+Keccak 205/205, actual architecture, install and standalone Stocks consumer 11/11 (session eab661be-fab5-45b9-b1fb-f8382d8a96cb exit 0); targeted ASan/UBSan 11/11 (session 585dbb1c-2f0d-4bcf-909d-26edd80860d0 exit 0; leak detection disabled). Lexical architecture, pinned source layout and diff checks PASS.
