# Isolated operator fee arithmetic integration

Opt-in installed BaseFees consumer. The test uses the existing digest-pinned,
network-none Anvil 1.7.1 harness and deploys a small arithmetic-only EVM
runtime on chain 31337. Compare each SDK result with actual EVM MUL/DIV/ADD
execution and independent Python integer arithmetic. Nine fixed input tuples
cover zero, constant-only, nonzero scalar, floor boundaries, divergent formulas
and maximum protocol-width operands (18 results). No public writes or
runtime SDK dependency. The test runtime is not the deployed OP Stack
GasPriceOracle or a consensus/refund implementation.

Configure with an existing installed SDK prefix and enable the opt-in test:

```sh
cmake -S tests/consumer/local-evm-operator-fees -B build/local-evm-operator-fees \
  -G Ninja -DCMAKE_CXX_COMPILER=clang++ \
  -DCMAKE_PREFIX_PATH=/path/to/sdk-prefix -DONCHAIN_RUN_ISOLATED_EVM=ON
cmake --build build/local-evm-operator-fees
ctest --test-dir build/local-evm-operator-fees --output-on-failure
```

Use an instrumented SDK prefix and ONCHAIN_FIXTURE_SANITIZERS=ON for ASan/UBSan
qualification. The pinned Docker image must already be available locally.
