# ADR-0037 — Bounded block continuity cursor

Status: Implemented and locally verified; hosted qualification pending.
Date: 2026-12-11.
Authority: ai-for-modern-cpp efea260e0e1412bf476f5b90ec66551ec159e6af.
Related: P06, ADR-0036, Q04–Q05.

## Decision

Add the provider-neutral default onchain.evm.events module and OnchainBaseSdk::Events target, depending solely on Core. BlockPosition identifies a chain, uint64 height and hash. BlockHeader adds the parent hash. LogPosition adds transaction hash and block-global log index; fork-specific block identity is part of equality. These are caller-attested observations, not proofs of canonicality or finality. The similarly shaped signing BlockObservation is a transaction-specific attestation; event indexing has a separate complete parent-linked contract and must not depend on P03 or its signer.

BlockCursor starts with a caller-selected complete anchor on a nonzero chain. It retains up to 64 contiguous headers including tip in fixed bounded storage, without heap allocation. Exact retained-header duplicates are idempotent. A next-height header requires the correct parent hash; reject gaps, fork conflicts, conflicting parent/hash or repeated retained hash at another height, wrong chain, and older-than-retention observations. Check height ordering before subtraction to avoid integer wraparound. Admission fault freezes progress and preserves its first typed cause. An explicit rewind to an exact retained ancestor discards later history and clears the fault; wrong chain or unknown ancestor leaves state untouched. Caller must authenticate the ancestor, roll back effects and reconcile missed events externally. Rewind to the existing tip allows explicit gap recovery. No automatic rollback, checkpoint durability, log deduplication, replay, RPC or new third-party dependency. Caller serializes access. Block history eviction is bounded and explicit through oldest(); deeper reorg requires externally established fresh anchor. No claim of independent ABI comparison.

## Verification

Two public-module cases cover start, sequential advancement, duplicate older retained headers, gap/freeze, failed rewind, same-height replacement, incorrect parent, conflicting header/hash reuse, chain mismatch, fork-specific log identity, history eviction and uint64 maximum. Initial test compilation failed because the importer lacked a direct optional header; fixed with explicit inclusion and selective using-declarations. Neutral 28/28 and lexical/actual/negative graph PASS. Installed, ASan/UBSan and combined journal/RPC profile plus hosted verification required. No real subscription or chain execution.
