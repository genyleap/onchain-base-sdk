# Type-system and numerical-safety audit — 2026-12-14

## Scope, authority and evidence level

Consumer: `genyleap/onchain-base-sdk`, inspected at `main` revision
`7952e49175ee83fe36e02dbc205c44eeffea0342` on Linux x86-64.

External engineering authority: `thecompez/ai-for-modern-cpp` revision
`007277a85ad3322ea905bb654d9bca715a982981` (2026-12-14),
including `AGENTS.md`, `docs/policy/CPP_ENGINEERING.md`,
`docs/agent/TYPE_SELECTION.md`, and the applicable foundation,
architecture, platform/build, verification, governance, safety/lifetime,
data-modeling, Core Guidelines, performance/SIMD, feature-selection,
advanced-engineering, roadmap and execution guides.

Applicable rule handles: **FEAT-034–FEAT-039**, **SAFE-003**, **SAFE-017**,
**CORE-001–CORE-003**, **PERF-001–PERF-003**, **SCP-001–SCP-004**,
**BLD-008**, and **EXE-005**. The C++26 project selection is unchanged.

The audit inventoried 243 tracked C++ source/interface/header files, searched
the project-owned `src/` tree for numerical type usage, narrowing, size and
arithmetic expressions, and reviewed representative critical boundaries:
`core` numeric values; RLP, ABI/ABI aggregates, Base64 and JSON encodings;
Base fees and exact decimal stock/earn/payment quantities; event checkpoint
persistence and native journal I/O. This is a **targeted, evidence-driven
static audit**, not an exhaustive per-expression or all-platform formal proof.
Generated code, dependency internals and independent platform executables
were not included in code-level inspection.

## Findings and decisions

| Scope | Finding / decision | Rules | Compatibility |
| --- | --- | --- | --- |
| `src/base/fees.cpp` | 256×256 base-256 multiplication uses 32-bit accumulator limbs. The representation is correct, but the documented worst-case carry bound lacked a compile-time check. **Strengthened** with `numeric_limits`, 8-bit byte assertion and compile-time upper-bound proof; derived array extent `width * 2` rather than literal 64. | FEAT-034/035/037/038 | Implementation-only; no public signatures, object layout, serialization or ABI change. |
| `src/core/core.cpp[m]` | `UInt256` retains 32-byte exact big-endian storage and checked add/subtract, bounded canonical hexadecimal/decimal conversions. `Address` (20 bytes) and `Hash256` (32 bytes) correctly model distinct wire domains. **Preserved.** | FEAT-034/035/037/038 | No change. |
| RLP and ABI encoding | `std::size_t` is appropriate for in-process extents; lengths, offsets and words are explicitly encoded in network representation with resource ceilings and canonical checks. **Preserved.** | FEAT-035/037/038 | No wire/layout change. |
| Event checkpoints and journal | Checkpoint integer widths are explicitly serialized and bounded (64 retained blocks, at most 1024 logs/block). Journal records use bounded fixed-size buffers; Windows UTF-8 path length is checked before conversion to `int`. **Preserved**, pending native Windows testing. | FEAT-035/037/038 | No persistence change. |
| Base fee and payment domains | Gas, scalar and fee amounts retain typed fixed-width inputs or `UInt256`; exact payment amounts and supply conversion use checked decimal/integer arithmetic rather than binary floating point. Follow-up inspection of `src/payment/` confirmed the timeout conversion is bounded by a `uint32_t` policy field, JSON version conversions are checked against the target maximum, and digest byte extraction masks to eight bits. **Preserved.** | FEAT-034/036/037 | No API or payment change. |
| JSON parsing | The external parser's `on_double(double, ...)` callback discards the converted `double` and preserves the original numeric lexeme. Changing the callback type would break the provider interface. **Preserved.** | FEAT-036/038 | External ABI/interface retained. |
| SIMD and compact floating storage | No demonstrated numeric throughput bottleneck or accuracy-preserving baseline warrants a representation or SIMD rewrite. **Deferred**, not presumed faster. | FEAT-036/039, PERF-002/003 | No new feature or dependency. |

The fee accumulator bound is at most
`32 * 255 * 255 + 32 * 255 = 2,088,960`, strictly below the maximum
32-bit unsigned value `4,294,967,295`. The compile-time proof uses the
real `UInt256::Bytes` width and `numeric_limits`; it validates the intended
storage representation without changing the algorithm or its rounding.
The existing operator fee division uses a remainder below 1,000,000, so the
`(remainder << 8) | byte` intermediate fits `uint32_t`.

## Native numeric capability probes

Isolated CMake C++26 `CheckCXXSourceCompiles` compile/link probes,
initially stored outside version-controlled source under
`build/type-audit-probe/`, ran with CMake 4.5.1 and Ninja on the
current Linux x86-64 server. The reproducible standalone fixture now lives
at `tests/fixtures/numeric-capabilities/CMakeLists.txt`; it is not part of
the normal SDK build. The SIMD probe was corrected from `std::simd<int>`
to the current `std::simd::vec<int>` API and rerun with a fresh cache. Each alias probe checks the corresponding
implementation macro, `numeric_limits`, construction and linking.

| API / feature | Clang 23.1.6 environment | GCC 16.2.0 environment |
| --- | --- | --- |
| `std::in_range`, `std::cmp_less` | Native compile/link PASS | Native compile/link PASS |
| C++23 `std::float16_t` | Unavailable | Native compile/link PASS |
| C++23 `std::bfloat16_t` | Unavailable | Native compile/link PASS |
| C++23 `std::float32_t` | Unavailable | Native compile/link PASS |
| C++23 `std::float64_t` | Unavailable | Native compile/link PASS |
| C++23 `std::float128_t` | Unavailable | Native compile/link PASS |
| `std::ckd_add` in `<stdckdint.h>` | Unavailable | Unavailable |
| Global `ckd_add` (feature-gated) | Unavailable | Native compile/link PASS |
| `std::add_sat` (legacy spelling) | Native compile/link PASS | Unavailable |
| `std::saturating_add` (new spelling) | Unavailable | Native compile/link PASS |
| `std::simd::vec<int>` in `<simd>` (feature-gated) | Unavailable | Unavailable |

These are **native compile/link capability** results in the tested
compiler/library environments, not runtime mathematical accuracy,
performance, architecture dispatch, universal fallback support, or
cross-platform availability. No compatibility layer, new dependency,
optional feature requirement, standard downgrade or unsupported C++29
API was introduced. There is no tested fallback for the optional
extended-float/SIMD features because the SDK does not require them.

## Follow-up runtime checks (2026-12-14)

Fresh standalone configure commands (CMake 4.5.1, Ninja, C++26, Linux x86-64):
```sh
cmake -S tests/fixtures/numeric-capabilities -B build/numeric-capabilities-clang -G Ninja -DCMAKE_CXX_COMPILER=/usr/bin/clang++-23
cmake -S tests/fixtures/numeric-capabilities -B build/numeric-capabilities-gcc -G Ninja -DCMAKE_CXX_COMPILER=/opt/gcc-16.2.0/bin/g++
```

Both configure/generate processes exited 0; their capability probes compile,
link and, for the selected arithmetic families, execute standalone C++
programs during configuration. Both compiler environments implicitly link
libstdc++; exact runtime library revision correspondence is not asserted.

| Runtime family | Clang 23.1.6 | GCC 16.2.0 |
| --- | --- | --- |
| Global checked add/subtract/multiply, six valid/overflow cases | Not available | PASS |
| Legacy saturation add/subtract/multiply/divide/cast, five boundary cases | PASS | Not available |
| Renamed saturation add/subtract/multiply/divide/cast, five boundary cases | Not available | PASS |

Sessions: Clang `dc90fd9f-a004-46d6-ba6e-17be6c7c74c4` (8.9 s);
GCC `ba2efcac-82a0-4f4d-89f2-a36820867ad0` (27.8 s).
The corrected SIMD probe fails on both; GCC fails the required
`__cpp_lib_simd >= 202411L` gate, not a demonstrated absence of every
experimental SIMD API. No SDK fallback is needed for an unused feature.
Runtime checks are explicitly skipped when cross-compiling. Use a fresh
build directory for each toolchain/flag change. This is a standalone
capability fixture, not an SDK regression or release test; no SDK build
or SDK CTest was needed for this test-only increment. The pinned authority's
`ctest --test-dir build/data-modeling-check -R '^knowledge_contract$' --output-on-failure --no-tests=error`
passed 1/1 (exit 0).

## Changed-file verification

| Test gate | Observed result |
| --- | --- |
| Clang 23.1.6, C++26 `build/neutral` target compilation | PASS (exit 0) |
| Clang `ctest -R '^base\.fees\.'` | 3/3 PASS (exit 0) |
| Clang ASan/UBSan `build/neutral-sanitizer` compilation | PASS (exit 0) |
| Clang ASan/UBSan fee regression (session `63e1b927-9576-4d1e-844d-0297516d5c0b`) | 3/3 PASS (exit 0) |
| GCC 16.2.0, C++26 `build/p09-gcc16-neutral` target compilation | PASS (exit 0) |
| GCC fee regression | 3/3 PASS (exit 0) |

Sanitizer command used `ASAN_OPTIONS=detect_leaks=0:halt_on_error=1`
and `UBSAN_OPTIONS=halt_on_error=1`. LeakSanitizer was **not run**.
Normal compile flags for the fee library include
`-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion`.

**Performance/memory:** The multiplier retains 64 `uint32_t` limbs,
the same 256-byte accumulator storage. There is **no measured speedup,
memory reduction, or numerical-accuracy change** to claim. The only
added checks are compile-time assertions. No benchmark was warranted
for this representation-preserving safety change.

## Residual risks and execution state

No full project CTest, independent installed-consumer, ABI binary-diff,
native Windows/macOS/mobile/WASM execution, LeakSanitizer or independent
security audit was performed **for this change**. Existing historic
evidence does not automatically qualify this revision. In particular,
native Windows journal conversion and I/O behavior remain unverified
here. Compiler/library revisions and draft C++26/29 facilities must
be re-probed independently on each actual release target.

This audit is supplemental engineering evidence for **P10**, not a
P10/P11 acceptance, security qualification or roadmap phase completion.
The canonical `docs/ROADMAP.md` acceptance register remains unchanged:
P00–P07 development verified, P08/P09/P10/P11 open (**8/12**).
