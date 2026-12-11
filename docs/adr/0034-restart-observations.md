# ADR-0034 — Read-only restart observations

Status: Accepted for bounded development at ad3142f; hosted run 48830573139 passed. Not production approval.
Date: 2026-12-11.
Authority: ai-for-modern-cpp efea260e0e1412bf476f5b90ec66551ec159e6af.
Related: P03, ADR-0030–0033.

## Decision

Add RecoveryObservationSession in TransactionRpc. It takes a caller-authenticated decoded RecoveryRecord and retains only its passive chain/sender/nonce/hash identity, a caller-selected nonce block and existing operation controls. Reuse one private observation engine for the original ReconciliationSession and the new session; the original class layout and public signatures remain unchanged. Both preserve the same chain validation, exact receipt hash/sender/status, block identity verification, EIP-1898 pinned nonce query, correlation and cancellation behavior. Callback result storage outlives abandoned sessions, and the caller must drain the transport.

No signed transaction, signer, approval, new tracker, or write RPC is required or reconstructed. The result is passive ReconciliationObservation; absent receipt or numerical nonce comparison cannot authorize retry. A checksum is not authentication, and node observations are not independent canonicality/finality proof. The caller retains responsibility for storage authentication and serialized progress. No new dependency edge or public re-export. No independent binary ABI comparison.

## Verification

Separate restart case constructs a record from fixed persisted-format bytes using synthetic checksum, without constructing a signer or signed envelope. Verify exact hash/sender and nonce query, null/included receipt, correct identity after original record destruction, wrong local/remote chain, terminal state and abandoned callback. Existing reconciliation regressions run against the shared implementation. Installed RPC and neutral profiles, ASan/UBSan, architecture checks, hosted baseline/formatting required. Actual persistent storage and crash-durability qualification remain separate; no live transaction.
