# Installed ERC-8021 interoperability fixture

This standalone, offline consumer exercises BaseAttribution from an installed
SDK. It uses fixed inputs only; no transaction, key, network, registry lookup,
or production action is involved. No new SDK dependency.

The default CTest checks the C++ bridge's four round trips, calldata boundary,
malformed hex, truncated suffix and incorrect prefix/unknown case rejection.
This is an SDK-only test, not independent conformance.

For the explicitly approved isolated reference build, clone `https://github.com/wevm/ox.git` into `build/p05-ox-reference`, check out the pinned revision below in detached mode, and install only the exact test compiler via `npm install --prefix build/p05-ox-toolchain --ignore-scripts --no-audit --no-fund --save-exact typescript@5.8.3`. From the SDK root run `node tests/consumer/base-attribution-interop/build-reference.mjs build/p05-ox-reference build/p05-ox-toolchain`. The script verifies the upstream revision, tracked source cleanliness and compiler lock integrity, then transpiles only the static relative runtime import closure (15 modules at the tested revision). It rejects external or dynamic imports and existing output. No upstream install/build lifecycle scripts are required. The resulting ESM entry is `build/p05-ox-reference/interop-dist/src/erc8021/Attribution.js`.

The optional external CTest requires an independently built, approved Ox ESM
entry exposing `toDataSuffix` and `fromData` (directly or through
`Attribution`), from source revision
`bc7121d8daaefdb99dd572cdb6265a2dc21e2a33`. The runner checks tracked source
cleanliness, revision and entry containment. It does not establish that
generated artifacts or transitive dependencies correspond to that revision:
record the external build procedure, dependency lock and provenance separately.
Do not use an untrusted module. The fixture never downloads or installs code.

```sh
cmake -S tests/consumer/base-attribution-interop -B build/attribution-interop \
  -G Ninja -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_PREFIX_PATH=/path/to/installed-sdk \
  -DONCHAIN_OX_CHECKOUT=/path/to/approved/ox \
  -DONCHAIN_OX_MODULE=/path/to/approved/ox/built/Attribution.js
cmake --build build/attribution-interop --parallel 1
ctest --test-dir build/attribution-interop --output-on-failure --no-tests=error
```

Use the matching compiler and runtime for the installed SDK, and matching
sanitizer instrumentation if that SDK is instrumented. The entry filename
above is illustrative; supply the actual approved ESM entry. Both CTests
must be present and pass for the external qualification. Without the explicit
Ox inputs only the bridge test exists and external interoperability is
NOT VERIFIED. Supplying only one input is a configuration error.

The external runner checks four shared-profile cases in both directions:
SDK encoding decoded by Ox, and Ox encoding decoded by the SDK, including
the original four-byte calldata boundary. Compact schemas additionally
require exact wire bytes. Structured comparison uses matching semantic
fields and a single-key metadata map whose raw bytes the SDK preserves.
This is deliberately bounded shared-profile evidence, not exhaustive
conformance, support for all Ox inputs, or finalized ERC status. Ox registry
chain IDs are numbers; the SDK's wider UInt256 range is not covered.
