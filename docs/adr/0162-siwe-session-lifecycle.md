# ADR-0162: Explicit SIWE session lifecycle inspection and revocation

- Date: 2026-12-14
- Base: 288eb21
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Implemented; targeted Clang and independent installed GCC lifecycle verification passed. Production authentication, authorization and storage qualification remain open.

## Decision

Extend the existing SiweAccount module with SessionLookup, SessionState, SessionLifecycleStore, inspectSession and revokeSession. Preserve existing session establishment types and store interfaces; no new module edge or dependency. Lookup is an independently authenticated relying-party, record ID, account, supported Base chain and caller time. A record ID is not a bearer credential. The lifecycle store must supply a coherent current owning record with its authoritative observation time and optional permanent revocation timestamp. The SDK rejects identity mismatches, invalid block identity/finality or time relationships, stale store timestamps, expired and revoked states. A successful inspection is historical at observedAt, not authentication or authorization of a subsequent external action. The caller remains responsible for credential validation, current application authorization and synchronization with protected effects.

Explicit revocation invokes one application-owned compare-and-revoke operation, without an initial read or automatic retry. The store atomically matches all independent identity fields, uses authoritative time and persists a tombstone; the established record must not be reused or reactivated. Expired records may be revoked. Distinguish already revoked, missing/mismatch, known non-commit and indeterminate commit; unknown outcomes fail closed. Only confirmed commit returns success. No token minting, network operations or concrete production storage.

## Independent persistence evidence

Extend the existing standalone disposable SQLite consumer with a typed record read using a single joined query and an explicit transactional revocation insert. Existing session records and challenge state remain unchanged; tombstones are separate permanent records. The Python supervisor checks complete expected record and tombstone state, database integrity, missing/wrong identity, expired and invalid clock/record observations, process termination before/after commit, lost acknowledgement, concurrency and unavailable storage. The fixture has a fixed historical clock and only its synthetic unsafe-head record profile; no real session credentials or user data. SQLite remains test-only, not an adopted production SDK dependency.

## Verification

Targeted server build and new lifecycle/establishment unit checks, installed GCC neutral consumer lifecycle cases, lexical module graph, pinned format/layout and diff checks. Observed outcomes recorded in VERIFICATION.md. No hosted CI. Production session authentication, authorization synchronization, database operational qualification, independent provider trust, ENSIP-15, and release/security gates remain open.
