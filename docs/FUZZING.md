# Bounded coverage-guided fuzz verification

Separate Clang/libFuzzer project in tests/fuzz. No production API or main build target changes. The SDK sources and harnesses are compiled with fuzzer-no-link,address,undefined, then linked with fuzzer,address,undefined. Crypto harness requires both opt-in candidate providers. For the full diagnostic run, use the separately instrumented external C archives described in DEPENDENCIES.md. Native assembly and uninstrumented compiler/library paths are outside that guarantee; external archives have ASan/UBSan, not libFuzzer coverage instrumentation.

```sh
cmake -S tests/fuzz -B build/p01-fuzz -G Ninja \
  -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCMAKE_CXX_COMPILER=/usr/bin/clang++-23 \
  -DONCHAIN_ENABLE_EXPERIMENTAL_SECP256K1=ON \
  -DONCHAIN_SECP_PREFIX="$PWD/build/secp256k1-sanitized-prefix" \
  -DONCHAIN_ENABLE_EXPERIMENTAL_KECCAK=ON \
  -DONCHAIN_KECCAK_PREFIX="$PWD/build/ethash-sanitized-prefix"
cmake --build build/p01-fuzz --parallel 2
ctest --test-dir build/p01-fuzz -V --no-tests=error
```

The CTest seed fixture writes public, deterministic canonical/malformed corpus files into the build directory. Use a fresh build directory for a fresh campaign; repeated runs retain discovered corpus entries. Never place secret material in a fuzz corpus. The original four harnesses exercise these properties; later campaigns are listed below:

| Harness | Budget | Oracle |
|---|---:|---|
| RLP | 25,000 | Accepted wire input re-encodes identically; arbitrary bytes and bounded unsigned values round trip |
| ABI | 25,000 | Accepted flat, scalar and aggregate encodings re-encode identically; malformed kind/width and arbitrary byte payloads |
| Core | 25,000 | Canonical hex/quantity round trips; successful checked add/subtract inverse; signature/key wire shape |
| Crypto | 5,000 | Actual digest, successful recovery compared against its recovered key, address slicing consistency |

Input limit 4,096 bytes, seed 20261211, single input timeout 5 s, RSS 1,024 MiB, per-harness CTest timeout 120 s. Fuzz assertions use abort rather than assert disabled by NDEBUG. Canonical seeds include accepted nested ABI tuples and arrays, bad offset/width/UTF-8, RLP nesting, signature and hash boundaries. This is a bounded smoke campaign, not exhaustive coverage, an independent cryptographic proof, or a security audit. Coverage counters are libFuzzer counters, not source-line percentages. Larger wire boundaries are covered by existing unit tests; expanded schema fuzzing, differential reference oracles, longer campaigns and further platforms remain future work. SDK and external C sanitizers ran with leak detection disabled due documented runner failure. Do not interpret absent leaks from this run.

SYN-013: private harness namespace aliases retain qualified call lookup; no exported declarations or new module ownership. Fuzz build has separate test-only graph and is not claimed to pass the main-build CMake/P1689 checker.

## Event checkpoint campaign (2026-12-12)

The default standalone fuzz project now includes `fuzz_events`, linking only Core and Events. Public deterministic OBEC v1 seeds include one- and two-block checkpoints, empty and nonempty log lists, and invalid sizes/counts. For each accepted input, the harness requires exact byte round-trip, rejection under a different stream identity, an interrupted restore, explicit zero-block recovery, duplicate detection for every retained batch, and a byte-identical healthy checkpoint. No network or persistent application effect is involved. This extends existing deterministic golden-vector and maximum-window tests without changing the SDK or its production dependencies.

```sh
cmake -S tests/fuzz -B build/p06-events-fuzz -G Ninja \
  -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCMAKE_CXX_COMPILER=<approved-clang>
cmake --build build/p06-events-fuzz --target fuzz_events --parallel 2
ctest --test-dir build/p06-events-fuzz -R '^fuzz.events$' -V --timeout 120 --no-tests=error
```

Clang 23.1.6; fresh configure passed, build session 13879c2a-1fea-4a57-bd4d-07ea4158ac6c exited 0; test session 6306fa6c-d9ee-4b93-9359-971e00958a10 exited 0, 2/2 including corpus setup and 25,000 executions. Final coverage counters 433, features 718, peak RSS 73 MiB; configured input cap 4096 bytes, not exhaustive testing of every length or the complete format ceiling. ASan/UBSan with detect_leaks=0; no detected failure. The existing full hosted fuzz build includes the new target by construction, but no new hosted run is qualified. This is local defensive property testing, not independent security audit, isolated chain execution, or production acceptance.

## RPC codec campaign (2026-12-11)

Optional rpc profile, build against exact installed Boost 1.83.0 with explicit /usr prefix. Harness tests arbitrary input as response or request params; accepted normalized success JSON must be idempotent under decode/re-encode envelope, accepted params must remain valid structured JSON. Public seed corpus includes large integer/decimal tokens, duplicate escaped keys, null, wrong ID types and nested structures. No network. SDK and header-instantiated SAX code coverage-instrumented; separately built distribution library not instrumented. Run:
```sh
cmake -S tests/fuzz -B build/p02-rpc-fuzz -G Ninja \
  -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCMAKE_CXX_COMPILER=/usr/bin/clang++-23 \
  -DONCHAIN_ENABLE_EXPERIMENTAL_RPC=ON -DONCHAIN_BOOST_JSON_PREFIX=/usr
cmake --build build/p02-rpc-fuzz --target fuzz_rpc --parallel 2
ctest --test-dir build/p02-rpc-fuzz -R '^fuzz.rpc$' -V --timeout 120 --no-tests=error
```
Session 5f027d52-5b1c-4218-a606-3bf1e0e93640 exited 0: 25,000 executions, 2/2 CTest including corpus setup, no detected failures, 17 s campaign, peak RSS 176 MiB, observed coverage counters 1010/features 2742 (not percentage or completeness). Leak detection disabled for fuzz as before. Earlier 80,000 executions were on prior P01 revision, not rerun by this targeted campaign.

## Inbound classification extension (2026-12-11)

The RPC harness additionally classifies arbitrary input with decodeInbound. Accepted responses are checked against the original decodeResponse for exact ID, alternative, result and remote error fields; notification results must round-trip through the normalized JSON check and must not satisfy the response decoder. Added seeds for notifications, mixed envelopes, escaped duplicate keys and uint64 ID bounds. Same 4096-byte harness cap and 25,000-run target; no network. Session f33036a5-b797-477d-a75d-a5ea63956833 exited 0: 25,000 executions, 2/2 including corpus setup, no detected failure, 20 seconds, peak RSS 219 MiB, coverage counters 1205/features 3357 (not percentages). Local fuzz leak detection off, prebuilt Boost binary not instrumented. This is an additional campaign, bringing observed RPC executions across two revisions to 50,000, not a completeness guarantee.

## Public reference projection campaign (2026-12-13)

2026-12-13: server-only P08/P09/P10 supplemental verification. GitHub Actions history cleanup separately completed: 576 removed, remaining 0 confirmed by repository API; no hosted workflow. Added test-only fuzz_reference (Earn catalog projection agreement, Stocks identity/document uniqueness, Verify report correlation and lifetime bounds), synthetic corpus only; corrected two missing direct STL includes after first compile failure (b5c90449-017e-4579-9626-0283cc8c707b). Clang 23 instrumented SDK/harness, ASan/UBSan, 25,000 libFuzzer executions, CTest 2/2 including seed, 30.87 s, peak RSS 335 MiB; no failures detected; leak detection disabled. Same server session 9bf2b157-0436-4a75-bdd1-a1fd341074cb exited 0: GCC 16.2 neutral SDK incremental build, CTest 109/109, actual compiler scan and negative architecture checks PASS. Only production-file change corrects literal newline escapes in Stocks API documentation comments. No new dependencies or public behavior change. Not an exhaustive audit, live identity verification, release acceptance or non-Linux qualification. Emscripten/Android/Apple/Windows toolchains not active in inspected paths; P08/P09 remain open, P10 evidence only, 8/12 accepted.

## Native ENSIP-15 campaign (2026-12-14)

Test-only fuzz_ensip15 uses actual native raw/bounded ENS and Unicode NFC/NFD. Checks accepted normalization idempotence, both canonical conversions, bounded/raw agreement and SDK byte/label limits. No network or new library. Configure existing neutral Clang 23.1.6 RelWithDebInfo build/p06-events-fuzz, build target fuzz_ensip15 --parallel 1, CTest -R '^fuzz[.]ensip15$' --output-on-failure --no-tests=error. Build 40/40; CTest 2/2 including seed, 25,000 executions, 25.12 s, coverage counters 661/features 3351, peak RSS 251 MiB, observed maximum generated length 256 bytes (configured cap 4096). Session 8e311a3b-ca38-4ac8-8861-bc392e88d7d1 exit 0. ASan/UBSan with detect_leaks=0; no observed failures, not exhaustive or external security qualification. See P10_EXIT_REVIEW.md.
