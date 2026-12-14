# EarnRpc standalone qualification

This consumer requests only the installed EarnRpc component. It builds the
scripted tests from the repository and optionally an independent EVM consumer.

```sh
cmake -S tests/consumer/earn-rpc -B build/earn-rpc-consumer \
  -G Ninja -DCMAKE_CXX_COMPILER=clang++ \
  -DCMAKE_PREFIX_PATH=/path/to/sdk-prefix \
  -DOnchainBaseSdk_BOOST_JSON_PREFIX=/path/to/boost-prefix \
  -DONCHAIN_RUN_ISOLATED_EARN_EVM=ON
cmake --build build/earn-rpc-consumer
ctest --test-dir build/earn-rpc-consumer --output-on-failure
```

The optional EVM case requires the existing digest-pinned Foundry container
from docs/LOCAL_EVM.md, already cached. The node has network none, no ports or
unlocked accounts; its chain ID 8453 is a local synthetic identity, not Base
mainnet. Only the supervisor installs two synthetic runtimes and mines fixture
blocks. SDK requests are compared to independently fixed methods, targets,
selectors, arguments and block hashes before any relay. The fixture runs
vault, wallet position, comparison, zero balance, and actual replacement
block rejection. No transactions are signed or submitted, no funds, production
provider, credentials, or public network. The Solidity fixture deliberately
implements only the read methods under qualification; it is neither a full
ERC-4626 implementation nor an actual Morpho deployment.

Reproduce the committed ABI and runtime artifact with the pinned local solcjs
0.8.30 compiler using compile_fixture.py; compare the resulting JSON against
tests/fixtures/contracts/TestEarnVault.json. The runner checks source and
runtime digests and actual onchain runtime bytes, not independent compiler
provenance. The synthetic API response is not service qualification.
