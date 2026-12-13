# ADR-0106: Basenames read-only reference baseline

- Date: 2026-12-13
- Status: Reference fixture verified; implementation proposed, P08 open.
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af.
- Scope: V0 reference/test-only increment at 9e213f6a69b0e479b57ff24a6156aac8dbb52d72.

## Reference evidence and decision

The pinned Base repository revision is [1809bbc998672880aaa27488eb38321af8552874](https://github.com/base/basenames/tree/1809bbc998672880aaa27488eb38321af8552874). Inspected README.md (blob 2958e83b208831ebf1858604212af3b7bd9a62c2), src/L2/ReverseRegistrar.sol (aaa88d158d4b22b8a559880c4af569ef32270c5d) and src/L2/L2Resolver.sol (5bde4e899400887d7b2b0f8dcaf97886d4bf9a13). The reference describes separate L1 cross-chain and native L2 registry/resolver paths, network-specific reverse registrars, and multiple resolver deployments including proxies. These are source observations, not verification of current deployed bytecode.

Use a distinct identity module for bounded local name preparation and namehash with the existing caller-selected Crypto KeccakProvider and Core Hash256. A restricted canonical ASCII subset may be implemented first; it must not claim full ENSIP-15 normalization. Full Unicode handling requires independent conformance evidence. The fixture contains synthetic names, not registered-name evidence; the testnet suffix is a candidate pending deployment-reference qualification. Do not infer account identity or SIWE session authority from name resolution.

Separate native Base read-only lookup from L1 Universal Resolver/CCIP-read. The first native lookup increment should compose existing ABI and Contract owners, then independently qualify explicit chain and registry/resolver configuration, block-correlated observations and distinct absent/error outcomes. Never silently substitute Ethereum mainnet records. ENSIP-19 derives separate reverse namespaces from coin types: Base 8453 -> 0x80002105 and Base Sepolia 84532 -> 0x80014a34. Confirm a reverse name by forward resolution for the same coin type and address before displaying it as primary. No implicit gateway requests, registration, signing, financial action or session issuance.

Alternatives rejected for the initial scope: embedding an unqualified Unicode normalizer; coupling the pure namehash algorithm to RPC; hardcoding a resolver proxy as a universally authoritative destination. Revisit after verified native read-only fixtures and deployment identity evidence.

## References

- https://docs.ens.domains/ensip/1/
- https://docs.ens.domains/ensip/15/
- https://docs.ens.domains/ensip/19/
- https://docs.ens.domains/ensip/23/

ERC-4361 source was also rechecked: ethereum/ERCs ERCS/erc-4361.md blob a2bd2284f7fded9e5bf7058ba2a1147605571ce7 matches ADR-0099. Retain the documented restricted SIWE profile until optional-field policy and independently reviewed use cases are specified; no claim of full grammar support.

## Verification and next gate

- `python3 -B tests/basenames_reference.py`: PASS 6/6 frozen namehash vectors reproduced by pinned Foundry Cast, network-disabled read-only containers, no image pull, no RPC or key use. The image is reused from the existing isolated EVM test helper. The vectors are independent inputs for future SDK tests, not a test of an SDK Namehash implementation.
- Existing GCC 16.2 neutral tree: `ctest --test-dir build/p09-gcc16-neutral --output-on-failure --no-tests=error`: PASS 100/100. No production code or build graph changed; no new configure/build.
- `python3 scripts/check-architecture.py architecture.json`: PASS lexical boundary.
- Pinned authority knowledge contract: `cmake -DAIMCPP_SOURCE_DIR=build/p09-pinned-authority -P build/p09-pinned-authority/tests/knowledge_contract.cmake` (absolute source path used): PASS.
- Python Crypto module unavailable; no installation was attempted, and the existing Cast oracle was used instead.

Next: load complete applicable pinned C++/module/build guides, implement the restricted namehash component using the existing provider boundary and test these vectors with the real Keccak adapter, explicit malformed-input/provider-failure cases, installed consumer and instrumented build. The complete engineering-authority audit, C++ implementation, full Unicode conformance, live deployment qualification and resolution remain unverified.
