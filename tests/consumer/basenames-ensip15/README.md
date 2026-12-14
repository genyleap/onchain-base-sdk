# Native C++26 ENSIP-15 qualification

The former external Zig/C ABI candidate is retired by the owner directive of
2026-12-14. This standalone qualification consumer imports the installed project-owned
C++26 `OnchainBaseSdk::BasenamesEnsip15` component, which uses only the
standard library and existing Basenames and Crypto contracts. No Zig, Rust, Go, JavaScript, foreign ABI, dynamic
normalization service, package manager, or new runtime dependency is required.

The immutable C++ tables in `src/identity/ensip15_data.inc` derive from the reference
ENSIP-15 v1.11.1 data at
https://github.com/adraffy/ens-normalize.js/tree/19daa8507f95d9432fcf1e59c9ac76131630c6da
(Unicode 17.0.0, CLDR 47). The MIT data notice is retained in
`src/identity/ensip15-reference-license.txt` and in the installed SDK license
folder. It is not the SDK distribution license. The reference
implementation is not linked, executed or shipped with the SDK. The
developer-only Python standard-library regeneration utility verifies both
input digests; ordinary C++ compilation uses checked-in tables directly and
does not run it. Regenerate explicitly with
`python3 tests/consumer/basenames-ensip15/generate_tables.py REFERENCE/derive/output src/identity/ensip15_data.inc`.
No network access is required during build or test.

Configure using an installed SDK and the independently pinned reference
corpora already provisioned on the development host:

```sh
cmake -S tests/consumer/basenames-ensip15 -B build/ensip15-native-cpp -G Ninja \
  -DCMAKE_CXX_COMPILER=/path/to/qualified/compiler \
  -DCMAKE_PREFIX_PATH=/path/to/installed/sdk \
  -DONCHAIN_ENS_CORPUS=/path/to/reference/validate/tests.json \
  -DONCHAIN_ENS_NF_CORPUS=/path/to/reference/derive/output/nf-tests.json
cmake --build build/ensip15-native-cpp --parallel 1
ctest --test-dir build/ensip15-native-cpp --output-on-failure --no-tests=error
```

Python is already used by the SDK test tooling, only to feed pinned fixtures
to the native C++ executable and compare exact outputs. It is not a
normalization implementation or SDK build/runtime dependency. Both corpora
are SHA-256 pinned. Raw qualification is capped at 128 KiB of input and
output, separate from the unchanged SDK byte profile (255 bytes per name,
63 per output label). Raw ENS, bounded ENS, Unicode NFC/NFD and boundary
tests are separate. Unknown errors cannot count as a semantic rejection.

For source-tree and instrumented qualification, use the default-off root
`ONCHAIN_ENABLE_ENSIP15_CORPUS_TESTS` option with both absolute pinned corpus
paths. The root test driver verifies the reference digests before comparing
results; it does not download any inputs. Reuse a compatible local build tree:

```sh
cmake -S . -B build/ensip15-qualification \
  -DONCHAIN_ENABLE_ENSIP15_CORPUS_TESTS=ON \
  -DONCHAIN_ENS_CORPUS=/absolute/reference/validate/tests.json \
  -DONCHAIN_ENS_NF_CORPUS=/absolute/reference/derive/output/nf-tests.json
cmake --build build/ensip15-qualification --parallel 1 \
  --target onchain_basenames_ensip15_corpus_cli onchain_basenames_ensip15_tests
ctest --test-dir build/ensip15-qualification -R '^identity[.]basenames[.]ensip15[.]' \
  --output-on-failure --no-tests=error
```

The standalone consumer must import the actual installed SDK feature; it does not build
its own copy of the normalizer. Record observed conformance and integration
before claiming acceptance. No automatic fallback to an external library. No identity, registration, display-safety,
security or deployed resolver trust claim follows from name normalization.
