# Isolated Anvil transaction lifecycle fixture

Opt-in installed SDK integration. Requires the already cached pinned Anvil image, Docker, Python 3 and an SDK installed with Journal, TransactionRpc, EventsRpc, Keccak and Secp256k1. No new production dependency. See [LOCAL_EVM.md](../../../docs/LOCAL_EVM.md).

Configure using explicit approved dependency prefixes:

```sh
cmake -S tests/consumer/local-evm-transactions -B build/local-evm-transactions -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER=<approved-compiler> \
  -DCMAKE_PREFIX_PATH=<installed-sdk-prefix> \
  -DOnchainBaseSdk_BOOST_JSON_PREFIX=<boost-prefix> \
  -DOnchainBaseSdk_SECP256K1_PREFIX=<secp256k1-prefix> \
  -DOnchainBaseSdk_KECCAK_PREFIX=<keccak-prefix> \
  -DONCHAIN_RUN_ISOLATED_EVM=ON
cmake --build build/local-evm-transactions --parallel 2
ctest --test-dir build/local-evm-transactions --verbose --no-tests=error
```

For instrumentation use an independently ASan/UBSan-built SDK and dependency prefixes, plus ONCHAIN_FIXTURE_SANITIZERS=ON. The fixture is opt-in, not a hosted default.

Each case creates a unique disposable network-disabled Anvil 1.7.1 node and private journal directory. The public scalar-one test identity is funded only in that node and is never suitable for real funds. Cast signs the SDK-approved digest inside the isolated container. The SDK uses its actual Keccak and secp256k1 recovery candidates to validate the signature and assemble the exact EIP-1559 envelope, following a real block-pinned identity-precompile simulation. The supervisor permits exactly one actual raw transaction submission only after a 129-byte journal reservation is present. Two cases consume the acknowledgement or deliberately discard it after the node accepts the transaction. Verify exact mined receipt, sender, type and nonce through actual read-only RPC; reopen the native journal and load the passive identity; block a fresh tracker with the same chain/sender/nonce before RPC. Revert the node snapshot, mine a different block at the same height, observe absent receipt and nonce zero, and require explicit replacement evidence to invalidate the prior inclusion. Another duplicate must remain blocked after reorg.

The SDK uses a shared test-only caller-polled stdio/Cast bridge, not the production TLS transport. The signer is a public deterministic test identity and not a production custody implementation. Dropped response models ambiguity after actual node acceptance, not an actual network disconnect. Reopening the journal occurs in the same process; independent process-death qualification is covered separately by journal-rpc tests with mocked dispatch. No physical power-loss, public chain write, independent finality proof, or release qualification. The temporary node and journal are removed after each case.
