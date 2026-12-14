# ADR-0160: Account-checked Verify backend preparation

- Date: 2026-12-14
- Base: 3d2941e
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Implemented; targeted server and installed Verify consumer verification passed. Independent durable integration and registered service access remain open.

## Decision

Extend the existing bounded social Verify request flow, not the separate onchain attestation surface. Extract the current-head empty-code observation checks into SiweAccount's inspectCurrentObservation, accepting a previously validated passive SIWE Message projection and explicit authoritative clock. This is an evidence-consistency check only, not signature/message-text validation or an EOA proof. Preserve the original check/checkExtended paths, including their pre-validation age-limit check. Reject out-of-window messages, inconsistent heads, mismatched accounts/chains, non-current heads, invalid/stale block times and absent/nonempty code. Compare bounded age using guarded subtraction from the current time, avoiding signed overflow with arbitrary passive time points.

Add verify::prepareCheckedRequest taking a VerifiedRequest, current exact resource policy, observation, heads, age bound, scope and challenge store. Revalidate the original signed text under current Verify policy, inspect the independent account observation, then reuse PreparedRequest::prepare for exact JSON encoding and one confirmed atomic challenge consume. All allocations needed by the existing preparation precede the store call; successful result moves the owning PreparedRequest and copies the passive account snapshot. No payload is returned on evidence/policy rejection or store failure/uncertain commit. Keep request/store and account-evidence errors distinct. Caller authenticates observation, chain/head provenance, clock, scope, signature providers and durable store, and keeps inputs immutable throughout. Snapshot is at check time, not a guarantee at commit/dispatch. No new signature authority, service dispatch, credentials, session issuance, retry, token consumption, signer or external transaction. Preserve existing public types/layouts and explicit legacy path. Verify publicly depends on existing SiweAccount and BaseFinality; architecture manifest updated. No new external dependency.

## Verification scope

Consolidated server build and related Verify/SiweAccount/SiweAccountRpc regressions. New checked-backend case covers exact signed payload and snapshot, policy/expiry, account/chain/current head, malformed evidence, age boundary, inconsistent heads, store mismatch/expiry/unavailability/uncertainty, replay and extreme passive timestamps. Pinned source layout and module dependency graph. Scripted providers/store do not qualify service access, actual signature recovery, production persistence, current deployment or complete platform/security gates. No hosted CI. Record observed outcomes in VERIFICATION.md before accepting the increment.
