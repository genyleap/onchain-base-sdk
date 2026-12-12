# ADR-0070 — Optional Qt external signer adapter

Status: superseded by ADR-0072 after owner-directed removal of Qt-specific adapters. Historical evidence only.
Date: 2026-12-12.
Authority: ai-for-modern-cpp efea260e0e1412bf476f5b90ec66551ec159e6af.
Related: ADR-0025, ADR-0040, P09.

## Decision

Keep the existing synchronous Signer and immutable approval contract. Put the
optional Qt adapter in its own source-built CMake project, adapters/qt.
The only application-facing framework dependency is Qt Core; the base SDK
does not discover Qt or export the adapter as a default component. The
adapter module imports Core, Crypto and TransactionSigning; no reverse
edges, RPC, transport, storage or provider implementation dependency.
Concrete Keccak and secp256k1 implementations are explicitly selected only
by the opt-in verification executable.

Copy the exact canonical preimage, digest, chain ID, expected signer and
attested approval block to owning QByteArray values for a caller-selected
synchronous callback. Accept exactly 64 compact bytes and explicit parity
0 or 1; reuse the SDK's canonical low-S scalar validation, then require the
existing VerifiedSignature::request path for approval/digest/recovery
verification. No new signing algorithm, custody, retry, broadcast or
automatic authorization. Preserve typed signer errors; callback exceptions
propagate under the original contract. No event-loop assumptions, worker
thread dispatch or cancellation promise; the caller controls serialization,
thread affinity and reconciliation. No live wallet interoperability claim.

## Verification

Fresh standalone Linux configure/build with installed SDK, Qt 6.12.1 and
Clang 23.1.6; normal and SDK/adapter/provider ASan/UBSan integration tests
12/12 each (leaks disabled), exact public deterministic signature and
transaction hash, malformed lengths, parity, zero scalar, high-S, stale
approval, wrong recovered address, missing callback, rejection, unknown
outcome, and propagated exception. The callback captures owning request
data and is counted; no automatic retry. Fresh provider-free neutral SDK
prefix configure/build succeeds with tests disabled; no concrete providers
or network/storage components needed by the adapter. Actual compiler P1689
import sets checked; root lexical graph unchanged. Qt itself is not
instrumented. No package export, Android/iOS/WASM execution, Qt GUI/QML
or production sign-off. See VERIFICATION.md and P09_EXIT_REVIEW.md.
