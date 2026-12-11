# P02 — Network and RPC development exit review

Date: 2026-12-11. Authority: efea260e0e1412bf476f5b90ec66551ec159e6af.
Decision: functional development acceptance under the owner-approved gate split. Production release remains blocked.

The canonical P02 exit is bounded asynchronous HTTP/WS, JSON-RPC, fake transport tests and Base Sepolia read-only chain/balance integration. No scope waiver is required for this development acceptance.

| Criterion | Observed evidence |
|---|---|
| Asynchronous bounded transport and RPC | Transport, RpcCodec, RpcClient; scripted transport, exact ID correlation, canonical bounded JSON, typed failure/delivery and no implicit replay; 50,000 local RPC fuzz executions across revisions |
| HTTPS | Actual loopback TLS and framing, trust/hostname rejection, limits, cancellation, explicit system resolution |
| WebSocket | Actual loopback WSS one-shot and sequential persistent session, bounded text messages, normal/peer close, control frames and fragmentation; explicit SessionRouter with one pending response and 64 registered IDs |
| Integrated regression and imports | Commit 5843eff local normal network 61/61, all-profile ASan/UBSan 63/63 (leaks off), installed WSS 10/10, RPC/WSS 8/8, ordinary 1/1, actual/negative architecture and prefix gates; hosted baseline 48791275708 and network 150004689293 passed leak-enabled 61/61, HTTPS 6/6, WSS 10/10, RPC/WSS 8/8, RPC/HTTPS 5/5, ordinary 1/1 |
| Public read-only integration | Installed SDK consumer built with Clang 23.1.6, CMake 4.5.1; sessions f3487816-f856-4621-8bac-aa253820746d and 5bed629d-02cb-4b9b-9918-51c11faa657f both exited 0, explicit public HTTPS smoke twice succeeded; chainId 0x14a34 (84532), zero address at latest balanceWei 0x3aee78335bd33f42dd (observed endpoint response, may change); final offline/live 2/2, separately instrumented offline consumer 1/1 |
| Wrong-chain and exact quantity gate | Offline fixture proves no balance query follows mismatched chain ID; malformed/noncanonical quantities and remote errors rejected; exact integer beyond binary64 precision preserved |

## Reproduction

Use an installed SDK built with experimental RPC and HTTPS and explicit candidate prefixes. The smoke consumer has no production module or ABI changes and does not add SDK dependencies.

```sh
cmake -S tests/consumer/base-sepolia -B build/sepolia-smoke -G Ninja \
  -DCMAKE_CXX_COMPILER=clang++-23 -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_PREFIX_PATH=/path/to/installed/sdk \
  -DOnchainBaseSdk_BOOST_JSON_PREFIX=/path/to/boost \
  -DOnchainBaseSdk_HTTPS_BOOST_PREFIX=/path/to/boost \
  -DOnchainBaseSdk_HTTPS_OPENSSL_PREFIX=/path/to/openssl \
  -DONCHAIN_RUN_LIVE_SEPOLIA=ON
cmake --build build/sepolia-smoke --parallel 1
ctest --test-dir build/sepolia-smoke --output-on-failure --no-tests=error
```

Live is disabled by default and in hosted regression CI. At most two requests per live run, fixed public test address, 4096-byte reply budget, 15-second absolute deadline each, 45-second CTest timeout, no automatic retry, no secrets, no transaction. A DNS lookup may still outlive cancellation; no independent native shutdown guarantee. Official references: https://docs.base.org/base-chain/api-reference/rpc-overview ; https://docs.base.org/base-chain/api-reference/ethereum-json-rpc-api/eth_chainId ; https://docs.base.org/base-chain/api-reference/ethereum-json-rpc-api/eth_getBalance (consulted 2026-12-11). Official public endpoints do not support WSS; external WebSocket-provider qualification remains open. Balance is an endpoint-reported value at latest, not a proof, custody balance, or pinned block snapshot. No independent DNS wire or IPv6 verification.

## Remaining mandatory gates

Hosted security 48791275717 failed overall due to independent provenance job 150004689131; diagnostics 150004689304, RPC 150004688729 and network 150004689293 passed. Trusted public keys, maintained exact Boost/OpenSSL provider provenance and qualification, external security audit, other platforms, native exceptional-resource/lookup/shutdown limits and wider protocol fault coverage remain open; carry them to P10/P11. Local LeakSanitizer disabled, system Boost/OpenSSL binaries not separately instrumented. New smoke hosted evidence pending (offline only). Sequential WSS has one accepted operation; no concurrent read/write, automatic reconnect/dispatch or live subscriptions. P06 retains event/reorg, queue and subscription orchestration scope. No independent binary ABI comparison; no release approval or live transactions.

Development dependency P02 is satisfied. P03 (transactions/signing) eligible; P06 also dependency-ready after P02, but protocol priority selects P03 first. Neither acceptance nor the successful live reads authorize signing, submission, deployment or real-money operations.
