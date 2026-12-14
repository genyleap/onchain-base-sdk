# Local reference decoder performance baseline

This standalone benchmark is a test-only P10 evidence increment. It is not
part of the default SDK target graph, tests, or installation. It measures the
SDK decoder and explicit Keccak/recovery provider paths without network,
wallet credentials, signing, transactions, or an external benchmark framework.

## Reproduction

```sh
cmake -S tests/benchmark -B build/p10-reference-benchmark -G Ninja \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=/usr/bin/clang++-23 \
  -DONCHAIN_BOOST_JSON_PREFIX=/usr \
  -DONCHAIN_KECCAK_PREFIX="$PWD/build/ethash-v1.1.0-prefix" \
  -DONCHAIN_SECP_PREFIX="$PWD/build/secp256k1-v0.8.0-prefix"
cmake --build build/p10-reference-benchmark --parallel 1
ctest --test-dir build/p10-reference-benchmark -V --no-tests=error
```

Use a compatible local toolchain, exact Boost.JSON prefix and explicitly
selected installed ethash 1.1.0 and libsecp256k1 0.8.0 candidates.
Do not run a benchmark concurrently with a build or other heavy operation
where possible. This benchmark requires an optimized Release configuration;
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

## Cryptographic provider extension (2026-12-14)

Production revision `e9b4cd9e74d3baa8a37dc9f3dce3f1931e2bbe2d`. Reused the
Clang 23.1.6 Release build (-O3 -DNDEBUG), with the explicit locally
installed ethash 1.1.0 and libsecp256k1 0.8.0 Release archives. The
benchmark now includes both SDK candidate adapters and the composition
for recovering an EVM address. No OpenSSL-dependent surface is enabled
in this benchmark profile; the SDK-wide OpenSSL 3.5 minimum is unchanged.
The two Keccak inputs use the existing independent known-answer fixtures
in keccak_tests.cpp. The recovery input is the existing public synthetic
zero-digest vector from secp256k1_tests.cpp. No signer, key creation,
transaction or service is involved. Each operation checks the full hash,
public key or address. Recovery self-test runs before measurement.
Recovery input size is the logical 32-byte digest, 64-byte signature and
one parity byte; not an object-size or allocation measurement.

Same measurement method (two warmup, fifteen measured batches). One
complete run of 17 workloads passed, CTest 1/1 (15.83 s), all checksums
matched; session 3b353f35-bc84-4111-8112-c2e5a09933f7 exit 0 (313.412 s
including configure/build). The four new workloads:

| Workload | Input bytes | Iterations/batch | Min / median / max (ns/op) |
|---|---:|---:|---:|
| Keccak 3 bytes | 3 | 10000 | 1124.5 / 2788.8 / 5253.7 |
| Keccak 139 bytes | 139 | 10000 | 3805.8 / 4628.1 / 8739.1 |
| secp256k1 recover and verify | 97 | 1000 | 50061.6 / 60233.8 / 113201.5 |
| EVM recover address | 97 | 1000 | 57800.8 / 60295.2 / 134813.3 |

This is an initial warm synthetic baseline for the actual adapter paths.
One run, fixed public input, no CPU affinity/frequency or independent
background-load control, substantial observed dispersion; no comparative
speedup, throughput guarantee, individual-operation percentile, constant-
time claim or side-channel qualification. No independent provider source/
binary provenance, cold behavior, varied inputs, network, storage,
concurrency, allocation, peak memory or security acceptance inferred.
Production source and APIs unchanged. No hosted CI.

## Installed native ENSIP-15 first-call and concurrent baseline (2026-12-14)

At 637029e, added a standalone C++26 Release benchmark using only
OnchainBaseSdk::BasenamesEnsip15 and the standard threading facilities.
The actual package was copied to build/p11-relocated-prefix-637029e and its
105-file inventory matched the original retained digest. Fresh Clang 23.1.6
consumer build 16/16, resolved package and archive paths in relocated prefix.
Five fixed public ASCII/Unicode/emoji fixtures; every operation validates exact
normalized bytes. Two discarded warm-up batches and 15 measured batches,
10,000 operations per single-worker batch or 20,000 per two-worker batch.
Two-worker case includes jthread creation and join, sharing a const normalizer.
First-call measurement is a single observation per process, not a controlled
cold-cache distribution. Timings are batch-average ns/operation, not individual
latency percentiles.

| Metric | Run 1 | Run 2 |
|---|---:|---:|
| First call (ns) | 36473.0 | 32370.0 |
| One worker min/median/max (ns/op) | 1882.5/1960.1/10025.6 | 1879.6/1957.4/3876.0 |
| Two workers min/median/max (ns/op) | 1929.8/1992.3/2996.4 | 1982.1/2424.7/4263.7 |

Both CTests 1/1 PASS (1.28 and 1.25 s); 1,020,002 exact-result checks
including warmups and first calls. Session a2d4e145-2a5c-43b8-b024-66e8e3f4ea49
exit 0. Single exposed CPU, uncontrolled background load/frequency, no
parallel scaling, race-freedom, throughput SLA or optimization claim.
Network/storage/resource and controlled cold/concurrency measurements remain
open. No production source change or new library.

Reproduce with a compatible already-qualified neutral install:
```sh
cmake -S tests/benchmark/installed-ensip15 -B build/installed-ensip15-benchmark -G Ninja \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=/usr/bin/clang++-23 \
  -DCMAKE_PREFIX_PATH=/absolute/path/to/qualified/prefix
cmake --build build/installed-ensip15-benchmark --parallel 1
ctest --test-dir build/installed-ensip15-benchmark -V --no-tests=error
```

## Native Journal and loopback HTTPS I/O baseline (2026-12-14)

At bbf6336, added a standalone test-only C++26 Release benchmark that builds
the current Journal, Keccak and HTTPS SDK targets from source. Existing
Clang 23.1.6, -O3 -DNDEBUG, Linux x86-64, XFS on /opt, explicit Boost 1.83.0
/usr, ethash 1.1.0 local prefix, and OpenSSL 3.5.9 (/opt/openssl-3.5.9).
The loaded libcrypto runtime reported OpenSSL 3.5.9; the configured SSL and
Crypto library paths both point into that prefix. No independent binary
provenance or exact dynamic SSL resolution is inferred. The initial
configure failed because the standalone project pointed to tests/ rather
than the repository root; corrected the add_subdirectory path. Fresh
configure then passed, actual target build 68/68 and both CTests 1/1 PASS,
session aedb7340-6bac-4d2c-87da-44c03fc53734 exit 0 (124.399 s).
No production source, dependency, hosted CI or system-policy change.

Journal uses 129-byte synthetic v1 recovery records, distinct nonces, the
actual selected Keccak implementation, and an exclusive private temporary
directory under the benchmark build directory. Each reserve must succeed
through the native synchronization contract; every load must recover the
exact identity. Record preparation and directory creation/cleanup are
outside measured batches. Two warmups and 15 recorded batches of 16 reserve
and 16 load operations each per run; 544 successful reservations and 544
correlated loads across both runs. The load path is warm immediately after
reserve; no power-loss guarantee or cold-storage claim. No transaction,
wallet, signer or persistent application state is involved.

HTTPS uses the existing private TLS fixture on 127.0.0.1 only, fresh connection
and test certificate per exchange, verified hostname/peer trust, bounded
deadline/reply size and exact synthetic request/response bytes. Timing includes
client creation, submit, TLS handshake, polling/yield and completion; fixture
certificate generation and teardown are excluded. Two discarded warmups and
15 recorded exchanges per 4-byte or 4096-byte response per run, 68 verified
exchanges across both runs. No external service or actual RPC operation.
Process peak RSS from Linux getrusage includes both workloads, linked
providers and fixture; it is not per-operation allocation measurement.

| Workload | Run 1 min / median / max (ns/op) | Run 2 min / median / max (ns/op) |
|---|---:|---:|
| Native reserve | 11165819.9 / 15245097.1 / 32361198.6 | 12776153.5 / 15282634.0 / 28952911.5 |
| Native load | 11809.2 / 13608.5 / 20162.6 | 12473.1 / 14935.2 / 21343.6 |
| Loopback HTTPS 4 bytes | 2764998.0 / 2880828.0 / 3218347.0 | 2828195.0 / 3027065.0 / 15386820.0 |
| Loopback HTTPS 4096 bytes | 2739951.0 / 2944228.0 / 3301215.0 | 2882122.0 / 3746557.0 / 9780402.0 |

CTest wall times 7.74 s and 7.56 s. Peak process RSS 15364 and 15460 KiB.
Single-runner background load, CPU frequency/affinity and filesystem cache
not controlled; no fresh CPU-count confirmation because nproc was denied by
the runner. The journal figures are batch averages; HTTPS min/median/max
describe individual exchanges, not production latency percentiles. No
controlled comparison, performance budget, optimization, race-freedom,
allocation profile, physical durability, cross-platform or security
qualification claim. Broader cold/concurrent and representative external
network/storage/resource evidence remains a release gate.

Reproduction on the authorized Linux server with the existing providers:

```sh
cmake -S tests/benchmark/io -B build/p10-io-benchmark -G Ninja \
  -DCMAKE_CXX_COMPILER=/usr/bin/clang++-23 -DCMAKE_BUILD_TYPE=Release \
  -DONCHAIN_HTTPS_BOOST_PREFIX=/usr \
  -DONCHAIN_HTTPS_OPENSSL_PREFIX=/opt/openssl-3.5.9 \
  -DONCHAIN_KECCAK_PREFIX="$PWD/build/ethash-v1.1.0-prefix"
cmake --build build/p10-io-benchmark --target io_benchmark --parallel 1
ctest --test-dir build/p10-io-benchmark -V --no-tests=error
```
