# ADR-0052: Passive Contract Calls And ERC-20 Preparation

- Status: Accepted for bounded development
- Date: 2026-12-12
- Scope: P04 first implementation increment

## Context

The SDK already owns strict bounded ABI tuple/scalar encoding and the EVM transaction preparation boundary. Contract integrations need a small, deterministic layer that binds a caller-selected chain and contract address to ABI calldata without introducing RPC, signing, wallet or authorization behavior.

ERC-20 is the first useful standard contract surface. Its read selectors and write-call selectors can be prepared from the existing ABI value types; result decoding must retain strict canonical ABI validation.

## Decision

Introduce two project-owned C++ modules:

- `onchain.evm.contract` owns a passive `Target`, an owning `Call`, typed assembly failures and `bindCall`. It composes Core and ABI without performing I/O.
- `onchain.evm.contract.erc20` composes the generic contract call and ABI modules. It prepares `totalSupply`, `balanceOf`, `allowance`, `transfer`, `approve`, `transferFrom`, and optional `name`, `symbol`, `decimals` queries. It exposes strict decoders for uint256 results, boolean write simulations, uint8 decimals and UTF-8 metadata strings.

The call owns selector-prefixed calldata and copies the explicit target. ABI parameter bytes remain borrowed only during preparation. The generic binder rejects a zero chain ID, unaligned parameter tuples and parameter data above the existing ABI maximum. ERC-20 values use exact raw token units; no decimal conversion or floating point is introduced.

## Safety And Authority Boundary

These APIs only assemble and decode bytes. They do not establish deployed bytecode, token identity, chain authenticity, method support, token compliance, authorization, current allowance, transfer success, simulation success, mined execution or finality. `approve` prepares the exact caller-selected allowance and does not read or modify current allowance. A decoded `false` is a valid negative result. Empty or noncanonical boolean data is an ABI error. Optional metadata calls have no invented fallback.

Transaction simulation, approval, signing and submission remain separate existing boundaries and require explicit composition by the caller. No signer, key store, transport, RPC or new dependency is added.

## Alternatives

- Put ERC-20 selectors directly into the ABI module: rejected because token-standard semantics do not belong to the generic ABI codec.
- Make the contract module perform RPC: rejected because it would couple a reusable byte-preparation layer to transport and runtime policy.
- Generate bindings from ABI JSON in this increment: deferred; schema ingestion, generator output and validation require a separate bounded design and acceptance.
- Add ERC-721 and ERC-1155 in the same increment: deferred to later P04 slices so their distinct owner/operator, safe-transfer and batch semantics receive independent tests.

## Consequences

The installed package gains `OnchainBaseSdk::Contract` and `OnchainBaseSdk::Erc20` components. The build graph is additive and acyclic: Contract -> Core + ABI; Erc20 -> Contract + Core + ABI. Golden selector/word tests, malformed result tests, resource-boundary tests and an independent installed consumer cover this first slice.

Reference: EIP-20 (https://eips.ethereum.org/EIPS/eip-20). All nine selectors independently confirmed with pinned Cast 1.7.1 in network-none containers. See VERIFICATION.md for actual build/test evidence.

P04 remains in progress. ABI binding generation and ERC-721/ERC-1155 are not implemented by this decision. Security/provider provenance, broader platform qualification and release gates remain independent and unchanged.
