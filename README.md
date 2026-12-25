<img width="1792" height="1008" alt="add-the-word-native" src="https://github.com/user-attachments/assets/81bf39d6-fa73-4bdb-a4c5-31a5d17da267" />

# Onchain SDK for Base

**Build onchain. Build natively.**

A toolkit for building on Base and other EVM-compatible networks. Work with tokens, prepare smart-contract calls, and assemble transactions. Start offline, then connect an RPC provider or external signer when your app needs one.

Maintained by Genyleap. This is an independent, pre-release project, not an official Base product or endorsement.

## Quick start

Prepare a read-only ERC-20 `balanceOf(address)` call for [Genyleap’s GENY token](https://genyleap.com/token) on Base Mainnet. Replace the example owner address with the account you want to query. The program builds calldata offline; it does not connect to a wallet or send a request.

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

find_package(OnchainBaseSdk 0.1.0 EXACT CONFIG REQUIRED COMPONENTS Erc20)
add_executable(onchain-quickstart main.cpp)
target_link_libraries(onchain-quickstart PRIVATE OnchainBaseSdk::Core OnchainBaseSdk::Erc20)
set_target_properties(onchain-quickstart PROPERTIES
    CXX_SCAN_FOR_MODULES ON
    CXX_EXTENSIONS OFF)
```

**`main.cpp`**

```cpp
#include <cstdio>
#include <expected>
#include <print>
#include <string>
#include <vector>

import onchain.core;
import onchain.evm.contract;
import onchain.evm.contract.erc20;

namespace erc20 = onchain::evm::contract::erc20;

int main()
{
    using onchain::core::Address;
    using onchain::core::UInt256;

    const auto base = UInt256::fromQuantity("0x2105"); // Base Mainnet, 8453
    const auto geny = Address::fromHex("0x2a3d6f8c1fc4acdcf3a75d19b445bae02f03676b");
    const auto owner = Address::fromHex("0x1111111111111111111111111111111111111111");
    if (!base || !geny || !owner) {
        std::println(stderr, "Invalid chain ID or address");
        return 1;
    }

    const auto call = erc20::balanceOf({*base, *geny}, *owner);
    if (!call) {
        std::println(stderr, "Could not prepare GENY balanceOf");
        return 2;
    }

    std::println("to:   {}", call->target.address.toHex());
    std::print("data: 0x");
    for (const auto byte : call->calldata) {
        std::print("{:02x}", byte);
    }
    std::println();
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
to:   0x2a3d6f8c1fc4acdcf3a75d19b445bae02f03676b
data: 0x70a082310000000000000000000000001111111111111111111111111111111111111111
```

Use the printed `to` and `data` as the call object in `eth_call` on Base Mainnet. Its response is the balance in GENY base units; `erc20::decodeAmount` accepts the decoded response bytes. See the [GENY developer guide](https://docs.genyleap.com/geny-token/developers?lang=en) for network and token details.

## What to use next

| Task | C++ module | CMake target |
| --- | --- | --- |
| Parse addresses and exact 256-bit quantities | `onchain.core` | `OnchainBaseSdk::Core` |
| Encode and decode canonical RLP | `onchain.encoding.rlp` | `OnchainBaseSdk::Rlp` |
| Work with Solidity ABI values | `onchain.encoding.abi` | `OnchainBaseSdk::Abi` |
| Use nested tuple and array schemas | `onchain.encoding.abi.aggregate` | `OnchainBaseSdk::AbiAggregate` |
| Prepare ERC-20 calls such as `balanceOf` | `onchain.evm.contract.erc20` | `OnchainBaseSdk::Erc20` |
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
