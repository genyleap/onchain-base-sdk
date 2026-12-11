# Public API (pre-release)

## CMake

Install to a consumer-controlled prefix. Use the same qualified compiler and standard-library configuration; cross-toolchain module or static-library ABI compatibility is not claimed.

```cmake
find_package(OnchainBaseSdk 0.1.0 EXACT CONFIG REQUIRED)
target_link_libraries(MyApp PRIVATE OnchainBaseSdk::Core OnchainBaseSdk::Rlp)
set_property(TARGET MyApp PROPERTY CXX_SCAN_FOR_MODULES ON)
```

## Available modules

| Import | Namespace | CMake target |
|---|---|---|
| onchain.core | onchain::core | OnchainBaseSdk::Core |
| onchain.encoding.rlp | onchain::encoding::rlp | OnchainBaseSdk::Rlp |

Core exports Address, Hash256, UInt256 and typed parse/arithmetic errors. Address parsing does not validate ERC-55 checksums. UInt256 uses exact base-unit integers and checked addition/subtraction.

RLP exports encodeBytes and decodeBytes. These encode/decode exactly one canonical RLP byte string, with a 1 MiB payload limit. Decode rejects lists, truncated or noncanonical lengths and encodings, trailing data and oversized payload. Integer interpretation and nested lists are not implemented yet. Calls borrow input only synchronously and return owning vectors; recoverable errors use std::expected, allocation failures may throw. Include owning standard headers for standard-library operations used by consumers (e.g. <vector> for vector comparison); project imports are not a replacement for standard-library headers.

Protocol reference: https://ethereum.org/developers/docs/data-structures-and-encoding/rlp/

No RPC, contract interaction, signing, wallet custody or payments are available yet.
