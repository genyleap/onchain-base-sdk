# Installed Events SQLite qualification fixture

This standalone test consumes the installed default Events SDK and system SQLite3 and Python3. It adds no SDK dependency, optional production component, database selection policy or deployment. Its schema and synthetic effects are test-only: one row per block, storing the single-block identity encoding. Run only through the test harness, which creates a fresh private temporary directory per scenario. Do not point the fixture executable at application databases.

Configure against an already installed SDK using the approved C++26 toolchain:

```sh
cmake -S tests/consumer/events-sqlite -B build/events-sqlite-consumer -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER=<approved-compiler> \
  -DCMAKE_PREFIX_PATH=<installed-sdk-prefix>
cmake --build build/events-sqlite-consumer --parallel
ctest --test-dir build/events-sqlite-consumer --output-on-failure --no-tests=error
```

Optional `-DONCHAIN_FIXTURE_SANITIZERS=ON` instruments the fixture; use an independently sanitizer-built SDK prefix to instrument the SDK as well.

The adapter verifies the expected complete canonical checkpoint and retained effect rows within BEGIN IMMEDIATE, binds all data values, updates both effects and checkpoint in a single transaction, and uses SQLite rollback journal DELETE mode and synchronous FULL. Independent child processes open the same disposable database and verify exact checkpoint/effect records and integrity_check. Fault injection terminates the process with _Exit before or after COMMIT, or returns Unknown after a successful commit; stale expected state also exercises conflict/reload. Recovery never reapplies a confirmed duplicate. This is process interruption and restart evidence on the tested filesystem, not proof of power-loss behavior, a qualified general-purpose SQLite adapter, multiwriter correctness, authenticated storage, live EVM, or exactly-once processing of arbitrary external effects. System SQLite is not independently instrumented or release-qualified by this fixture.
