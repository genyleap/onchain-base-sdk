# P06 — Events and indexing development exit review

Date: 2026-12-12. Authority: efea260e0e1412bf476f5b90ec66551ec159e6af.
Reviewed delivered revision: 94b230eb7e394b742580b06e14d5e0b397ea3124.

Decision: functional slices delivered and independently exercised. Preserve the previously recorded isolated local-chain fault/replay gate; development exit remains blocked, no acceptance waiver. Separate production gates remain mandatory under the owner-approved development/security split.

| Criterion | Evidence |
|---|---|
| Bounded subscription routing, queue and lifecycle | ADR-0036 and ADR-0044; 26af2ea, 848326c; correlated subscribe/unsubscribe, overflow, stale ID, cancellation, actual TLS loopback |
| Ordered complete block/log identity replay | ADR-0041 and ADR-0043; exact block hash and height recheck, ordered logs, bounded history and duplicate/reorg validation |
| Interrupted recovery | 8a2f4f9; ADR-0045; non-mutating highest common retained ancestor, explicit rewind, incomplete/exhausted paths |
| Typed checkpoint and portable encoding | a967f96, eba9759; ADR-0046 and ADR-0048; bounded owned snapshots, interrupted restore, stream and chain binding, independent golden bytes and all truncated prefixes |
| Atomic effect/checkpoint coordination and process interruption | 2f66909, 02e30c5; ADR-0047 and ADR-0049; in-memory transaction model plus isolated installed SQLite 3.45.1 fixture, 8/8 ordinary and 8/8 instrumented, before/after advance and rollback commit, unknown outcome, stale state conflict |
| Actual connection replacement and typed replay | 38558f4; ADR-0050; installed Events/WSS gap, reorg and changed-header 3/3, actual TCP/TLS with controlled provider responses; fresh SDK/fixture ASan/UBSan build b55f52e4-13a7-4e82-95b9-ac5256da7f8e and test 3e7a2a60-676e-42ed-be5c-ca384627c823 passed 3/3 with detect_leaks=0 |
| Public chain read-only integration | 94b230e; ADR-0051; Base Sepolia chain 84532, parent 70600462 with 130 logs and provider-reported finalized tip 70600463 with 16 logs, exact header recheck, checkpoint restore, duplicate replay; offline/live 1/1 each |
| Regression and installed packaging | Full enabled network/crypto SDK ASan/UBSan 91/91 (detect_leaks=0), normal network 89/89, installed consumers and actual/negative graph PASS; exact commands and sessions in VERIFICATION.md |
| Supplemental checkpoint property tests | Local standalone fuzz_events campaign: 25,000 executions, 2/2 CTest including seed setup, ASan/UBSan with leaks off; see FUZZING.md. Not an acceptance substitute. |
| Actual isolated EVM fault/reorg replay | NOT VERIFIED. Loopback provider is controlled JSON, not EVM execution; live read-only test does not induce a reorg. Initial PATH and image inventory lacked a node. Owner-authorized isolated Anvil 1.7.1 is now provisioned; actual snapshot/mine/revert/replacement block smoke passed (LOCAL_EVM.md). Installed SDK event replay now verified against actual Anvil logs on both branches, with explicit rollback, checkpoint restore and duplicate replay (normal and ASan/UBSan 1/1 each, 17 real RPC reads per run). A test-only Cast bridge drops one real reply. Combined real EVM/SQLite persistent effect recovery now PASS: normal and SDK/consumer ASan/UBSan 1/1 each, 17 actual RPC reads, four atomic commits, three SQLite connection reloads, one deliberately lost rollback commit acknowledgement, exact independently encoded checkpoint and receipt log identity effects, replacement branch and duplicate suppression. Actual Anvil plain-WebSocket subscriptions now observe both branch receipts through independent Cast clients, each terminated inside the isolated container (exit 124); normal and SDK/consumer ASan/UBSan 1/1 each. Direct SDK WSS-to-node transport interruption is still unverified: the SDK read bridge injects its delivery failure independently. See LOCAL_EVM.md. |

## Outstanding development gate

Use the approved version-pinned isolated local EVM environment also required by P03, with disposable test identities and no public writes. Verify direct SDK transport interruption and recovery using the isolated EVM or an explicitly qualified test-only TLS bridge to its actual WebSocket service. The controlled fork, dropped RPC reply, rollback/replay, duplicate handling and consistent durable application effects/checkpoint are verified together. Real node subscriptions and timed client termination are now observed in the same fixture, but the Cast client lifecycle does not directly drive the SDK WSS failure. Preserve explicit chain/stream selection, bounded reads and fail-closed recovery. Record node version/provenance, exact observed evidence and limitations. No production signer, funds or deployment. No unverified dependency installation.

## Independent production gates

Application-specific store qualification, physical power-loss testing, independent provider/finality and security review, leak-enabled verification, current native platform qualification and independent dependency provenance remain outstanding. The public read-only smoke attests provider replies, not independent canonicality/finality. The SQLite fixture uses a synthetic effect, not a production store or exactly-once guarantee for external irreversible effects. Hosted workflows at 38558f4 failed; cause remains unconfirmed. P06 is 0/1 accepted packages, overall 5/12 after P04 development acceptance; P10/P11 remain blocked.

Evidence: [VERIFICATION.md](VERIFICATION.md), [ROADMAP.md](ROADMAP.md), [ADR-0036 through ADR-0051](adr/), [P03 exit review](P03_EXIT_REVIEW.md).
