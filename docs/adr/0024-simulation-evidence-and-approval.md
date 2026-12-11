# ADR-0024 — Exact-capture simulation evidence and explicit approval

Status: Accepted for bounded development at 3cc7a74; hosted run 48805940342 passed. Not production approval.
Date: 2026-12-11.
Authority: ai-for-modern-cpp efea260e0e1412bf476f5b90ec66551ec159e6af.
Related: P03, ADR-0021–0023.

## Decision

Add caller-attested successful simulation evidence in the existing signing module, binding an exact immutable PreparedTransaction capture to a caller-observed chain ID, block number and block hash. Reject non-success outcomes and chain mismatch. Only the named explicit Approve decision permits construction of ApprovedTransaction. Match exact in-process shared capture identity, not a digest or merely equivalent bytes: independently captured transactions, even identical, require fresh evidence. Copying a capture retains identity. No mutable view, default approval, or assignment. Approval holds evidence by value. Unknown enum values fail closed.

For this narrow initial policy, require exact equality of the current observed block at approval and any subsequent checkCurrent; changed height, same-height different hash or different chain fails closed. This intentionally conservative policy can require re-simulation and re-approval on every new block. No wall-clock freshness, replay prevention, finality or independent proof is established. The application must authenticate the observation and approval decision, obtain genuinely fresh chain evidence, and run the exact simulation before recording success. This API records caller attestations only; no RPC execution or authorization UI, signer invocation, credentials, key custody or submission. Later signing must check current observations immediately before dispatch and recover the expected signer; submission needs independent reconciliation. No new dependency.

## Verification

Positive same-capture approval (including copies), unsuccessful and wrong-chain simulation, undecided/rejected approval, digest collision with different capture, changed height, changed block hash and wrong chain, revalidation; compile-time nondefault/nonassignability. Neutral, installed consumer, ASan/UBSan, architecture and hosted formatting/baseline required. Actual RPC simulation, trusted observations, freshness/replay policy and signer integration remain open.
