# ADR-0174: Live Base Earn service-to-chain vault comparison

- Date: 2026-12-14
- Base: b917345
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Installed public comparison PASS 1/1; quantity agreement is partial.

Extend the existing separately opt-in public EarnRpc consumer, preserving its
standalone onchain mode. Select the fixed Morpho vault ID, vault/share address,
underlying Base USDC and both decimal precisions from the separately published
Get Vault example at https://docs.base.org/sdks/base-earn/api-reference/get-vault
and List Vaults reference at https://docs.base.org/sdks/base-earn/api-reference/list-vaults
(reviewed 2026-12-14). The policy is fixed before fetching data; documentation is
a service-published reference, not independently audited deployment provenance.

Request one bounded Get Vault JSON response through the existing installed
HTTPS HTTP adapter and validate media type, status, identity and presence of
all three reported quantities. Use the existing EarnRpc createComparison
factory with the owned response and an independently acquired provider-reported
finalized Base mainnet block. One shared 45-second deadline; no automatic
retry, fallback, credential, wallet, payment, signing or transaction. Preserve
the exact read-only correlation and strict ABI semantics. Compare quantities
without assuming they share the same timestamp or economic interpretation.
A difference is a reported observation, not necessarily a service defect.

Executed on the server: Clang 23 installed consumer rebuilt; comparison CTest
PASS 1/1 (1.89 s), session d9d1a691-2918-44c0-96d5-83a3151a8089 exit 0.
At finalized block 70221238, total supply agreed; total assets and share price
differed. This qualifies the real HTTP/RPC comparison path, not synchronized
data accuracy, economic safety or independent deployment provenance.
No production code or dependency change, no hosted CI. Existing successful
live tests were not repeated. Full P08 acceptance remains open.
