# Installed Events/WSS recovery fixture

This independent installed consumer requests only EventsRpc, BaseDenim and Wss. It exercises the actual SDK WebSocket transport and typed block reader over local TLS with controlled EVM-shaped RPC responses. It does not contact a public provider or execute an EVM.

Configure using the approved toolchain and explicit installed prefixes:

```sh
cmake -S tests/consumer/events-wss -B build/events-wss-consumer -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER=<approved-compiler> \
  -DCMAKE_PREFIX_PATH=<installed-network-sdk-prefix> \
  -DOnchainBaseSdk_BOOST_JSON_PREFIX=<boost-prefix> \
  -DOnchainBaseSdk_HTTPS_BOOST_PREFIX=<boost-prefix> \
  -DOnchainBaseSdk_HTTPS_OPENSSL_PREFIX=<openssl-prefix>
cmake --build build/events-wss-consumer --parallel 2
ctest --test-dir build/events-wss-consumer --output-on-failure --no-tests=error
```

Use an independently instrumented installed SDK prefix and `-DONCHAIN_FIXTURE_SANITIZERS=ON` for the ASan/UBSan profile. Hosted HTTPS diagnostics call this path explicitly.

Three existing deterministic scenarios: gap/replay after actual peer TCP loss and a new subscription; replacement branch/reorg; changed canonical header at final read recheck. Read-only BlockReadSession uses a test-only multiplexer selecting a fresh loopback WssTransport peer per request. All four request wires are checked independently, including exact block hash and height. The cursor remains interrupted until recovery; duplicate replay is recognized and stale subscription IDs fail closed. Each connection has its own test CA and no external network route. Test certificates are cleaned by the shared fixture.

The Denim scenario additionally consumes real local TLS subscription notifications with exact millisecond metadata, disconnects the peer TCP connection, freezes the TimedCursor, reconnects, rewinds and replays independently supplied fixture headers, and rejects a stale subscription notification. It does not simulate independent live canonical state.

Scope: caller-driven replacement, bounded read/recovery, no implicit retries or automatic reconnect. The test oracle is a controlled provider and validates cursor state, not application effect durability, provider authenticity beyond TLS, end-to-end finality or live EVM execution. See the separate SQLite fixture for process-restart atomic effect/checkpoint evidence.
