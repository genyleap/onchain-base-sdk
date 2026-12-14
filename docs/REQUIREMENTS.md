# Product requirements

## Approved intent

onchain-base-sdk is a standalone native C++26 library, usable by independent C++ applications as well as Genyleap products. Base is the first network; EVM semantics remain independent of Base-specific APIs. The SDK is framework-neutral: no Qt dependency or framework-specific adapter in this repository, and no mandatory JS runtime, database, service process, or wallet custody.

## Actors and flows

- Application developers: import selected modules; query balances, blocks, logs and contracts; construct typed transactions.
- Wallet owners and authorized signers: inspect/approve/sign prepared requests; the SDK never silently authorizes or stores keys.
- Infrastructure operators: configure endpoints, cancellation, deadlines, limits and telemetry without exposing secrets.
- Integrators: use optional payment, attribution, identity, Base service and framework-neutral signer contracts; framework-specific bindings belong in independent integration projects.

## In-scope roadmap

Core fixed-width values and checked conversion; EVM codecs and crypto; HTTP/WebSocket and JSON-RPC; transaction lifecycle and signing; typed contracts and tokens; Base extensions including ERC-8021; event/reorg handling; payments and x402; versioned Base services; platform adapters; distribution and qualification. No chain expansion claimed until separately qualified.

## Native implementation policy

Owner directive (2026-12-14): all new SDK behavior is implemented with native
C++26 and the standard library, with no additional external library or language
runtime. ENSIP-15 uses versioned immutable Unicode/ENS reference data compiled
into project-owned C++ code. No Zig or foreign normalization dependency. Existing
explicit provider policies remain in force, including the OpenSSL floor below.

## Network provider version policy

Owner requirement (2026-12-14): every SDK surface using OpenSSL requires
OpenSSL 3.5 or newer at configure, installed-package consumption, compile
and runtime initialization. This minimum is not a security approval for
every patch release. An explicitly selected compatible and security-qualified
provider prefix is required; old system installations must not be accepted
as a fallback. Source and installed configurations must also reject
pre-existing imported library targets inconsistent with the explicit selection.
The network-neutral SDK retains no OpenSSL dependency.
Historical OpenSSL 3.0 development evidence does not qualify this profile.

## Measurable acceptance scenarios

| ID | Stimulus | Required response and evidence |
|---|---|---|
| Q01 | malformed or oversized hexadecimal, ABI or RPC input | Typed failure; no out-of-bounds read, truncation, overflow or unbounded allocation; boundary/fuzz tests |
| Q02 | 256-bit amount at maximum or overflow | Exact round-trip; checked overflow fails; golden vectors and boundary tests |
| Q03 | wrong network or signer | No signing/submission; explicit typed failure; negative contract tests |
| Q04 | transport deadline, cancellation, rate limit or malformed reply | Bounded operation, cancellation honored, classified error; deterministic fake transport tests |
| Q05 | ambiguous transaction submission or reorg | Preserve identity; reconcile by hash/nonce; no blind new-nonce retry; integration and fault tests |
| Q06 | core-only consumer | CMake configure/build/import succeeds without Qt, network or cryptography providers; consumer smoke |
| Q07 | selected supported platform | Clean build, all enabled tests and documented limitations for exact toolchain |
| Q08 | forbidden module dependency or cycle | Fitness gate fails for deliberately invalid graph and passes for observed valid build graph |

Latency/throughput budgets and SLOs are not yet approved; benchmark workloads before selecting them. Apache-2.0 is the proposed distribution license, not yet a published license. Initial development is isolated; no Mainnet writes, production deployments, custody service, blockchain node or hosted API are required.


## Owner-approved ecosystem extension (2026-12-14)

Preserve the accepted P00–P11 baseline. Extension E01–E05 adds version-bound
account abstraction, sponsored operations, Base standard bridging, sub-second
canonical data (Denim replaces retired Flashblocks), and explicitly enumerated
typed financial protocol interfaces. The canonical
acceptance register is ROADMAP.md. No autonomous financial authorization,
custody, hidden fallback or new external runtime/library dependency.
E01 uses independently selected chain, EntryPoint and account signing policy;
E02 validates sponsor/service identity and operation correlation separately.
Bridge and sub-second canonical block observations never imply finality. Each
financial protocol requires its own authenticated deployment, ABI and
slippage/limit/approval policy. Arbitrary third-party coverage is not implied.
