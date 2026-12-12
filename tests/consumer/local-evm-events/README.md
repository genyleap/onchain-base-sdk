# Isolated Anvil event replay fixture

Opt-in standalone installed EventsRpc consumer. Requires the approved pinned Anvil image already cached on the test host, Docker and Python 3. No public endpoint, automatic image pull, production data mount or credentials. See [LOCAL_EVM.md](../../../docs/LOCAL_EVM.md).

Configure against an installed RPC SDK prefix using the approved C++26 compiler:

```sh
cmake -S tests/consumer/local-evm-events -B build/local-evm-events -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER=<approved-compiler> \
  -DCMAKE_PREFIX_PATH=<installed-prefix> \
  -DOnchainBaseSdk_BOOST_JSON_PREFIX=<boost-prefix> \
  -DONCHAIN_RUN_ISOLATED_EVM=ON
cmake --build build/local-evm-events --parallel 2
ctest --test-dir build/local-evm-events --verbose --no-tests=error
```

For ASan/UBSan use the instrumented installed SDK prefix and ONCHAIN_FIXTURE_SANITIZERS=ON. The harness creates a fresh uniquely named container, network none, read-only root, nonroot user, no published ports, dropped capabilities and resource limits, verifies isolation and stops its own container in finally. Only explicit test-local RPC methods are used; SDK requests are restricted to four read methods. Cast runs inside the container and the bridge wraps actual RPC results with the SDK's string request ID. The bridge is caller-polled but blocks in poll, a test-only stdio boundary under external deadlines, not a production asynchronous transport. A deliberately dropped actual reply models interrupted delivery, not actual socket interruption. Real LOG0 transactions on two replacement branches, receipt rollback and exact SDK reads, checkpoint round-trip, explicit recovery and duplicate replay are verified. The fixture now sends exact SDK checkpoint transitions to a test-only Python SQLite adapter using a disposable database, DELETE journaling and synchronous=FULL. It independently encodes checkpoint bytes from actual node headers and receipt log identities, compares the entire expected checkpoint and effect rows, applies or reverses event identities and updates the checkpoint in one transaction, and verifies integrity. Each load opens a new database connection. A committed rollback deliberately returns an unknown outcome; the SDK must freeze, reload authoritative state, attest the retained anchor, replay the replacement branch and suppress duplicates. Four atomic commits and three reloads are required; duplicate writes fail the fixture. Python's SQLite adapter is test-only, not a production application store. The fixture also opens a real plain-WebSocket log subscription using the pinned image's Cast client before each branch's transaction is mined. Container-local timeout terminates the client; exact transaction and block hashes must match the actual receipt, and both clients must exit with timeout status 124. A fresh subscription observes the replacement branch. The SDK still uses the test-only Cast HTTP read bridge and injected delivery failure; its native WSS connection is not directly connected to Anvil. Combined process-crash testing is not established here.
