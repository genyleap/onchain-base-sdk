# ADR-0161: Atomic application session record establishment after SIWE account checks

- Date: 2026-12-14
- Base: fac0d1b
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Implemented and verified on the existing Clang and GCC server profiles, including disposable atomic SQLite session integration. Production store and session authentication/revocation remain open.

## Decision

Add explicit SessionIntent, EstablishedSession, SessionCommitRequest and application-owned SessionStore to SiweAccount. establishSession and establishSessionExtended reuse the existing independently checked current-head account observation and exact original-message challenge consumption paths. The new record identifier is nonzero, independently allocated and different from the pre-login challenge session identifier. Expiration must be strictly after check time and no later than the signed message expiration; this conservative local profile does not extend signed validity. The receipt owns only the relying-party identifier, explicit session intent and historical account snapshot. It contains no bearer credential or proof of current authorization.

An implementation of SessionStore must combine the complete existing challenge::Store contract with creation of the supplied record in one durable transaction. Match the exact signed challenge and scope, check authoritative transaction time before both expirations, enforce relying-party/nonce and relying-party/new-session-ID uniqueness, and report Consumed only if both effects committed. A session ID collision maps to MissingOrMismatch; uncertainty maps to Indeterminate. The SDK adapts the existing challenge consumption boundary to this one operation rather than invoking two stores or performing a second post-consumption operation. All validation and necessary allocations occur before the store invocation. No automatic retries, credential minting, cookie management, session authentication, revocation, external effects, service calls or concrete production store. Callers authenticate the scope, time, chain/account observations, signature providers, fresh record ID and store, and keep borrowed data immutable. A record is not an authorization decision or guarantee of account state at commit or dispatch.

## Independent persistence scope

Extend the disposable test-only SQLite challenge transaction helper with a synchronous additional effect inside the same transaction. The standalone SIWE consumer adds a session table with relying-party/session-ID uniqueness and records the complete fixed expected session identity, associated challenge, account, chain, block/time and expiration. The independent supervisor inspects both tables after success, replay, contention, termination before/after commit, lost acknowledgement, binding failures, clock failures, missing table/locked database, account or intent rejection and pre-existing session ID collision. Verify's earlier account-checked preparation also runs through the shared durable challenge fixture, preserving legacy profile and token fixture boundaries. Historical clock, account and signature providers remain synthetic; the database is disposable, not an operational persistence implementation. No SDK external dependency or module graph edge is added.

## Verification scope

Consolidated related SiweAccount and Verify checks, lexical and compiler-scanned architecture, pinned format/layout, installed standalone consumers on the existing Clang and GCC server profiles. Record actual outcomes and limitations in VERIFICATION.md. Independent production store/session policy, live authenticated provider trust, real resource-bearing Verify signatures, full ENSIP-15 and remaining release/security gates are not waived.
