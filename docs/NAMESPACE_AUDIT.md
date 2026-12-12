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

## P04 Contract and ERC-20 modules (2026-12-12)

| Unit | Classification | Decision |
|---|---|---|
| src/evm/contract/contract.cppm | Module interface | Exported owning onchain::evm::contract namespace; project and standard names explicit; no using-directives |
| src/evm/contract/contract.cpp | Module implementation | Definitions remain in owning namespace; Core and ABI names explicitly qualified; no lookup broadening |
| src/evm/contract/erc20.cppm | Module interface | Exported owning onchain::evm::contract::erc20 namespace; selective public type aliases only; no directives or re-exports |
| src/evm/contract/erc20.cpp | Module implementation | Private ABI namespace alias and Selector type alias in unnamed namespace; ABI calls remain qualified; no broad directives |
| tests/erc20_tests.cpp | Private test TU | Narrow aliases for Core/ABI/Contract/ERC-20 inside unnamed namespace; no using-directives |

No name-lookup migration was needed. The abi alias is implementation-local and preserves qualified lookup; it does not introduce unqualified calls or new ADL candidates. The Failure/PreparedCall aliases are deliberate public type vocabulary, not namespace imports. Module ownership, overload resolution, exported API and ABI were not changed by namespace cleanup. The CMake/P1689 graph confirms Contract -> Core + ABI and Erc20 -> Core + ABI + Contract, with independent installed importers.

Verification: combined normal and ASan/UBSan CTest 65/65 each (LeakSanitizer disabled due runner limitations), installed consumer 13/13, actual/negative architecture graph PASS across secp256k1, keccak, rpc, journal and journal_rpc profiles; default actual/negative graph PASS. Additional focused rerun: ERC-20 ASan/UBSan 3/3 and installed ERC-20 consumer 3/3. Formatting remains hosted-CI evidence; local clang-format-18 invocation is not permitted by the remote command policy. No separate binary ABI comparison or non-Linux qualification is claimed.

## P04 ERC-721 and ERC-1155 modules (2026-12-12)

| Unit | Classification | Decision |
|---|---|---|
| src/evm/contract/erc721.cppm | Module interface | Owning exported onchain::evm::contract::erc721 namespace; explicit imported project types; no using-directives |
| src/evm/contract/erc721.cpp | Module implementation | Owning namespace; implementation-local ABI alias and Selector type alias in unnamed namespace; qualified codec calls |
| src/evm/contract/erc1155.cppm | Module interface | Owning exported onchain::evm::contract::erc1155 namespace; public bounded batch constant and local error enum; no re-exports |
| src/evm/contract/erc1155.cpp | Module implementation | Private ABI/aggregate aliases, Selector type alias and schema helpers in unnamed namespace; no broad directives |
| tests/erc721_tests.cpp | Private test TU | Narrow Core/ABI/Contract/ERC-721 aliases inside unnamed namespace |
| tests/erc1155_tests.cpp | Private test TU | Narrow Core/ABI/Contract/ERC-1155 aliases inside unnamed namespace |

No namespace migration was required. Aliases remain translation-unit local and preserve qualified lookup. No using-directives, public namespace imports, module re-exports, ADL candidate changes, overload changes or ownership/linkage changes were introduced. Erc1155's dependency on AbiAggregate is explicit in both CMake and the architecture manifest. Verification: combined normal and ASan/UBSan CTest 71/71 each (LeakSanitizer disabled due runner limitation), installed consumer 19/19, and lexical/actual/negative graph checks PASS across all enabled profiles. No separate binary ABI comparison or non-Linux qualification is claimed.

## P04 generated ABI module

`tools/abi_codegen.py` emits the configured exported namespace directly and fully qualifies SDK public types (`onchain::core`, `onchain::encoding::abi`, `onchain::evm::contract`). Codec aliases, selector storage, schema/node helpers and the shared preparation routine remain in the generated implementation's unnamed namespace. Generated public function names are sanitized against C++ keywords, overloads receive selector suffixes, reserved/helper names are isolated, and residual collisions are disambiguated deterministically. No broad using-directive, public using-declaration, global namespace alias, re-export or ADL-sensitive wrapper is emitted. The generated implementation imports its primary module and uses the same owner, which is explicitly recorded as an implementation unit in architecture.json.
