# ADR-0153: SIWE account-checked challenge consumption

- Date: 2026-12-13
- Base: 117b299
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Implemented and locally verified; installed GCC and targeted ASan/UBSan pass. Independent disposable SQLite and historical isolated account RPC composition pass; production integration remains open.

## Decision

Compose existing account::check (ADR-0104) and challenge::consume (ADR-0102) through explicit account::checkAndConsume. No change to their individual contracts. Reject invalid account evidence before invoking the store, and return the owning account snapshot only when the store reports a confirmed consume. Distinguish evidence and challenge failure channels. No automatic retries, especially for an indeterminate commit. This operation is synchronous and may allocate before consumption and block in the store. All borrowed inputs remain immutable throughout the call. The snapshot represents the caller-attested current head and clock at check time, not a new observation or atomic onchain/database transaction at commit time. The caller authenticates the scope, policy, evidence and store, and remains responsible for eligibility and session issuance. No production database, credentials, RPC or session creation. SiweAccount now depends publicly on the existing SiweChallenge component; no third-party dependency or cycle.

## Verification

V3 additive API and internal dependency edge. Targeted tests exercise exact request binding, successful snapshot, no store invocation on rejected evidence or invalid scope, and every store outcome without retry. Existing challenge concurrency and account cases remain. Independent installed and sanitizer results are recorded in VERIFICATION.md. Production store/session integration and current independent account observation remain separate gates.
