# ADR-0107: Restricted local Basenames namehash

- Date: 2026-12-13
- Status: Implemented; P08 acceptance remains open.
- Authority: efea260e0e1412bf476f5b90ec66551ec159e6af.
- Scope: V3 additive default component at base bbf7fcc2653eda10e826a3a3e6e1588d0c6a0a1e.

## Decision

Add `onchain.identity.basenames` / `OnchainBaseSdk::Basenames` with only Core and Crypto dependencies. Reuse Hash256, Address, UInt256 and the existing caller-selected Ethereum KeccakProvider; no new concrete dependency. No existing ENS namehash owner was found (the x402 domain-name hash is unrelated). Validate the entire bounded input before dispatch. Empty name represents the zero root; accept only nonempty lowercase ASCII alphanumeric labels separated by dots, with SDK-local 255-byte and 63-byte per-label limits. Reject other bytes, empty labels and excessive input. This intentionally excludes uppercase, hyphens, Unicode and other valid ENS names; it is not an ENSIP-15 normalizer. No implicit canonicalization.

Iterate labels right to left, hash each and then hash the fixed 64-byte parent/label pair. Retain no borrowed inputs. Linear traversal, constant local hashing storage, two provider calls per label (maximum 256); reverse node preparation owns a small address string. Map the two approved chain IDs to distinct ENSIP-19 suffixes from ADR-0106; reject other chains before dispatch. No registration, resolver call, ownership or identity claim. Provider errors propagate unchanged; caller authenticates provider and manages its concurrency. No performance speedup claimed.

A separate native resolver composition may consume this API later; do not conflate namehash with a valid registered or verified primary name. Full normalization and L1/CCIP-read remain separate gates.

## Evidence

- GCC 16.2 neutral: configure, full build, CTest 104/104, lexical/actual/negative architecture and install PASS; session 86efa747-d224-494f-98ab-332905a29ca0 exit 0.
- Independent installed consumer: configure/build and CTest 4/4 PASS in session 2efa12d6-778f-43fb-aaed-149f573722d2. Subsequent sanitizer configure in that session failed closed because cached ethash_DIR referred to a different explicit prefix. Corrected cache value rather than bypassing the dependency gate.
- Clang 23 ASan/UBSan targeted: configure with explicit existing instrumented ethash prefix and matching ethash_DIR, build both Basenames test executables, CTest 5/5 PASS including six frozen namehash and two reverse-node comparisons against ADR-0106 Cast oracle, session 0b70954a-a716-40eb-9577-7a962fb97ba2 exit 0. Leak detection disabled; prior neutral feature settings restored (unused-cli warning for ethash_DIR while provider disabled).
- Formatter initially identified layout differences; fixed four new C++ files and verified clang-format 18.1.3 plus lexical source layout. The first post-format short GCC rebuild reached tool timeout, without a compiler failure; resumed through durable process session.
- No full optional-profile graph qualification, native non-Linux, LeakSanitizer, TSan, live RPC, ENSIP-15 conformance or complete engineering-authority manual audit. Scoped SYN-013 review: owning namespace, explicit public types, narrow aliases in tests; no broad directives or changes to existing lookup. Canonical C++ policy, module/naming/layout, API/error, namespace, modern-language and Core Guidelines map consulted at pinned revision; complete routed guide reading was not established.

Final post-format full GCC build, 104/104 CTests, install and standalone consumer rebuild/4 CTests PASS, session a4bb7cc4-ad9b-4f5e-905e-91d7ab6106c4 exit 0. Exact commands are recorded in VERIFICATION.md.
