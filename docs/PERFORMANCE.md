# Local reference decoder performance baseline

This standalone benchmark is a test-only P10 evidence increment. It is not
part of the SDK target graph, default tests, or installation. No network,
wallet credentials, transaction, provider execution, or external benchmark
dependency is required.

## Reproduction

```sh
cmake -S tests/benchmark -B build/p10-reference-benchmark -G Ninja \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=/usr/bin/clang++-23 \
  -DONCHAIN_BOOST_JSON_PREFIX=/usr
cmake --build build/p10-reference-benchmark --parallel 1
ctest --test-dir build/p10-reference-benchmark -V --no-tests=error
```

Use a compatible local toolchain and exact Boost.JSON prefix. Do not
run a benchmark concurrently with a build or other heavy operation where
possible. This benchmark requires an optimized Release configuration;
it intentionally excludes sanitizer overhead. Run diagnostic and
correctness tests separately. No hosted CI.

## Method

The fixture creates synthetic, bounded wire inputs outside the timed
region: one and one hundred token records, 498 prospectus references,
two enriched Earn vault records, and a synthetic Verify token report.
Sizes reflect previously observed public read workloads and local
decoder limits, not copies of live service responses. Validate selected
identity, counts and exact decimal text before timing. Each operation
returns an observable count or length; a batch checksum must match
the expected value even under NDEBUG. Timing includes decoding, owned
result construction and destruction; excludes fixture construction,
network latency, TLS, output formatting and process startup.
Two warmup batches per workload are discarded. Fifteen recorded batches
use a fixed iteration count. Report the minimum, median and maximum
batch-average nanoseconds per operation, not individual-call percentiles.
No unstable timing threshold in CTest. Measurements establish a baseline
for controlled comparisons, not an SLA, performance improvement, or
evidence of other platform performance.

No optimization is undertaken until comparable workload measurements
justify it. Correctness, bounds, error behavior, API and ABI remain
constraints. This limited baseline does not satisfy the whole P10 gate:
cryptography, network, storage, concurrency, cold behavior, allocation
profiles, peak memory and independent security evidence remain separate.

## Recorded results

Baseline production revision: `974399a6f018d50a446001b5406efe51200f1a42`. Fresh build with Clang 23.1.6, -O3 -DNDEBUG; Ubuntu 24.04.5, Xeon Gold 6230R, one exposed CPU, 3.8 GiB RAM. Session b7d931b5-5fdd-4dae-8816-a1eabc015a10 exit 0. Both benchmark CTest runs passed, all checksums matched.

| Workload | Bytes | Iterations per batch | Run 1 min / median / max (ns/op) | Run 2 min / median / max (ns/op) |
|---|---:|---:|---:|---:|
| Stocks one | 224 | 3000 | 4431.4 / 4854.2 / 7369.4 | 2367.9 / 2515.9 / 3259.7 |
| Stocks hundred | 21302 | 120 | 212149.9 / 219135.1 / 444364.6 | 219820.4 / 233170.8 / 490960.2 |
| Prospectuses 498 | 86062 | 40 | 1079459.1 / 1337469.1 / 15261798.7 | 1054277.4 / 1191393.0 / 2005754.2 |
| Earn two | 994 | 1000 | 11618.3 / 12712.6 / 27502.7 | 11383.6 / 11795.1 / 18826.3 |
| Verify report | 107 | 5000 | 881.8 / 907.3 / 1343.7 | 986.3 / 1345.4 / 2179.8 |

Wall times 2.81 s and 1.92 s. Run-to-run variability and the first cache maximum preclude a precise comparative claim. No affinity, frequency or background-load control established. Repeat with equivalent workloads under controlled conditions before deciding on an optimization. No performance threshold or security/release acceptance inferred.

## Core and ABI extension

The same optimized standalone benchmark now covers maximum UInt256 decimal and quantity parse/format round trips and strict ABI tuple decoding with 32-byte and 4096-byte dynamic payloads. ABI fixture construction and full tuple round-trip validation occur outside timing; each timed decode checks the result shape and payload endpoints. Integer round trips check the exact output text on every iteration. The existing reference workloads remain unchanged. The production SDK source and public API are unchanged.

Local session `b885d652-3697-4ef1-b1dd-27a192bcd66c` completed with exit 0 using the existing Clang 23.1.6 Release build. Both CTest runs passed (2.48 s and 2.45 s), with all nine workload checksums matching expectations.

| Workload | Input bytes | Iterations/batch | Run 1 min / median / max (ns/op) | Run 2 min / median / max (ns/op) |
|---|---:|---:|---:|---:|
| UInt256 maximum decimal round trip | 78 | 3000 | 8381.8 / 8790.1 / 22137.9 | 8275.8 / 8834.6 / 20221.5 |
| UInt256 maximum quantity round trip | 66 | 10000 | 292.6 / 350.5 / 455.7 | 561.3 / 800.3 / 1596.5 |
| ABI decode, 32-byte payload | 192 | 5000 | 135.2 / 138.6 / 210.6 | 134.9 / 368.5 / 682.9 |
| ABI decode, 4096-byte payload | 4256 | 5000 | 217.1 / 222.6 / 562.1 | 219.5 / 228.5 / 283.1 |

The dispersion in the small ABI and quantity cases warrants controlled repetition before any comparative claim. This is warm synthetic workload evidence, not a latency guarantee, independent ABI conformance result, or P10 exit.

## JSON-RPC codec extension (2026-12-13)

Production revision `363ba6c`; existing Clang 23.1.6 Release benchmark. Added four synthetic workloads to the existing nine, linking only the existing RpcCodec component into the test executable. Correlated scalar success and remote error verify the exact result, code/message and numeric token spelling on every operation. One- and hundred-log replies exercise `decodeResponse` plus `projectRows` for three typed fields; validate every row before timing and check shape/endpoints during timing. No production code, network or dependency change. Two warmup and 15 measured batches, unchanged measurement method. Both runs passed all checksums (13 workloads each), wall times 18.21 s and 21.42 s, session dadeda51-d69d-45c3-a9cc-f3ab8e0c9f5a exit 0.

| Workload | Bytes | Iterations/batch | Run 1 min / median / max (ns/op) | Run 2 min / median / max (ns/op) |
|---|---:|---:|---:|---:|
| RPC scalar reply | 45 | 5000 | 2630.3 / 4226.3 / 5620.2 | 2531.7 / 4946.7 / 9688.9 |
| RPC remote error | 106 | 5000 | 5537.1 / 9808.2 / 20555.5 | 5486.8 / 7782.8 / 18256.6 |
| RPC one log decode/project | 341 | 1000 | 18277.6 / 26409.6 / 69752.9 | 19481.2 / 35396.2 / 88199.4 |
| RPC 100 logs decode/project | 30521 | 80 | 2000276.9 / 2801458.4 / 4250937.5 | 2055537.3 / 3903472.7 / 5460709.6 |

Substantial variation across runs and previously measured workloads indicates uncontrolled execution conditions. Do not infer a regression, improvement or SLA. Further controlled measurement and profiling are required before choosing any parser optimization. No P10 acceptance or independent security gate is claimed.
