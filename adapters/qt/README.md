# Optional Qt external signer adapter

Source-built development candidate; separate from the core SDK build and installed
SDK component exports. The C++26 module `onchain.adapters.qt.signer` exposes
`onchain::adapters::qt::signer::ExternalSigner`, implementing the existing
`transaction::signing::Signer` contract with a caller-supplied, move-only callback.

The callback receives owning QByteArray copies of the canonical unsigned type-2
preimage, digest, 32-byte chain ID, 20-byte expected signer, block number and
32-byte block hash. These are binary bytes, not text. Return an owning
64-byte compact r || s array and explicit parity 0 or 1, or an existing
SignerError. No implicit conversion from wallet recovery values 27/28,
no normalization of high-S, and no raw key material in the adapter.
The SDK's Signature::fromCompact validates the canonical scalar representation.
Call VerifiedSignature::request with a fresh caller-attested block and explicitly
chosen providers to validate digest and recovered address. This adapter cannot
independently attest simulation, identity, authorization or freshness.

The callback is synchronous and runs on the calling thread. Serialize use,
respect the callback's thread affinity, and do not reenter. The adapter does
not move a QObject to another thread, schedule work, cancel a blocking
external signer, retry, broadcast or own custody. The callback may throw;
propagation or an unknown outcome must be reconciled, never treated as
evidence of no signing. The adapter is not a live wallet, HSM, or QML API.

## Standalone build

Configure this source directory against an already installed SDK and Qt Core:

```sh
cmake -S adapters/qt -B build/qt-signer -G Ninja \
  -DCMAKE_CXX_COMPILER=<approved-compiler> -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_PREFIX_PATH=<installed-sdk-prefix> -DQt6_DIR=<qt6-config-directory>
cmake --build build/qt-signer --parallel 2
```

The static target is `onchain_qt_signer` (build-tree alias
`OnchainBaseSdk::QtSigner`). The adapter is not yet installed/exported as an
independent package. Only TransactionSigning and Qt6::Core are linked;
concrete crypto providers are required only for the opt-in integration tests:

```sh
cmake -S adapters/qt -B build/qt-signer-tests -G Ninja \
  -DCMAKE_CXX_COMPILER=<approved-compiler> -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_PREFIX_PATH=<installed-sdk-prefix> -DQt6_DIR=<qt6-config-directory> \
  -DOnchainBaseSdk_KECCAK_PREFIX=<ethash-prefix> \
  -DOnchainBaseSdk_SECP256K1_PREFIX=<secp256k1-prefix> \
  -DONCHAIN_QT_SIGNER_TESTS=ON
cmake --build build/qt-signer-tests --parallel 2
ctest --test-dir build/qt-signer-tests --output-on-failure --no-tests=error
```

For sanitizer verification, select independently instrumented SDK and provider
prefixes and set ONCHAIN_QT_SIGNER_SANITIZERS=ON. The fixture uses a public,
deterministic non-executable transaction (gas 1), real Keccak and address
recovery, not a live signer. No private key, network access or broadcast.

Linux x86_64 with Qt 6.12.1 and Clang 23.1.6 is the observed development
candidate; other Qt versions/platforms, asynchronous scheduling, mobile,
WASM and package export remain unqualified. See docs/P09_EXIT_REVIEW.md.

## Caller-driven asynchronous session

`AsyncSession` owns one immutable approval and a caller-unique, non-null QUuid.
`begin(current, keccak)` validates the current block and digest before returning
an owning `AsyncRequest`. Treat handoff as potentially dispatched, even before
actual transport submission. Deliver a correlated `AsyncReply` on the same
serialized owner thread using `complete(reply, current, keccak, recovery)`;
the SDK validates the compact signature, rechecks block/digest, and recovers
the expected address using the existing verification path. No external signing
operation is invoked by completion. `cancel()` before handoff is terminal local
cancellation; after handoff it requires reconciliation. An authenticated explicit
rejection is terminal; malformed, mismatched, unknown, unavailable or otherwise
failed replies require reconciliation. Duplicate/early/late replies cannot
restart or change a terminal attempt. The caller owns the UUID uniqueness,
transport authentication, timing, external cancellation, serialized event
routing and durable reconciliation evidence. No worker, implicit timer, retry,
remote cancellation guarantee or live wallet is supplied. Qt event-loop tests
use QTimer delivery with an owned session and public fixed signature fixture.
