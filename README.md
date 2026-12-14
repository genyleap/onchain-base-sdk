# Onchain SDK for Base

**Build onchain. Build natively.**

An independent, community-developed native C++26 SDK for Base and EVM-compatible networks. Maintained by Genyleap; not an official Base product or endorsement.

## Quick start

```cmake
find_package(OnchainBaseSdk 0.1.0 EXACT CONFIG REQUIRED)
target_link_libraries(MyApp PRIVATE OnchainBaseSdk::Core)
set_property(TARGET MyApp PROPERTY CXX_SCAN_FOR_MODULES ON)
```

```cpp
import onchain.core;

int main()
{
    using onchain::core::UInt256;

    const auto amount = UInt256::fromQuantity("0x100");
    return amount ? 0 : 1;
}
```

Current implementation: deterministic core values, checked arithmetic, bounded canonical RLP and strict Solidity ABI for all integer widths, address, bool, fixed/dynamic bytes, UTF-8 strings, exact scaled fixed-point numbers, function values, fixed/dynamic arrays and nested tuples (`onchain.encoding.abi`, `OnchainBaseSdk::Abi`). Provider-independent signature validation, Keccak/recovery contracts and selector/address helpers are available in `onchain.crypto` (`OnchainBaseSdk::Crypto`); experimental opt-in secp256k1 0.8.0 recovery (`onchain.crypto.secp256k1`) and ethash 1.1.0 Ethereum Keccak-256 (`onchain.crypto.keccak`) adapters are available, but source signature/security qualification remains pending. The initial bounded asynchronous transport contract is available in `onchain.transport` (`OnchainBaseSdk::Transport`); an experimental bounded offline JSON-RPC 2.0 codec (`onchain.rpc.codec`, `OnchainBaseSdk::RpcCodec`) is available with an explicit Boost.JSON 1.83.0 candidate installation. The experimental asynchronous RPC client (`onchain.rpc.client`, `OnchainBaseSdk::RpcClient`) composes this codec with a caller-supplied transport. An experimental single-exchange HTTPS adapter (`onchain.transport.https`, `OnchainBaseSdk::Https`) uses caller-polled I/O, an explicit numeric route or opt-in asynchronous system name resolution, and authenticated DNS identity with Boost 1.83.0 and OpenSSL 3.5 or newer, from explicit provider prefixes. An experimental one-shot WSS text transport (`onchain.transport.websocket`, `OnchainBaseSdk::Wss`) uses explicit numeric routing, authenticated TLS and bounded message reads. The same Wss component also provides WssSession for sequential persistent text exchanges on one verified connection, with independent connect/send/receive/close operations. The RpcCodec component also exposes SessionRouter for bounded single-flight response correlation and registered subscription notification routing, composed explicitly by the caller with WssSession. No concurrent session I/O, automatic subscription dispatcher, default crypto provider or key custody is provided. Framework-neutral external signer integration is available through the existing `TransactionSigning` component; see [External signing](docs/EXTERNAL_SIGNING.md).

## Read-only Base Sepolia smoke test

The installed SDK has successfully queried the public Base Sepolia endpoint using verified HTTPS, system name resolution, correlated JSON-RPC and exact UInt256 quantities. See [P02 exit review](docs/P02_EXIT_REVIEW.md). The optional installed consumer in `tests/consumer/base-sepolia` runs an offline check by default; enable `ONCHAIN_RUN_LIVE_SEPOLIA=ON` explicitly to run its two read-only requests. Public endpoints do not provide WebSocket subscriptions; live WSS requires a separately configured provider. No wallet or private key is required.

## Platform support

The SDK is designed for native cross-platform use, not Linux-only use. Linux x86-64 is the currently verified development baseline; macOS and Windows (x64/arm64) are automatic CI qualification candidates. Other targets and optional components require separate evidence before support is claimed. The opt-in native `FileJournal` (`OnchainBaseSdk::Journal`) implements the platform-independent transaction reservation contract; Linux is the established backend; macOS/APFS and Windows/NTFS are qualification candidates. Other platforms may supply their own `AttemptJournal` until native storage is qualified. See [Compatibility](docs/COMPATIBILITY.md) for the platform boundaries.

## Development

```sh
cmake -S . -B build/local -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_BUILD_TYPE=Debug
cmake --build build/local
ctest --test-dir build/local --output-on-failure --no-tests=error
cmake --install build/local --prefix /path/to/sdk
```

- [Public API](docs/API.md)
- [Compatibility](docs/COMPATIBILITY.md)
- [Dependency qualification](docs/DEPENDENCIES.md)
- [Independent CI and qualification](docs/CI.md)
- [Architecture](docs/ARCHITECTURE.md)
- [Roadmap](docs/ROADMAP.md)
- [Verification](docs/VERIFICATION.md)
- [Brand direction](docs/BRAND.md)
- [Engineering rules](AGENTS.md)
- [Threat model](docs/THREAT_MODEL.md)
- [Execution checkpoint](docs/EXECUTION_STATE.md)

No real-money transactions or automatic key custody. The project is pre-release; compatibility and security qualification are limited to recorded evidence.
