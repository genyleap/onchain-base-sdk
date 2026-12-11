# Base Sepolia simulation smoke

This standalone installed-package consumer exercises `TransactionRpc`, `Https`
and `Keccak` together. It does not import the recovery adapter, WebSocket,
or any signing/custody implementation. Use an SDK installation built with
the corresponding explicitly enabled experimental profiles and pinned
provider prefixes.

```sh
cmake -S tests/consumer/base-sepolia-simulation -B build/sepolia-simulation-consumer \
  -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER=clang++-23 \
  -DCMAKE_PREFIX_PATH="$SDK_PREFIX" \
  -DOnchainBaseSdk_BOOST_JSON_PREFIX="$BOOST_PREFIX" \
  -DOnchainBaseSdk_HTTPS_BOOST_PREFIX="$BOOST_PREFIX" \
  -DOnchainBaseSdk_HTTPS_OPENSSL_PREFIX="$OPENSSL_PREFIX" \
  -DOnchainBaseSdk_KECCAK_PREFIX="$KECCAK_PREFIX"
cmake --build build/sepolia-simulation-consumer --parallel 1
ctest --test-dir build/sepolia-simulation-consumer --output-on-failure --no-tests=error
```

The default CTest entry is offline. Use `-DONCHAIN_SEPOLIA_SIMULATION_SANITIZERS=ON`
with a compatible toolchain and instrumented SDK to instrument the consumer itself. Explicitly enable the integration test
by reconfiguring the same build with `-DONCHAIN_RUN_LIVE_SEPOLIA_SIMULATION=ON`,
then run CTest with `-V`. This contacts only the fixed public
`https://sepolia.base.org` endpoint, validates the Base Sepolia chain and
observes a finalized block before simulating a zero-value call to the EVM
identity precompile (0x04). The known return data is exactly
`0x0012abff`. No credentials, approval, key material, signature, or network
write is involved. A provider error is a failed test, not permission to
fall back to an unpinned block. The observed block is provider-attested;
this test does not independently prove canonicality, full transaction validity,
or production readiness. The public endpoint may be unavailable or rate limited.

The smoke's Boost.JSON use is consumer-local, after the SDK's strict bounded
RPC envelope parser. It extracts block number and hash; it does not introduce
an SDK dependency or expose Boost types in the SDK interface.
