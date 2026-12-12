# ADR-0053: ERC-721 And ERC-1155 Call Preparation

- Status: Accepted for bounded development
- Date: 2026-12-12
- Scope: P04 second implementation increment

## Context

The passive Contract and ERC-20 layer establishes selector-prefixed owning calls and strict scalar result decoding. NFT standards add distinct ownership/approval semantics and, for ERC-1155, nested dynamic arrays and batch operations. They should not be folded into the ERC-20 module or generic ABI codec.

## Decision

Add independent project-owned modules:

- `onchain.evm.contract.erc721` prepares balance/owner/approval reads; transferFrom and both safeTransferFrom overloads; token and operator approvals; optional name/symbol/tokenURI; and ERC-165 supportsInterface. Result decoding is strict for uint256, address, bool and UTF-8 ABI strings.
- `onchain.evm.contract.erc1155` prepares balanceOf and balanceOfBatch, operator approval reads/writes, safeTransferFrom and safeBatchTransferFrom, optional uri, and ERC-165 supportsInterface. It uses the existing ABI aggregate codec for dynamic arrays and bytes and decodes bounded uint256 result arrays.

ERC-1155 batch inputs must have matching lengths and are capped at 1,024 elements; decoded batch balances use the same cap. Dynamic byte inputs are checked against the existing ABI maximum before copying, and the aggregate encoder enforces the final encoded tuple limit. Token IDs and quantities remain exact UInt256 values. Array order and duplicate IDs are preserved; no implicit sorting, deduplication, decimal conversion or floating point is introduced.

## Authority And Safety Boundary

These APIs only assemble calldata and decode ABI return bytes. They do not query contracts, authenticate token identity or deployed code, verify chain authenticity, check ownership/authorization/approval, simulate, submit, or establish execution/finality. A decoded false remains false, not success. URI/name/symbol values are returned as canonical strings without network resolution or fallback. Approval calls encode exactly the requested state and do not decide whether that approval is safe.

## Alternatives

- Merge NFT methods into ERC-20: rejected because the standards have different semantics and dynamic batch behavior.
- Add NFT-specific array codecs: rejected because the existing bounded ABI aggregate codec already owns canonical nested tuple/array encoding.
- Add a general unbounded batch interface: rejected in favor of an explicit 1,024-item cap consistent with the SDK's bounded-input policy.
- Perform RPC or transaction submission in these modules: rejected to preserve the offline composition boundary.

## Consequences

The installed package gains `OnchainBaseSdk::Erc721` and `OnchainBaseSdk::Erc1155`. Erc721 depends on Contract, Core and ABI; Erc1155 additionally depends on AbiAggregate. Both are additive default components. Golden selector/word fixtures, strict result tests, batch and dynamic-byte limits, actual/negative architecture graph checks and independent installed consumers cover this increment.

All 17 ERC-721/ERC-1155 function selectors were independently confirmed with pinned Foundry Cast 1.7.1 in a network-none container. This is selector confirmation, not live contract execution. ABI JSON binding generation and isolated deployed-contract integration remain outstanding P04 work.

References: [EIP-721](https://eips.ethereum.org/EIPS/eip-721), [EIP-1155](https://eips.ethereum.org/EIPS/eip-1155), [EIP-165](https://eips.ethereum.org/Eips/eip-165). See VERIFICATION.md for build/test evidence.
