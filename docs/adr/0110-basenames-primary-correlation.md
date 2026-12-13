# ADR-0110: Same-block primary-name correlation

- Date: 2026-12-13
- Status: Implemented; independent EVM fixture and P08 acceptance remain open.
- Scope: V3 additive API in BasenamesResolverRpc at base 0501e9bbef3fc8a2ac6f6f8d915184f46662be19.
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af.

## Decision

Compose the four already available native observations: registry lookup of the reverse node, reverse name, registry lookup of the forward node, and forward address. Caller supplies the authenticated registry, expected account, exact block and Keccak provider. Recompute the reverse node for the account/chain and the forward node from the nonempty restricted ASCII candidate. Compare each observation's node, block hash and height, chain, destination and complete calldata to the relevant passive call prepared by the existing Resolver owner. Require the expected record variant, nonzero resolver addresses and an exact match of the forward account. Distinct errors identify absence, mismatch and provider failure.

The operation is a pure local correlation over caller-trusted observations, not a new RPC dispatch or authentication workflow. Public observation DTOs are mutable and are not proofs of provenance. The returned owning PrimaryName is an observation, not evidence of account ownership, authentication, independent canonicality/finality or deployment identity. The function does not establish a Basenames suffix registration policy, full ENSIP-15 conformance, or global name resolution. Caller must authenticate provider/deployment and obtain all observations from the same trusted context. No implicit fallback or on-chain writes.

Retain existing one-shot RPC sessions. Reuse Basenames privately and expose the existing abstract Crypto provider publicly; no new external dependency or concrete adapter. Defer orchestration and isolated EVM integration to a separately verified increment. Existing API unchanged. Scoped namespace usage uses owning namespace and local aliases. Complete manual engineering-authority audit and all-platform qualification remain open.

## Verification

Clang 23 existing RPC profile full configure/build, 169/169 CTests, actual and negative architecture checks and install passed (session 0989e8fc-222d-4941-b520-59f31648005b exit 0). Confirmation test includes valid correlation, 24 per-observation node/block/chain/target/calldata mismatches, missing and wrong record types, different forward account, changed/invalid candidate, zero account/block and provider failure. Test-only deterministic hash stand-in checks composition; it is not a cryptographic implementation. The independent real Keccak vectors from ADR-0106/0107 are prior evidence, not rerun by this profile. Source layout and lexical architecture checks passed. No isolated EVM integration or full normalization verified.

Installed consumer 4/4 and RPC ASan/UBSan 12/12 passed (session b17db673-fefb-4fbd-9829-a80c85c8d364 exit 0; leak detection disabled). Pinned knowledge contract passed. Exact build/test commands are recorded in VERIFICATION.md.
