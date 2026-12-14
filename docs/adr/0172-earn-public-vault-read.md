# ADR-0172: Opt-in public Morpho vault read qualification

- Date: 2026-12-14
- Base: 6ff84ee
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Installed public consumer PASS 1/1, actual Base mainnet read at block 70219358 (ADR-0172 evidence in VERIFICATION.md).

## Decision

Extend the existing installed public-catalog consumer project with a separately
opt-in, fixed-target read-only executable requesting EarnRpc and Https. Do not
modify production code, enable public access in the default SDK suite, discover
a wallet, or add a dependency. Independently select the documented Base Morpho
Vault V2 example Gauntlet USDC Prime (8453,
0x050cE30b927Da55177A4914EC73480238BAD56f0), underlying Base USDC
0x833589fCD6eDb6E08f4c7C32D4f71b54bdA02913 and precisions 6/18.
The policy UUID is a local test label, not a Base Earn catalog identifier.
The selection is for interface interoperability only, not a recommendation.

Reference identity sources reviewed 2026-12-14:
- https://docs.morpho.org/api/ (provider-published Base vault example)
- https://www.bitpont.com/earn/base/ (independent vault/asset association)
- https://www.bitpont.com/swap/base/usdc/0x050ce30b927da55177a4914ec73480238bad56f0/ (independent token precision labels)
- https://docs.base.org/base-chain/api-reference/ethereum-json-rpc-api/eth_getTransactionCount
  (official mainnet RPC hostname), and eth_chainId reference (8453).

The consumer selects mainnet.base.org with the existing installed TLS/DNS
adapter and system trust roots. One shared 45-second deadline. Read chain
identity and finalized header, then execute the existing nine-read
VaultReadSession (chain, selected height, six canonical block-hash calls,
unchanged header/parent). Require the independent asset and decimal policy
and a complete terminal result. At most eleven application RPC requests, no
fallback, application retry, credentials, wallet balance, signing, transaction
or financial action. Log public block and aggregate quantities or typed
failure categories only; no response bodies. The CTest is opt-in and bounded.

A successful observation establishes actual ABI interoperability for this
particular selected deployment and provider at the observed historical block,
not independent consensus finality, audited bytecode provenance, full ERC-4626
conformance, solvency, current Base Earn service membership or economic trust.
A failure is recorded without broadening the target or relaxing validation.
No hosted CI. Other P08/P09 gates remain unchanged.
