# SYN-013 namespace and lookup audit

Date: 2026-12-11. Authority: [ai-for-modern-cpp efea260e0e1412bf476f5b90ec66551ec159e6af](https://github.com/thecompez/ai-for-modern-cpp/tree/efea260e0e1412bf476f5b90ec66551ec159e6af). The checkout and remote main matched. Reviewed upstream AGENTS.md, the complete NAMESPACE_USAGE.md and namespace evals, and the diff from the previously pinned revision (CPP_ENGINEERING, MODULES, SYNTAX_AND_STYLE and routing/review changes; other previously read applicable guides unchanged).

## Scope and findings

| Unit | Classification | Decision |
|---|---|---|
| src/core/core.cppm | Module interface | Explicit standard types and owning exported namespace; no directives; retained |
| src/core/core.cpp | Implementation | Owning namespace, local helpers, explicit standard names and member definitions; retained |
| src/encoding/rlp.cppm | Module interface | Explicit standard types, owning namespace; retained |
| src/encoding/rlp.cpp | Implementation | Owning namespace, qualified standard names; retained |
| tests/core_tests.cpp | Private test TU | Existing selective project-owned declarations and intentional enum qualifications; retained |
| tests/rlp_tests.cpp | Private test TU | Existing meaningful RLP alias in anonymous namespace; retained |
| tests/consumer/main.cpp | Entry point | Function-local UInt256 using-declaration and RLP alias |
| README.md | Consumer example | Function-local selective UInt256 declaration |

Generated and third-party units excluded. No broad using-directives introduced. Public module exports, interface definitions and library implementation sources were not changed by this audit. Static member lookup is unchanged because the selected UInt256 declaration is the same type. RLP alias retains qualified function lookup; no new ADL candidates or overloads are introduced. Qualified std names, enum members and member definitions remain deliberate. No declaration ownership or linkage change. Existing compile-time type distinctions and behavioral tests remain intact. The earlier neutral namespace migration is a separate intentional pre-release API/ABI change, not a consequence of SYN-013.

## Verification

Incremental production build unchanged (Ninja no work); CTest 5/5, installed consumer rebuilt and executed 1/1. Lexical and actual CMake/P1689 checks and their forbidden-edge/cycle rejection tests passed. Source formatter verified affected consumer; final all-source format check and Git whitespace check required before delivery. No separate ABI binary comparison claimed; library sources and objects were unchanged within this audit. Other compilers/platforms and leak detection remain unverified. Continue SYN-013 review on every new module and importer.

## P03 transaction and signing increments

The transaction and signing module interfaces retain explicit standard and cross-subsystem types, with no using-directives. Implementation definitions remain within owning namespaces; transaction implementation's RLP alias and signed envelope implementation's function-local RLP alias preserve qualified calls and exclude new ADL candidates. Tests use selective declarations and meaningful subsystem aliases. No lookup rewrite or public re-export was introduced. Neutral and combined provider builds, installed importers, actual/negative graph tests passed through the signed envelope local increment; hosted formatting pending on the envelope candidate. Existing API changes are additive; no independent binary ABI comparison.

RPC simulation module: exported namespace remains owning onchain::evm::transaction::rpc. Explicit onchain::rpc qualifications disambiguate the adjacent RPC subsystem; implementation uses scoped aliases for codec/client and RLP. Standard names remain qualified; no using-directives or re-exports. Clang module comparison failure resolved by direct chrono inclusion rather than altering name lookup. Neutral/RPC builds, installed consumers and lexical/actual graph checks passed.
