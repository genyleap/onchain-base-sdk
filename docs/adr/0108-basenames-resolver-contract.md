# ADR-0108: Native Basenames read-only call preparation

- Date: 2026-12-13
- Status: Implemented; native resolution and P08 acceptance remain open.
- Scope: V3 additive default component at base 90e148de17913f3ed305962eccf2e7dcc499fd72.
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af.

## Context and decision

Pinned Base Basenames L2Resolver.sol at 1809bbc998672880aaa27488eb38321af8552874 inherits ENS address and name profiles. ENSIP-19 (https://docs.ens.domains/ensip/19/) describes chain-specific coin types and forward confirmation of reverse names. The deployed registry/resolver code, inherited dependency revision and on-chain behavior have not been independently qualified here.

Add onchain.identity.basenames.resolver / OnchainBaseSdk::BasenamesResolver. Reuse ABI and Contract for passive owning call assembly and strict bounded result decoding. Reuse Core and the existing Basenames module: centralize chain-to-coin-type mapping in coinType and consume it for reverse-node names and forward address calls. The SDK accepts only Base 8453 and 84532, checks nonzero destinations, and relies on the caller for authoritative deployment/node inputs. A node is an exact opaque Hash256, not a proof of a valid name. No hardcoded deployment, concrete provider, RPC, transaction or registration API.

Use resolver(bytes32), addr(bytes32,uint256) and name(bytes32), with no client-side legacy ETH fallback or implicit wildcard/CCIP-read. Contract-internal fallback semantics are not asserted. Decode zero registry resolver as absent; decode empty dynamic address/name as absent. Reject non-20-byte or all-zero nonempty address records (explicit conservative SDK policy). Reject noncanonical ABI, malformed UTF-8 and names above 255 bytes (local raw candidate budget, not ENSIP-15). Keep decoded names unverified; caller must validate and confirm the forward lookup. Decode functions do not correlate RPC results with the original call. Typed failures distinguish local validation, ABI and call assembly. Allocation exceptions may propagate.

A transport-integrated resolver or generic automatic discovery was rejected for this increment: deployment identity and block-correlation evidence are not yet established. Revisit after isolated native registry/resolver fixtures. Public dependencies Core/ABI/Contract; private Basenames; transitively Crypto remains provider-independent. No changes to existing unrelated API/ABI. Scoped SYN-013 review uses owning namespaces, qualified exported types and selective aliases; formatter checks touched files only.

## Reference and verification

Pinned offline Foundry Cast from ADR-0106 confirmed selectors 0178b8bf, f1cb7e06, 691f3431 and both full forward calldata examples for fixture.base.eth node. Coin-type words terminate in 80002105 and 80014a34. Spot-checked ABI dynamic bytes/string encodings for synthetic address ending 0033 and fixture.base.eth. The SDK tests check exact calldata, target/chain, absence, invalid length/padding/UTF-8, zero address, unsupported chain and name limits. These are local fixtures, not deployed contract integration.

GCC 16.2 neutral full build, CTest 108/108, actual and negative graph gates and install passed (session 539edfb0-3561-4583-8f2b-cfb38586ef36, exit 0). Standalone installed consumer 4/4 passed. Pinned clang-format 18.1.3/layout 5 files passed. No complete engineering-authority manual audit, full optional profiles, non-Linux, live RPC, deployment verification, full normalization or primary-name confirmation.

Clang 23 ASan/UBSan targeted 9/9, including real Keccak Namehash and reverse-node regressions; installed consumer 4/4; session 3462ad97-9bd2-4131-9b49-370d38a729a1 exit 0. Leak detection disabled. Exact commands in VERIFICATION.md.
