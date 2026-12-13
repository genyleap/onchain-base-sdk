# ADR-0128: Owning Stocks read request plans

- Date: 2026-12-13
- Status: Implemented; transport and live qualification remain separate.
- Base: 3f66445718b36970f83cb74ef76a8f43fc7e3254.

## Decision

The official Base Tokenized Stocks API reference lists eight JSON GET routes and two document/icon routes. Reviewed List Tokenized Stocks, List Protocol Contract Addresses, List NAV Feed Addresses, Get Token Total Supply, Get Token Metadata, List Cached Prospectuses, List Corporate Actions and Get Corporate Action on 2026-12-13 (https://docs.base.org/sdks/tokenized-stocks/api-reference/list-tokenized-stocks and its API-reference navigation).

Add an owning passive ReadRequest plan for each of the eight JSON routes. Use the fixed Coinbase HTTPS origin and an origin-form target; retain independent chain, token, ticker and action identity in owned state. Correlate selects the correct existing decoder and its policy, returning a typed variant. The caller still owns actual response association and origin authentication. A scalar response is not independently bound to a token by the service.

Require explicit page size 1–100 and include-zero-supply selection for the catalog, and explicit page size and optional token filter for corporate actions. nextPage encodes an opaque printable cursor of 1–1024 bytes using RFC 3986 unreserved bytes and uppercase percent encoding. Preserve the original filters/page size, replace rather than append previous cursors, and bound the complete target to 2048 bytes. Empty cursor is terminal and not a request. Caller obtains the cursor from its associated preceding response; the plan does not establish cursor provenance or completeness of pagination. No automatic page traversal.

Only validated typed address, UUID and ticker path components are emitted. The plan performs no network I/O, retry, credential handling, redirect or document download; the two non-JSON endpoints remain unimplemented. No change to existing decoder layouts or target graph, and no new dependency.

## Verification

Synthetic request tests cover all eight routes and their typed decoders, owning input lifetimes, mismatched identity, cursor encoding and replacement, local target and page bounds, unsupported pagination and non-success HTTP status. Live schema/transport, document retrieval, deployment verification, other platforms and comprehensive authority audit remain open. See VERIFICATION.md for executed evidence.

Executed: Clang 23 RPC+Keccak 206/206, actual architecture, installation and standalone Stocks consumer 12/12 (session 02320fe9-a0ab-4513-b94e-f87ab996f3b5 exit 0); targeted ASan/UBSan 12/12 (session dc522625-0fa9-4a9b-ab9c-a46d3f6cc84c exit 0; leak detection disabled). Lexical architecture, pinned source layout and diff checks PASS. Initial CMake registration syntax error corrected before final verification.
