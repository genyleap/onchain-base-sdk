# ADR-0059: Passive version-aware Base GasPriceOracle bindings

- Status: Implemented; qualification recorded in VERIFICATION.md
- Date: 2026-12-12
- Scope: P05 local preparation and strict fee result decoding

## Decision

Add `onchain.base.gas_price_oracle` (`OnchainBaseSdk::BaseOracle`) with dependencies on Core, Abi and Contract. Target only Base Mainnet (8453) and Base Sepolia (84532) at the standard OP Stack GasPriceOracle predeploy 0x420000000000000000000000000000000000000F.

| Function | Selector | Minimum method profile |
|---|---|---|
| getL1Fee(bytes) | 49948e0e | Bedrock |
| getL1FeeUpperBound(uint256) | f1c7a58b | Fjord |
| getOperatorFee(uint256) | 275aedd2 | Isthmus |

Profiles denote caller-selected method availability, not exact active fork, oracle implementation identity, activation proof or fee formula. Later compatible forks can use the corresponding capability profile only after the caller verifies compatibility. No fallback to zero on unavailable methods. Reject unknown chains and profile values. Nonempty unsigned transaction input is bounded at 128 KiB before copying; this is a local resource policy, not a protocol maximum. The caller is responsible for supplying correct unsigned serialized transaction bytes. Size-based upper-bound estimates are not guaranteed caps. Strict result decoding accepts exactly one uint256 word. Calls own their data and have no I/O, signing, submission or authorization authority.

## Specification references

- https://specs.optimism.io/protocol/predeploys.html
- https://specs.optimism.io/protocol/fjord/predeploys.html
- https://specs.optimism.io/protocol/isthmus/predeploys.html

Selector constants were cross-checked using the repository's ABI code generator. Golden vectors test dynamic offset/length/padding, fixed words, target address/chain, input ownership, version and chain rejections, input budgets, and strict return length.

## Follow-up

Add explicit block-pinned read orchestration and qualify against deployed oracle observations. No live oracle or release qualification claimed by this increment.
