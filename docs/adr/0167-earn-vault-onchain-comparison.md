# ADR-0167: Compare reported Earn vault values with explicit ERC-4626 reads

- Date: 2026-12-14
- Base: 8b2d7ed
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Implemented; consolidated server regression 33/33 and actual architecture checks passed. Independent live deployment/RPC qualification remains open.

## Context and decision

The official Base Earn Get Vault guide (https://docs.base.org/sdks/base-earn/api-reference/get-vault, reviewed 2026-12-14) describes Morpho totalAssets, totalSupply and sharePrice, with unavailable fields distinct from zero. ERC-4626 (https://eips.ethereum.org/EIPS/eip-4626) standardizes asset, totalAssets and convertToAssets; ERC-20 represents vault shares. Implement an explicitly selected Morpho/Base-mainnet read profile, not a universal vault or Upshift adapter. Reuse Earn's independent VaultPolicy, Contract/ABI, ERC20 amount and precision decoding and BaseFinality block identity. No implicit discovery or deployment trust.

prepareVaultRead produces exactly six owned calls: asset(), asset decimals(), vault decimals(), totalAssets(), totalSupply(), convertToAssets(10^shareDecimals). Share precision is bounded at 77 to keep the whole-share argument representable in uint256. confirmVaultRead checks exact ordered method, target, chain, calldata and block identity for every associated successful reply before strict decoding. Reject a wrong underlying token or precision. No inferred balances, lossy arithmetic or fallback. compareVaultRead independently decodes the reported vault through existing identity correlation and reports equal/different/unavailable for each of the three quantities, preserving both sets of values. The HTTP response does not establish a common block or necessarily identical price semantics; difference is not proof of provider error and equality is not independent verification of the API. convertToAssets is not a fee-inclusive redemption quote or a guarantee of withdrawability. Caller authenticates provider, canonical block, deployed code and response association. No RPC dispatch, state mutation, wallet, signing, approval or financial advice.

Existing public layouts and read HTTP/HTTPS APIs unchanged; explicit edges from Earn to existing ABI/Contract/ERC20/BaseFinality owners, no new third-party dependency. Rebuild importers of the module. Tests compare exact selectors and argument bytes, all six result values, missing/different/equal reported data, mismatched block/call/identity/precision, invalid policy and malformed reply. Independent live deployment, actual EVM execution and RPC acquisition remain open. No hosted CI.
