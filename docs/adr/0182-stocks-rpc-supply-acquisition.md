# ADR-0182: Caller-driven Stocks RPC supply acquisition

- Date: 2026-12-14
- Base: 7572017
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Targeted Clang build and CTests PASS 4/4; affected compiler/codemodel and lexical checks PASS; installed and live qualification open.

## Decision

Add optional onchain.base.stocks.rpc / OnchainBaseSdk::StocksRpc in the
existing RPC profile. Reuse the two-call plan and strict result correlation
of ADR-0181. SupplyReadSession owns the selected token and precision,
the plan, absolute deadline/cancellation options and optional decoded
API observation with its exactly scaled atomic supply. Decode and scale
before dispatch, so invalid associated service data cannot cause RPC I/O.

Read chain identity, the selected height's header, decimals() and
totalSupply() with EIP-1898 blockHash/requireCanonical, then the unchanged
header at that height. Verify exact chain, word length and block/parent
identity; the shared passive correlation validates ABI precision and supply.
At most five sequential requests. Return an owning chain observation or
a comparison with exact equality, not a synchronized economic conclusion.

The caller owns and authenticates provider, deployment, selected canonical
block and HTTP response association. Borrow the RPC client exclusively;
serialize advance and callback execution. Shared pending state survives
session destruction, and the caller must drain accepted I/O. No automatic
retry, block discovery, credentials, signing, trading or writes. Existing
provider abstractions and DTOs unchanged. No new external dependency.
Register component, install/export, sanitizer options, architecture edges,
and standalone provider-neutral consumer.

## Verification scope

Exercise exact five-request scripted success, equal/different comparison,
wrong chain, malformed word, changed parent, wrong precision, reply ID
mismatch, pre-I/O invalid service response, cancellation and abandoned
callback. Check the affected server build, lexical architecture and
compiler scan against the manifest and pinned formatting. Record actual
evidence separately. No live acquisition or full platform qualification
inferred from scripted tests.
