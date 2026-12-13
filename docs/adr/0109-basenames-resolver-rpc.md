# ADR-0109: Block-correlated native Basenames RPC reads

- Date: 2026-12-13
- Status: Implemented; multi-record resolution and P08 acceptance remain open.
- Scope: V3 additive optional RPC component at base 9c06cb0484e539ac844e4832870fa760e5379e48.
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af.

## Decision

Add onchain.identity.basenames.resolver.rpc / OnchainBaseSdk::BasenamesResolverRpc to the existing experimental RPC profile. Compose the passive resolver contract from ADR-0108 and the existing correlated RPC client/codec and transport. Follow the established oracle read-session lifecycle without modifying the oracle API or adding a generalized dispatch layer.

The caller selects a nonzero block hash and height, an explicit registry/resolver destination, a node and one of three read-only methods. Reject unsupported chains, invalid method and zero destination through preparation before dispatch. Check eth_chainId, then call eth_call using EIP-1898 blockHash and requireCanonical, then recheck eth_getBlockByNumber at the specified height. Do not publish a record before the final hash/height check. Distinguish registry address, forward address and unverified reverse-name candidate as variant alternatives. Pending is distinct from absence inside the record. Bound raw result DATA to the largest supported ABI record and reject non-lowercase hexadecimal, wrong prefix, odd lengths and malformed ABI. Preserve typed failures.

Caller owns deployment authenticity, provider trust, the exclusive serialized execution context, client/transport lifetime and draining accepted I/O. A callback owns only its pending state. Use one absolute deadline and cancellation token. No implicit retry, latest-block fallback, transaction submission, wildcard or CCIP-read. The observation is not independent canonical-chain, finality, registry/resolver authenticity or primary-name proof. Multi-record forward confirmation and an independent isolated contract fixture remain separate gates. No new external dependency; this optional profile reuses its existing Boost.JSON codec backend, with no Qt or concrete crypto/transport provider added.

The bounded session follows the existing oracle composition rather than generalizing public interfaces prematurely. Layout checker initially misclassified a final braced member initializer as a declaration boundary; equivalent parenthesized copy initialization of transport options satisfied the formatter and lexical check without changing behavior. Scoped namespace review uses owning namespace and deliberate aliases. Complete engineering-authority audit and platform/optional-profile qualification remain open.

## Evidence

Clang 23 existing RPC profile: full configure/build, 168/168 CTests, actual and negative architecture checks and install succeeded (session 219af214-a7ea-4b88-989f-4bbcc0847f4e, exit 0). Scripted transport tests exercise exact request ID, chain, target, node, coin type and block-hash parameters for all three methods; wrong chain/header, invalid hexadecimal, remote failure, invalid method, cancellation and abandoned completion. They are not real EVM contract calls. Formatter/layout passed on all three changed C++ files. Additional verification is recorded in VERIFICATION.md.

Installed consumer 3/3 and targeted RPC ASan/UBSan 11/11 passed (session 2574569a-6fd2-4194-a885-bb000f6149e4 exit 0); leak detection disabled. Lexical architecture and pinned knowledge contract passed. Exact commands in VERIFICATION.md.
