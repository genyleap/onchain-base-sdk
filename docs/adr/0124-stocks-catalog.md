# ADR-0124: Restricted Tokenized Stocks reference catalog

- Date: 2026-12-13
- Status: Implemented; live API and onchain provenance remain open.
- Base: d91479e27ed8734518a00c3ce9e868757a6719b9.

## Reference and decision

Reviewed official Base documentation on 2026-12-13:
- https://docs.base.org/sdks/tokenized-stocks/overview
- https://docs.base.org/sdks/tokenized-stocks/api-reference/list-tokenized-stocks

Add optional onchain.base.stocks / OnchainBaseSdk::Stocks in the existing RPC/JSON profile. Public reference catalog URL is https://api.coinbase.com/v1/tokenized-stocks. No network dispatch, wallet data, eligibility decision, trade or custody is implemented. The official service is read-only; listing is not evidence of eligibility or execution availability.

Decode one bounded HTTP 200 catalog page. Require nonzero token contract and bounded printable ASCII symbol/name. Reject duplicate contracts by binary address, but do not impose ticker uniqueness. Preserve independent stock ISIN and token ADGM ISIN with syntax-only checks, optional decimals, normalized token-unit supply, multiplier, NAV, timestamps and opaque paused-feature codes. Numeric reference values preserve nonnegative JSON numeric lexemes (including exponents) without conversion or arithmetic; the wire value is not a claim of source accuracy. Reject malformed present fields. Missing/default-omitted scalars, timestamps and arrays remain unknown rather than inferring zero, a usable NAV, or permission. Accept an empty object as the default-empty protobuf page; explicit empty tokens are also accepted. Missing tokens with additional fields is rejected in this restricted profile.

UTC timestamps accept whole seconds or 1-9 fractional digits with Gregorian date validation. Local bounds: 256 KiB body, 100 records, 64 unique unsigned feature codes per token, 1024-byte opaque continuation string, and the shared JSON parser limits. The server documents larger pages; the caller must select a compatible page size and preserve request parameters between pages. No automatic pagination. Icon and description are not projected. No claim of ISIN registration/check digit, legal ownership, freshness, chain identity or deployment authenticity. Existing Core and JSON owners are reused; no new external dependency.

## Verification

Synthetic cases cover ownership, distinct addresses with identical tickers, address normalization and duplicates, omitted versus explicit zero, precision beyond binary64, exponent preservation, date validation, malformed fields and bounds. See VERIFICATION.md for executed evidence. Live service, metadata, NAV feeds, protocol contracts, corporate actions, other platforms and full manual engineering-authority audit remain separate gates.

Executed: Clang 23 RPC+Keccak 198/198, actual architecture, install and standalone Stocks consumer 4/4 (session fb9c6ea8-afd1-4d4d-8eb0-5f8cffb7f272 exit 0); targeted ASan/UBSan 4/4 (session 9c543d0e-e562-4f4d-b5e7-8bad5d322d02 exit 0; leak detection disabled). Lexical architecture, pinned source layout and diff checks PASS.
