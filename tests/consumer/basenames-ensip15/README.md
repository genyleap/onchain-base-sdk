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
The standalone CMake project checks the header hash, explicit paths, pinned
corpus digest and an independently supplied lowercase native archive SHA-256.
This identifies the selected bytes, not their source-to-binary provenance.
The caller remains responsible for trusted provenance and compiler identity.
Configure with
Ninja, a compatible C++26 compiler and installed SDK:
```sh
cmake -S tests/consumer/basenames-ensip15 -B build/ensip15-native -G Ninja \
  -DCMAKE_CXX_COMPILER=/path/to/qualified/compiler \
  -DCMAKE_PREFIX_PATH=/path/to/installed/sdk \
  -DONCHAIN_ZENS_PREFIX=/path/to/pinned/provider/prefix \
  -DONCHAIN_ZENS_ARCHIVE_SHA256=<independently-approved-lowercase-sha256> \
  -DONCHAIN_ZENS_CORPUS=/path/to/pinned/test-data/ensip15-tests.json
cmake --build build/ensip15-native --parallel 1
ctest --test-dir build/ensip15-native --output-on-failure --no-tests=error
```

Native mode registers two mandatory separate tests. The raw C ABI
test checks all 38,613 pinned reference name cases, including the root and
inputs beyond SDK limits, with exact UTF-8 output or a known semantic
rejection. Allocation errors, unknown failures and malformed result shapes
cannot count as valid rejections. Its 128 KiB offline fixture limit covers
the largest pinned input (101,376 bytes); it is not an SDK resource-policy
change. The bounded test separately checks SDK byte/control restrictions
and typed results. The corpus bytes were independently reconciled with
reference v1.11.1 (ADR-0159). Use `corpus.py CORPUS --inventory --raw` or
`corpus.py CORPUS --inventory` for data-only accounting, which executes no
provider. Native NFC/NFD requires separate upstream qualification because
the pinned public C header does not expose those primitives. Neither data
inventory nor compile-only success is native conformance.

## Synthetic ABI boundary mode

Use `-DONCHAIN_ZENS_ABI_FIXTURE=ON` and point `ONCHAIN_ZENS_PREFIX` at the
pinned source checkout to compile with its real header and a test-only
synthetic implementation. This mode validates ownership, explicit lengths,
pre/post-provider bounds and error mapping only; it cannot run the corpus
and is not an ENS normalizer. Native CLI source is compiled as an object
only in fixture mode. No corpus executable or archive identity claim is
permitted in that mode. No fallback from native mode is permitted.
