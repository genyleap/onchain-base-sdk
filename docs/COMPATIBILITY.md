# Compatibility

Current verified host: Linux x86-64, Clang 23.1.6, libstdc++ 14 (observed include path), CMake 4.5.1, Ninja 1.11.1. C++26 draft language mode, project-owned modules, minimal standard headers. No import std, draft contracts, or compiler-specific crypto.

Verified: clean Debug configure/build, independent installed package consumer using same compiler/STL, architecture checks, ASan/UBSan with leak detection off. Release, other compilers/platforms (macOS, Windows, Android, iOS, WebAssembly), cross-toolchain static archive ABI and LeakSanitizer are NOT VERIFIED.

Use CMake package exact version 0.1.0 for the pre-release API. Installed module interface source is rebuilt by the consumer; no precompiled BMI portability promise. CMake currently requires Ninja and Clang 22+ or GCC 15+ as candidate toolchains; only the above configuration is qualified.

SDK core, RLP, ABI, ABI Aggregate and provider-independent Crypto have no mandatory Qt or external library dependencies. The experimental Secp256k1 and Keccak components are disabled by default, require explicit 0.8.0 libsecp256k1 and 1.1.0 ethash provider prefixes respectively at build and import, and are tested only on the qualified Linux host. SDK sanitizer flags instrument SDK code/tests; external archives require separate instrumented builds. Both pinned candidate C archives were rebuilt with ASan/UBSan and the combined 21-test suite passed. LeakSanitizer timed out under the current runner's ptrace restriction; other platforms remain unverified. Python 3 and clang-format 18 are development/verification tools, not SDK runtime dependencies.
