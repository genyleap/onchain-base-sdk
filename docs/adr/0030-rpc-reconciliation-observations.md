# ADR-0030 — Read-only receipt and nonce observations

Status: Accepted for bounded development at b285fdc; hosted run 48821602077 passed. Not production approval.
Date: 2026-12-11.
Authority: ai-for-modern-cpp efea260e0e1412bf476f5b90ec66551ec159e6af.
Related: P03, ADR-0027–0029, Q03–Q05.

## Decision

Extend the optional RPC codec with projectStrings: parse one Success JSON object using the existing bounded duplicate-aware parser, extract up to 16 distinct required string-valued members in caller-supplied order, validate but ignore other members, reject missing/wrong-kind/duplicate keys and return owning strings. New InvalidResult enum alternative appended, no renumbering. No additional parser or dependency.

Add caller-driven ReconciliationSession to TransactionRpc. Borrow an explicit Client and retain the immutable SignedTransaction and caller-selected nonce block. Verify chain before querying the exact original transaction hash receipt. Null means no receipt observed, not proof of non-delivery. For non-null receipt require matching transaction hash and expected sender, canonical uint64 block height and 32-byte block hash, execution status 0x0 or 0x1. Compare reported block identity to a separate provider eth_getBlockByNumber observation; reject mismatches rather than implicitly changing tracker state. Separately check the caller-selected nonce block by number and hash, then query eth_getTransactionCount for the original sender with EIP-1898 block hash and requireCanonical. Exact uint64 count. One absolute deadline/cancellation budget; serialized caller progress; callback-owned result survives session destruction. Return original hash/sender/transaction nonce, optional receipt and pinned account nonce, no writes or retries.

No new dependencies or module edges beyond already approved Core import. These are provider-attested observations across separate requests, not independent canonicality proof, an atomic snapshot, proof of absence, permission to resend, or proof of which transaction consumed a nonce. Explicit tracker application, replacement-block observations for reorg transitions and durable recovery remain subsequent work. No live signing or transaction broadcast.

## Verification

Bounded projection tests, deterministic scripted transport and actual RpcClient, null and successful/reverted receipt, exact request parameters, mismatched chain/hash/sender, noncanonical receipt block, mismatched nonce block, invalid/overflow quantities, cancellation and destruction. Independent installed codec/client tests, RPC and neutral build, ASan/UBSan, architecture gates and hosted baseline/formatter. No new provider dependency.
