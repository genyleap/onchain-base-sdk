# ADR-0029 — Explicit single-attempt RPC submission composition

Status: Accepted for bounded development at 0654644; hosted run 48819456668 passed. Not production approval.
Date: 2026-12-11.
Authority: ai-for-modern-cpp efea260e0e1412bf476f5b90ec66551ec159e6af.
Related: P03, ADR-0027 and ADR-0028, Q03–Q05.

## Decision

Add caller-driven SubmissionSession to the existing optional TransactionRpc module; no new module edges or dependencies. Borrow the explicitly configured RpcClient and existing SubmissionTracker exclusively for the session, with caller-serialized same-thread progress and both borrowed owners outliving the session. First advance requires explicit submission authorization and exact current block observation, reserves the tracker once, and sends only eth_chainId. After a valid matching chain reply, a second explicit authorization and same-block revalidation are required before dispatching one eth_sendRawTransaction for the tracker's exact immutable signed wire. Reuse the existing bounded Client/codec and shared absolute operation controls. The caller must persist the signed identity before advance.

Return a matching transaction hash acknowledgement only once. Any remote error, malformed/mismatched acknowledgement, correlation failure or uncertain write delivery leaves the tracker Unknown; only definite NotSent evidence permits that terminal classification. Failed read-only preflight is NotSent for the write, regardless of read request delivery. No implicit retry, nonce selection, signing, or resend. On terminal consumption, changed approval does not discard an already received acknowledgement. Abandoning the session before write dispatch records NotSent; after accepted write dispatch, record Unknown if the outcome was not consumed. Callbacks own only their result storage, not the session or tracker; the caller must drain the transport. Exceptional pre-acceptance failures settle NotSent and propagate.

The chain check and block observation are caller/provider trust dependent, not an independent atomic endpoint/chain/finality proof. A tracker and session do not provide durable or cross-process replay protection, and a new instance is not evidence of non-delivery. Durable attempt journaling, hash/nonce and receipt queries and reorg reconciliation remain required. No production or test-chain write is authorized for this increment.

## Verification

Scripted transport only, synthetic digest/recovery/signature fixture with gas=1. Cover explicit authorization, wrong chain, changed block and revoked decision before write, exact signed wire and matching acknowledgement, mismatched/invalid reply, remote error, all delivery alternatives, immediate rejection, correlation mismatch, abandonment and inline completion. Preserve immutable identity and never invoke signer again. RPC-enabled/disabled, installed and ASan/UBSan, architecture and hosted baseline/formatting required. No actual broadcast.
