# ADR-0204 — Denim sub-second canonical observations

Status: implemented bounded E04 increment; full acceptance remains open.

Context: E04 originally targeted Flashblocks preconfirmations for sub-second
state and event observations. Base Engineering announced Denim on 2026-11-05.
The official migration guide records activation on Base Sepolia
2026-10-21 18:00 UTC and Base Mainnet 2026-11-05 18:00 UTC, retirement of
Flashblocks streams at activation, and shutdown of old public stream endpoints
on 2026-11-19. The original functional goal is unchanged; the retired wire
profile is superseded by native canonical blocks.

References (observed 2026-12-14):
- https://www.base.org/blog/denim
- https://docs.base.org/upgrades/denim/migrate-from-flashblocks
- https://docs.base.org/upgrades/denim/200ms-blocks

Decision: preserve E04 ID and acceptance denominator, record the migration
in ROADMAP and REQUIREMENTS. Add optional BaseDenim component under the
existing RPC profile, reusing Core, Events, EventsRpc and RpcCodec. Prepare
passive standard newHeads, latest-block and by-hash requests. Reuse the
existing mined header decoder, then project whole-second timestamp and
optional exact uint64 millisecond quantity. Absent timestampMs remains
unavailable (including historical/pruned metadata); present null, invalid
type, duplicate, noncanonical, out-of-range, non-200ms lattice or
seconds-inconsistent data fails closed. No multiplication overflow or
inferred millisecond value. Validate adjacent caller-attested post-Denim
headers for same Base chain, parent hash, exact next height and 200ms
timestamp progression using ordered subtraction. Existing BlockCursor owns
duplicate/gap/fork recovery; no competing cursor or finality heuristic.

Alternatives: implementing retired newFlashblocks/pendingLogs APIs would
target unavailable infrastructure; making timestampMs mandatory would
reject historical or pruned data; treating sub-second inclusion as
finality would violate existing finality contracts. Reject all three.
Do not set a default service endpoint or introduce any external dependency.
The caller establishes activation, endpoint, identity, RPC correlation,
canonicality and finality separately.

Consequences: typed native C++26 header observations and continuity
composition are available. This is not an execution client, BaseTime
metadata authentication, sustained live subscription, transaction/log
timestamp projection, or independent consensus proof. A bounded direct
read-only Sepolia probe confirmed the RPC timestamp fields and 200ms
parent/child difference; it is not an SDK network integration test.
See VERIFICATION.md for actual test sessions. E03 cross-chain status and
proof verification were deferred in this increment to address the protocol
replacement; no previous bridge evidence was altered.
