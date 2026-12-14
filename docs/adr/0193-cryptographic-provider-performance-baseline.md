# ADR-0193: Warm cryptographic provider performance baseline

- Date: 2026-12-14
- Base: e9b4cd9e74d3baa8a37dc9f3dce3f1931e2bbe2d
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Supplemental P10 evidence; acceptance remains open.

Extend the existing standalone Release benchmark rather than create
a parallel measurement framework. Explicitly select the already
provisioned ethash 1.1.0 and libsecp256k1 0.8.0 candidates for this
benchmark only. Measure warm Keccak single-/multi-block, recovery
with verification, and composed EVM address derivation. Use the existing
public known-answer and synthetic recovery fixtures, check complete
outputs per operation, keep setup/self-test outside measured batches,
and retain the existing two-warmup/fifteen-sample method. Do not
change SDK targets, production code, APIs or providers; do not
provision a new dependency. No private keys, signing or network.
OpenSSL-dependent surfaces are disabled in this benchmark; the mandatory
minimum 3.5 remains unchanged throughout the SDK.

Existing Clang 23.1.6 optimized Release build reconfigured and built,
session 3b353f35-bc84-4111-8112-c2e5a09933f7 exit 0 (313.412 s).
Single complete benchmark run, 17 workloads, CTest 1/1 (15.83 s),
all expected checksums. New medians 2788.8 ns (3-byte Keccak),
4628.1 ns (139-byte Keccak), 60233.8 ns (recovery and verification),
60295.2 ns (address recovery). Record min/median/max and reproduction
in docs/PERFORMANCE.md. One fixed input per workload, uncontrolled
host load, no comparative or SLA claim. Benchmark-only CMake and
C++ edits, pinned format and diff checks PASS. No other tests
repeated, hosted CI, independent provider provenance, production
security or P10 exit claimed. Cold/varied-input, storage, network,
concurrency, memory and independent qualification remain open.
