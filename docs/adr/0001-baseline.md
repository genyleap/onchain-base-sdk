# ADR-0001 — Modular EVM core with Base-first qualification

Status: accepted as the approved architectural direction; implementation details subject to evidence.
Date: 2026-12-11

Context: reuse across unrelated C++ applications without framework or chain lock-in; Base is the first requested target. Security-sensitive financial amounts and untrusted input require explicit boundaries.

Alternatives: a Base-only REST wrapper (small but limits EVM reuse); a monolithic EVM library (simple initial build but couples optional dependencies); independently deployed services (unneeded operational cost).

Decision: framework-independent C++26 modular library with stable typed core, protocol modules and opt-in adapters. First deliver deterministic core and Base read-only vertical slice, then transaction signing and submission. No implicit custody or production actions. Use CMake module file sets and standard install/export qualification. Keep minimal owning standard headers in global module fragments by default; import std requires separate qualification and explicit approval. Prefer standard facilities and existing audited crypto; no speculative dependency.

Consequences: more boundary tests and packaging qualification, but smaller consumer dependency sets and independent evolvability. No universal binary C++ module compatibility promise; source/build-toolchain matrix is explicit. Crypto backend and async public contract remain separate decisions before implementation.

Evidence: pinned engineering authority and user-approved architecture; no compiled implementation yet.
Revisit: dependency fitness fails, compiler/platform constraints change, or real consumers need a different boundary.
Related: Q01–Q08, P00–P11.
