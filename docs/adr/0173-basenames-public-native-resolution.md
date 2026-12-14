# ADR-0173: Public native Basenames resolution qualification

- Date: 2026-12-14
- Base: e763489
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Installed live consumer PASS 1/1; native forward and standalone registrar correlation at Base mainnet block 70221238.

## Decision

Add a separately opt-in live consumer alongside the existing installed
Basenames EVM fixture, using the existing BasenamesResolverRpc, Keccak,
EventsRpc and Https components. No production code or dependency change.
Use the public documentation example jesse.base.eth and the published
Base mainnet registry 0xb94704422c2a1e396835a571837aa5ae53285a95.
Allow the published legacy resolver and upgradeable resolver proxy only.
Use the published ENSIP-19 L2 reverse registrar
0x0000000000D8e504002cC26E3Ec46D81971C1664 for the explicit standalone
registrar path, not the legacy Basenames registrar.

References reviewed 2026-12-14:
- https://github.com/base/basenames (Base mainnet registry and resolvers)
- https://docs.ens.domains/resolvers/ccip-read/ (public example name)
- https://docs.ens.domains/ensip/19/ (chain-specific reverse registrar)
- https://docs.ens.domains/registry/reverse/ (published deployment reference)

Use mainnet.base.org, TLS with system trust, one shared 60-second deadline,
one chain ID and finalized header preflight. Native namehash, registry and
forward address reads at the selected block, followed by the composed
standalone reverse registrar and forward correlation at that same block.
Each existing read session checks chain, uses EIP-1898 and rechecks height
and block hash. Require nonempty native address, published resolver,
matching public name and exact same account and block; at most seventeen
application RPC requests. No fallback, CCIP gateway, Universal Resolver,
wallet access, signing or transactions. Do not log the resolved account.
No default live tests or hosted CI. This is an observed public record
association, not authentication or proof of real-world identity or
independent deployment trust. The account is discovered by the initial
forward lookup, not an independently pinned expected account. Native
ASCII-only resolution is not full ENSIP-15 normalization or ENSv2
resolution qualification. Record actual observed results separately.
