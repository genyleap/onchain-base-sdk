# Verification evidence

## 2026-12-11: initial core and rename

Authority checkout: 6f8e24ec1d88320402a7d39d8b9fef4a5063cdbf.
Toolchain: Clang 23.1.6, CMake 4.5.1, Ninja 1.11.1; Ubuntu clang-format 18.1.3.
Initial core owns Address, Hash256 and UInt256; strict length/prefix/digit checks, canonical quantity encoding and checked addition/subtraction. No external library dependencies.

After renaming project and directory, fresh configure, all 10 build steps, four CTest cases and three-file formatter/layout gate passed (exit 0).

```sh
cmake -S . -B build/rename-debug -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER=/usr/bin/clang++-23
cmake --build build/rename-debug --parallel 2 --target all
ctest --test-dir build/rename-debug --output-on-failure --no-tests=error
python3 /opt/genyleap/ai-for-modern-cpp/scripts/check-format.py --clang-format /usr/bin/clang-format-18 /opt/genyleap/onchain-base-sdk/src/core/core.cppm /opt/genyleap/onchain-base-sdk/src/core/core.cpp /opt/genyleap/onchain-base-sdk/tests/core_tests.cpp
```

CTest: core.address, core.hash, core.quantity, core.arithmetic all passed. The CMake test executable imports the public core module. This is not an independent installed consumer test.

NOT VERIFIED: full P00 acceptance, architecture fitness and negative graph tests, install/export package, sanitizers, release readiness, other platforms, live Base integration. No cryptography or signing implemented. The pinned policy and relevant guides were consulted; full conformance is not established by formatting and four tests.
