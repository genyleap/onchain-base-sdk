# Experimental ENSIP-15 C ABI qualification consumer

This standalone source component implements a bounded C++26 `NameNormalizer`
adapter for the pinned `z-ens-normalize` C interface (ADR-0159). It is not
part of the default SDK, does not install or fetch dependencies, and is not
a qualified production normalizer. It uses the existing SDK UTF-8 input and
normalized-output checks (255 bytes per name, 63 per output label), explicit
input lengths, RAII freeing through the matching C allocator, and typed
errors. It does not expose the foreign header or runtime handles in the
module interface. Empty input bypasses the C ABI's zero-length strlen
convention. The process-wide upstream tables are not deinitialized by the
adapter; no concurrent teardown is allowed.

Candidate source: https://github.com/evmts/z-ens-normalize/tree/96b1c89816bbf41c19a1d4e48d41072805ca2183
(MIT; Unicode 17.0.0; see ADR-0159). Keep upstream source/data/compiler
provenance separate from SDK adapter verification.

## Native mode (default, explicit provisioning)

Provision the pinned native static archive and exact header externally at
`PREFIX/lib/libz_ens_normalize_c.a` and `PREFIX/include/z_ens_normalize.h`.
The standalone CMake project checks the header hash and explicit paths;
the caller is responsible for verifying archive provenance. Configure with
Ninja, a compatible C++26 compiler and installed SDK:
```sh
cmake -S tests/consumer/basenames-ensip15 -B build/ensip15-native -G Ninja \
  -DCMAKE_CXX_COMPILER=/path/to/qualified/compiler \
  -DCMAKE_PREFIX_PATH=/path/to/installed/sdk \
  -DONCHAIN_ZENS_PREFIX=/path/to/pinned/provider/prefix \
  -DONCHAIN_ZENS_CORPUS=/path/to/pinned/test-data/ensip15-tests.json
cmake --build build/ensip15-native --parallel 1
ctest --test-dir build/ensip15-native --output-on-failure --no-tests=error
```

The corpus runner checks the pinned candidate corpus hash/metadata, classifies
the SDK-local byte/control restrictions separately, and verifies every
in-scope outcome by exact UTF-8 bytes or typed rejection. It is not evidence
for the independently sourced full ENSIP-15 corpus, native NFC/NFD tests,
or provider provenance until those gates run. Use `corpus.py CORPUS --inventory`
for data-only accounting, which executes no provider.

## Synthetic ABI boundary mode

Use `-DONCHAIN_ZENS_ABI_FIXTURE=ON` and point `ONCHAIN_ZENS_PREFIX` at the
pinned source checkout to compile with its real header and a test-only
synthetic implementation. This mode validates ownership, explicit lengths,
pre/post-provider bounds and error mapping only; it cannot run the corpus
and is not an ENS normalizer. No fallback from native mode is permitted.
