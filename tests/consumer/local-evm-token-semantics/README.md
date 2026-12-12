# Isolated ERC-20 / ERC-721 / ERC-1155 semantic integration

This opt-in installed-consumer test deploys deterministic token fixtures to the repository's pinned, network-disabled Anvil container. Both profiles use the pinned OpenZeppelin ERC-20 fixture. The default NFT profile uses self-contained minimal contracts. Configure with `-DONCHAIN_TEST_OPENZEPPELIN=ON` in a separate build directory to use the thin wrappers around OpenZeppelin Contracts 5.2.0. Both profiles generate C++ bindings from their own compiled ABI and execute the same state, authorization, event and receiver checks.

The tests exercise actual EVM storage and authorization behavior:

- ERC-20: constructor mint, supply/balances/allowance, metadata, approval, direct and delegated transfers, allowance consumption/revocation, zero transfer, insufficient allowance/balance reverts, state preservation and exact Transfer/Approval logs.
- ERC-721: constructor mint, balance/owner reads, getApproved, operator approvals, approve, transferFrom by an approved address, safeTransferFrom by an approved operator (both overloads), approval clearing, metadata (name, symbol, tokenURI) and ERC-165.
- ERC-1155: constructor mints, balanceOf, dynamic balanceOfBatch, operator approvals, single safe transfer, batch safe transfer, URI and ERC-165.
- Negative transactions: unauthorized ERC-721 transfer, unauthorized ERC-1155 transfer and an authorized ERC-1155 transfer exceeding the available balance must revert.

The C++ consumer uses the SDK's handwritten ERC-20/ERC-721/ERC-1155 modules to prepare calls and decode results. It also compiles bindings generated from each Solidity artifact's ABI, compares generated and handwritten calldata, and exercises generated result decoders against actual contract return bytes.

## Reproducible contract artifacts

TestERC721.sol and TestERC1155.sol are compiled with solc 0.8.30, optimizer enabled (200 runs), Cancun EVM target and metadata bytecode hash disabled. The checked-in JSON artifacts contain ABI, creation/runtime bytecode, compiler settings, the source SHA-256 and creation/runtime bytecode SHA-256 digests. The runner verifies compiler settings and all three hashes before deployment. No Solidity compiler or npm dependency is needed at test runtime. To regenerate the artifacts, install the pinned npm package and run the repository script: `npm install --prefix build/solc-toolchain --no-save --ignore-scripts solc@0.8.30 @openzeppelin/contracts@5.2.0` followed by `python3 scripts/compile_test_contract_fixtures.py --solcjs build/solc-toolchain/node_modules/solc/solc.js`. The OpenZeppelin source digest is pinned during regeneration and recorded in the artifacts. The upstream MIT license from the v5.2.0 tag is included at `tests/fixtures/contracts/OpenZeppelin-LICENSE.txt`. Neither solc nor OpenZeppelin is a runtime SDK dependency.

The fixtures emit the core ERC-721 Transfer/Approval/ApprovalForAll and ERC-1155 TransferSingle/TransferBatch/ApprovalForAll events; the runner checks exact event topics, indexed topics and non-indexed data against the prepared transaction calldata, and confirms reverted writes have no logs. Accepting and rejecting receiver fixtures exercise ERC-721 onERC721Received plus ERC-1155 single/batch receiver callbacks, including state rollback on invalid receiver selectors. The contracts are not production hardened: this is not a full EIP conformance suite or a production-token audit.

## Build and run

Install the SDK first, then configure this directory with that prefix:

```sh
cmake -S tests/consumer/local-evm-token-semantics -B build/local-evm-token-semantics \
  -G Ninja -DCMAKE_CXX_COMPILER=clang++ \
  -DCMAKE_PREFIX_PATH=/path/to/onchain-base-sdk-prefix \
  -DONCHAIN_RUN_ISOLATED_EVM=ON
cmake --build build/local-evm-token-semantics
ctest --test-dir build/local-evm-token-semantics --output-on-failure
```

Docker must already have the exact pinned Foundry image cached locally. The runner uses --pull never, --network none, a read-only root filesystem, no published ports, dropped capabilities, no-new-privileges and an unprivileged UID.
