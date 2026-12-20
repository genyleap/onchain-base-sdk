# Onchain SDK for Base

**Build onchain. Build natively.**

A native C++26 SDK for Base and EVM-compatible networks. Use C++ modules to work with exact onchain values, encode Solidity calls, and assemble EVM transactions. Start offline; add a transport or an external signer only when you need one.

Maintained by Genyleap. This is an independent, pre-release project, not an official Base product or endorsement.

## Quick start

This example encodes `(uint256, bool)` as Solidity ABI data, decodes it, and checks the round trip. It needs no wallet, RPC endpoint, or private key.

### 1. Build and install the SDK

Use CMake 4.5+, Ninja, and a C++26 toolchain that passes the SDK's compiler and standard-library probes. GCC 15+ and upstream Clang 22+ are configure-time candidates; see [Compatibility](docs/COMPATIBILITY.md) for verified configurations.

```sh
git clone https://github.com/genyleap/onchain-base-sdk.git
cd onchain-base-sdk
sdk_prefix="$PWD/build/install"
cmake -S . -B build/sdk -G Ninja -DCMAKE_CXX_COMPILER=g++ -DCMAKE_BUILD_TYPE=Release
cmake --build build/sdk
cmake --install build/sdk --prefix "$sdk_prefix"
```

### 2. Create a consumer

In a separate folder, create these two files. Use the same compiler and standard library as the SDK.

**`CMakeLists.txt`**

```cmake
cmake_minimum_required(VERSION 4.5)
project(OnchainQuickstart LANGUAGES CXX)

find_package(OnchainBaseSdk 0.1.0 EXACT CONFIG REQUIRED)
add_executable(onchain-quickstart main.cpp)
target_link_libraries(onchain-quickstart PRIVATE OnchainBaseSdk::Core OnchainBaseSdk::Abi)
set_target_properties(onchain-quickstart PROPERTIES
    CXX_SCAN_FOR_MODULES ON
    CXX_EXTENSIONS OFF)
```

**`main.cpp`**

```cpp
#include <array>
#include <cstdint>
#include <expected>
#include <iostream>
#include <string>
#include <variant>
#include <vector>

import onchain.core;
import onchain.encoding.abi;

namespace abi = onchain::encoding::abi;

int main()
{
    const auto amount = onchain::core::UInt256::fromQuantity("0x100");
    if (!amount) {
        return 1;
    }

    const abi::Values values{*amount, true};
    constexpr std::array types{abi::Type::UInt256, abi::Type::Bool};
    const auto encoded = abi::encode(values);
    if (!encoded) {
        return 2;
    }

    const auto decoded = abi::decode(types, *encoded);
    if (!decoded || *decoded != values) {
        return 3;
    }

    std::cout << amount->toDecimal() << " encoded in " << encoded->size() << " bytes\n";
    return 0;
}
```

### 3. Build and run

From the consumer folder, in the same shell where `sdk_prefix` is set:

```sh
cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER=g++ -DCMAKE_PREFIX_PATH="$sdk_prefix"
cmake --build build
./build/onchain-quickstart
```

Expected output on Linux:

```text
256 encoded in 64 bytes
```

## What to use next

| Task | C++ module | CMake target |
| --- | --- | --- |
| Parse addresses and exact 256-bit quantities | `onchain.core` | `OnchainBaseSdk::Core` |
| Encode and decode canonical RLP | `onchain.encoding.rlp` | `OnchainBaseSdk::Rlp` |
| Work with Solidity ABI values | `onchain.encoding.abi` | `OnchainBaseSdk::Abi` |
| Use nested tuple and array schemas | `onchain.encoding.abi.aggregate` | `OnchainBaseSdk::AbiAggregate` |
| Assemble EVM transaction data | `onchain.evm.transaction` | `OnchainBaseSdk::Transaction` |
| Connect an external signer | `onchain.evm.transaction.signing` | `OnchainBaseSdk::TransactionSigning` |
| Send asynchronous JSON-RPC requests with a caller-supplied transport | `onchain.rpc.client` | `OnchainBaseSdk::RpcClient` (experimental) |

See the [API reference](docs/API.md) for additional components and [External signing](docs/EXTERNAL_SIGNING.md) for the signer contract. The SDK does not provide a default signer, automatic key custody, or an automatic subscription dispatcher. Experimental HTTPS, WSS, JSON-RPC, and crypto provider adapters are opt-in; see [Dependency qualification](docs/DEPENDENCIES.md) before enabling them.

## Read Base Sepolia without a wallet

The installed consumer in [`tests/consumer/base-sepolia`](tests/consumer/base-sepolia) uses offline fixtures by default. Configure that consumer with `ONCHAIN_RUN_LIVE_SEPOLIA=ON` to opt into two read-only requests. The [P02 exit review](docs/P02_EXIT_REVIEW.md) records the HTTPS check and its limits. Live WebSocket subscriptions require a separately configured provider.

## Verification and platform status

`ctest --test-dir build/sdk --output-on-failure --no-tests=error` runs the SDK test suite after a test-enabled build. Linux x86-64 is the verified development baseline. macOS and Windows are qualification targets, not claims of current platform support. Optional components and adapters have separate verification requirements. This quick start does not sign or send a transaction.

- [Compatibility](docs/COMPATIBILITY.md) · [Verification](docs/VERIFICATION.md) · [Independent qualification](docs/CI.md) · [Threat model](docs/THREAT_MODEL.md)
- [Architecture](docs/ARCHITECTURE.md) · [Roadmap](docs/ROADMAP.md) · [Execution checkpoint](docs/EXECUTION_STATE.md) · [Engineering rules](AGENTS.md) · [Brand direction](docs/BRAND.md)
