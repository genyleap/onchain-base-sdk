# ADR-0126: Stocks metadata and cached prospectus references

- Date: 2026-12-13
- Status: Implemented; live service and document authenticity remain open.
- Base: 6c89d817341412173530d19d6d24c09be865cef2.

## References

Official Base documentation retrieved 2026-12-13:
- https://docs.base.org/sdks/tokenized-stocks/api-reference/get-token-metadata
- https://docs.base.org/sdks/tokenized-stocks/api-reference/list-cached-prospectuses
- https://docs.base.org/sdks/tokenized-stocks/api-reference/get-token-prospectus
- https://docs.base.org/sdks/tokenized-stocks/api-reference/get-token-icon

## Decision

Add passive decodeMetadata with independent Base mainnet token contract and case-insensitive ticker policy. Require matching address and ticker, bounded name, optional description, ADGM ISIN syntax and stable API links. Restrict tickers to ASCII alphanumerics, dots and hyphens with alphanumeric ends, no consecutive dots, maximum 32 characters. Match the exact official image and prospectus API route and ticker, with or without its documented extension. Do not equate a stable link with a cached file. The restricted ASCII description and name profile can reject valid service Unicode.

Add decodeProspectuses for the documented cache list, preserving uppercase ticker, optional underlying ISIN, primary/supplementary document type, valid Gregorian approval date and direct document URL. Accept an empty default object or explicit empty array; neither establishes ineligibility or lack of an approved document. Limit to 256 entries, 32 documents per entry and the existing 256 KiB body cap. Reject repeated tickers and repeated URLs within a ticker. Preserve reported order rather than infer which document is legally applicable.

The local document-reference profile accepts only HTTPS URLs beneath the documented www.adgm.com prospectus directory, with simple ASCII path segments and lowercase .pdf extension, no encoded paths, query, fragment or traversal segments. Other legitimate URL forms may be rejected. These are passive references, not permission to fetch or proof of document authenticity, approval, content type, freshness, or safe redirect destinations. No HTTP redirect, download, PDF processing, browser launch, trade, custody or other financial action is implemented. No new dependencies and no change to existing catalog layout.

## Verification scope

Synthetic tests cover ownership, case-insensitive dotted ticker, address and ticker mismatches, stable-route mismatches, optional data, cache emptiness, underlying ISIN distinction, leap dates, document kinds, duplicate records and URL restrictions. See VERIFICATION.md for executed evidence. Corporate actions, live service, document download/redirect handling, independent document provenance and full manual authority audit remain open.

Executed: Clang 23 RPC+Keccak 203/203, actual architecture, install and standalone Stocks consumer 9/9 (session 21a8ac24-486b-42fe-9e93-1a167d7e0390 exit 0); targeted ASan/UBSan 9/9 (session e6b275df-863c-4218-9de3-7bd4200e8ffa exit 0; leak detection disabled). Lexical architecture, pinned source layout and diff checks PASS.
