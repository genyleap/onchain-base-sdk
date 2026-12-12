# ADR-0054: Solidity ABI JSON To C++26 Call Bindings

- Status: Accepted for bounded development
- Date: 2026-12-12
- Scope: P04 ABI binding generation increment

## Context

The flat and aggregate ABI codecs provide canonical, bounded runtime encoding, while Contract owns selector-prefixed call preparation. Requiring every consumer to manually duplicate selector constants, tuple schemas and Node construction would make these existing boundaries error-prone. The SDK needs a developer-time bridge from the compiler's ABI JSON artifact to those APIs without adding parsing or code-generation dependencies to the installed runtime.

## Decision

Add `tools/abi_codegen.py`, a Python 3.10+ standard-library-only build-time utility. It accepts a Solidity ABI JSON array or an artifact object with an `abi` array and emits a C++26 module interface and implementation. It computes canonical Solidity function signatures and four-byte selectors using Ethereum Keccak-256 padding, not NIST SHA3-256.

Supported inputs are address, bool, signed/unsigned integers with valid ABI widths, bytes1..bytes32, dynamic bytes, string, function values, tuples, and recursively nested fixed/dynamic arrays. Generated tuple structs retain declaration order; arrays use owning vectors while the runtime schema enforces fixed lengths. Generated functions preflight expanded value-node and aggregate dynamic-byte budgets before allocating owning ABI nodes, then create bounded aggregate schema/value trees and call the existing `aggregate::encode` and `contract::bindCall`. Schema node count is capped at the aggregate codec's 4,096-node limit. The generator emits fully qualified public type names and keeps codec aliases/helpers inside an unnamed implementation namespace.

The parser rejects oversized input, duplicate JSON keys, malformed entries/parameters, unsupported types, invalid integer/bytes widths, excessive parameter/depth/array counts, duplicate canonical signatures, four-byte selector collisions and payable methods. The generated C++ API inherits aggregate codec limits and typed errors. The script is installed at `share/OnchainBaseSdk/tools/abi_codegen.py`; it is not linked into the SDK and adds no runtime Python requirement.

## Explicit Non-Goals

- Return-value decoder generation, output projection or generated result structs.
- Events, custom errors, constructors, fallback and receive bindings.
- Payable call value, transaction signing, RPC, wallet integration or submission.
- ABI packed encoding or source-language bindings other than C++26 modules.
- Runtime ABI JSON parsing or dynamic reflection.

## Alternatives

The initial bounded slice deferred generated return decoders and result structs; ADR-0056 supersedes that deferral with strict output decoding based on the existing aggregate decoder.


- Hand-authored selector constants and schema trees: rejected as repetitive and vulnerable to canonical-signature drift.
- Runtime JSON parsing/reflection: rejected because it adds a runtime dependency and moves ABI interpretation into the application.
- Generate a private ABI codec per contract: rejected because the existing aggregate codec already owns canonical nested offsets, bounds and validation.
- Generate result decoding in this increment: deferred to a separate decision after the read/result API is designed.

## Verification

A generated fixture is compiled as a real C++26 module with Clang 23 and imported by an independent test executable. Golden tests verify transfer selector/words, overloaded selectors, ERC-1155-style dynamic arrays, nested tuples, dynamic bytes, signed/fixed/function scalar representations, fixed-array cardinality, copy ownership and early oversized byte/value-node rejection. Python tests cover Ethereum Keccak vectors, canonical signatures, artifact wrappers, duplicate JSON keys, overload naming, malformed parameter objects, reserved-name collisions, array-depth bounds and CLI output. Architecture checks include the generated module and its implementation unit.

See `docs/VERIFICATION.md`. This increment does not claim deployed-contract execution or return-value decoding.
