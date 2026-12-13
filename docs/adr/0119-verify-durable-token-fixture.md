# ADR-0119: Durable Verify token store qualification

- Date: 2026-12-13
- Status: Verified for the disposable SQLite fixture; production persistence and live service qualification remain open.
- Base: 18564ea44ef985f69713a9b0118e69bcaf4c25c5.
- Authority: efea260e0e1412bf476f5b90ec66551ec159e6af.

## Decision

Exercise the existing installed Verify PreparedRequest::consumeToken boundary in a standalone test-only SQLite consumer. Reuse the fixture database connection and statement helpers with a distinct application ID for the token schema. Use an exact binary composite primary key (application, token), bound parameters, BEGIN IMMEDIATE, synchronous FULL, and DELETE journaling. Store wallet and action as audit fields, not uniqueness partitions. Permit only fixed synthetic profiles and a local fixture policy. A duplicate returns AlreadyConsumed without overwriting the first committed record. Report Consumed only after a confirmed COMMIT; distinguish unavailable from indeterminate results, without automatic retry.

Each process constructs a synthetic resource-bearing Verify request through the existing API, with scripted crypto and a local one-shot challenge stub. This isolates token persistence; the separately verified SQLite challenge consumer remains unchanged semantically. No actual signatures, real token, service access, credentials, signing, transport, or reward/effect execution. The test deliberately holds token text constant across wallet and action changes to test the store key, not to assert that the service returns identical tokens across actions.

## Evidence

Nine token scenarios: restart, cross-wallet and cross-action duplicate rejection, application namespace and exact case-sensitive token separation, concurrent two-wallet processes, process exit before/after commit, lost acknowledgement, policy rejection, and unavailable database/schema. Fresh private temporary database per case; check exact committed records and SQLite integrity after process exits and subsequent independent contenders.

Clang 23 installed Verify SQLite consumer build and CTest 17/17 (9 token, 8 challenge; 8.46 s), original GCC 16.2 installed SIWE SQLite consumer regression 8/8 (4.45 s), lexical architecture and diff checks PASS. Session 76bc576c-3d40-431e-a19e-f6e6d254824e exit 0. No production C++ API/ABI, target graph or runtime dependency change. No physical power-cut, production storage, instrumented new integration, real resource-bearing signature, authenticated transport, live service access, other platforms or full manual engineering-authority audit claim.
