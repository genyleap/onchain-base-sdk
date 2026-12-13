# ADR-0118: Atomic Verify token consumption boundary and durable challenge fixture

- Date: 2026-12-13
- Status: Implemented; service access and production persistence qualification remain open.
- Base: 65951687e78a2a4b99a1b6c2fc254fcbd37bd225.
- Authority: efea260e0e1412bf476f5b90ec66551ec159e6af.

## Decision

The official Base Verify demo core concepts (base/base-verify-demo docs/core-concepts.md blob d3072db22a41550a6f7986b66c223fe3ca1bba70) describe deterministic tokens scoped to provider account, application and action, rather than wallet; changing the action changes token identity and can break duplicate-claim protection. This is published behavior, not a live service attestation.

Add PreparedRequest::consumeToken and a distinct application-owned TokenStore contract. Decode/correlate the caller-associated service reply, reject all malformed, mismatched or negative responses without accessing the store, and call compareAndConsume once for a bounded positive token. Require a stable independently authenticated nonzero service application ID. The uniqueness key is (application, exact token); never partition it by wallet, session, provider or action. Wallet and action are audit/policy data only. Store implementations must establish policy, ensure atomic durable uniqueness across processes and restarts, return success only on confirmed commit, avoid retaining borrowed inputs or logging tokens, and distinguish known non-commit from unknown commit. No automatic retry or reward grant. Application must bind response to its authenticated transport and actual service application, and establish eligibility. Token consumption is not independent authentication, protection across providers or changed service token identities, or an external effect transaction.

Extend the existing standalone SQLite challenge fixture without adding a production SDK dependency. Extract its test-only store into a shared support header, retain the original SIWE consumer, and run the same process lifecycle cases through Verify PreparedRequest with a full resource-bearing message. Reuse historical synthetic crypto outputs, not a valid cryptographic vector for the resource-bearing message. The persisted challenge record binds the full signed text, digest, account, chain, nonce, domain, URI, scope and times. SQLite is test-only; no real service or user data, signing or network dispatch.

## Verification scope

Unit tests cover complete claim forwarding, local failure without store access, all store outcomes, unknown outcome and duplicate rejection. The standalone challenge fixture checks restart, concurrent callers, process exit before and after commit, lost acknowledgement, record binding, clock and unavailable store. Its evidence applies to the Verify challenge store, not to a production token store, physical power loss or independent cryptographic qualification. TokenStore persistence/concurrency needs its own fixture. Real signature fixture, authenticated service transport, live acceptance, platform and complete manual engineering-authority audit remain open.

Executed: final Clang 23 RPC+Keccak 184/184, installed Verify 10/10, standalone Verify challenge SQLite 8/8, original GCC 16.2 SIWE challenge SQLite 8/8 (session ea8d826b-00df-45ac-9ca1-12bd05af4e08 exit 0); targeted Verify ASan/UBSan 10/10 (session 0b9d648e-153c-4177-b5f8-38120453b713 exit 0, leak detection disabled). Actual and lexical architecture, pinned formatter/layout and knowledge contract passed. Initial test-double construction error corrected before successful final build. No persistent TokenStore test yet; the durable fixture qualifies challenge consumption only.
