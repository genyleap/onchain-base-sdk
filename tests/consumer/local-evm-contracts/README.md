# Isolated ERC-721 / ERC-1155 EVM integration

This opt-in consumer verifies the installed ERC-721 and ERC-1155 modules against a real local EVM execution path.

The runner starts the repository's pinned Foundry/Anvil image with no network, a read-only root filesystem, dropped capabilities, an unprivileged UID, resource limits and no published ports. It deploys a tiny selector-and-calldata-size dispatcher contract using Anvil's local unlocked account. Each test installs a bounded response for one selector and expected calldata length, then uses `eth_call`. A selector or calldata-size mismatch reverts in the EVM. The C++ consumer decodes the returned ABI words, booleans, strings and dynamic uint256 arrays with the SDK.

No public RPC, wallet, external provider or internet access is used. The dispatcher returns fixed fixtures; it is not an implementation of ERC-721 or ERC-1155 storage/authorization semantics. Existing golden-vector tests remain authoritative for exact argument words and dynamic offsets. This fixture checks that prepared calls and result decoders compose correctly with an executing EVM.

## Build and run

Install the SDK first, then configure this directory with that prefix:

```sh
cmake -S tests/consumer/local-evm-contracts -B build/local-evm-contracts \
  -G Ninja -DCMAKE_CXX_COMPILER=clang++ \
  -DCMAKE_PREFIX_PATH=/path/to/onchain-base-sdk-prefix \
  -DONCHAIN_RUN_ISOLATED_EVM=ON
cmake --build build/local-evm-contracts
ctest --test-dir build/local-evm-contracts --output-on-failure
```

Docker must already have the exact pinned Foundry image available locally; the runner uses `--pull never` and the container has `--network none`.
