# ADR-0137: Passive Earn unsigned batch inspection

- Date: 2026-12-13
- Base: c56c86170e0d944e73ee5efaf54e96cbf0e2e23e.
- Status: Implemented in a restricted local profile.
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af.

## References

Official Base documentation reviewed 2026-12-13:
- https://docs.base.org/sdks/base-earn/api-reference/deposit
- https://docs.base.org/sdks/base-earn/api-reference/withdraw
- https://docs.base.org/sdks/base-earn/api-reference/request-withdraw
- https://docs.base.org/sdks/base-earn/api-reference/claim
- https://docs.base.org/sdks/base-earn/execute-calls

## Decision

Add inspectUnsignedBatch, which checks the documented unsigned lend
envelope against an independently supplied wallet, vault/provider,
action, ordered exact target and calldata expectations, and atomicity
expectation. The restricted profile accepts version 2.0.0, canonical
hex chain ID 0x2105, zero decimal-string native value, nonzero targets,
complete hexadecimal calldata including any attribution suffix, and
no unknown object fields. Hexadecimal letter case is immaterial to
byte equality. Never derive the independent expectations from the
response being inspected. No ABI interpretation or construction.

Require one to three calls for deposit and at most sixteen for other
supported actions; cap calldata at 16 KiB per call and response at
the existing 256 KiB. These are local limits. Withdraw is Morpho-only;
request-withdraw and claim are Upshift-only. Preserve optional
atomicRequired and compare its effective value (absent means false)
with the policy. Reject any nonempty capabilities instead of silently
discarding them; empty capabilities are accepted. Require a Gregorian
estimatedClaimDate only on request-withdraw; this is not a confirmed
claim date. No assumption of liquidity, actual execution or safety.

Return only a passive summary of call count, reported atomicity and
estimated claim date; no executable payload. The service envelope does
not independently echo vault ID, amount, slippage or action. The
caller must authenticate origin, associate the actual reply with the
intent and independently establish contract identity, semantic call
policy, approvals, recipient, amounts, attribution, state and user
authorization. Exact byte matching is not a substitute for those
requirements. Unsupported capabilities and other envelope variations
may be legitimate; this local profile deliberately rejects them.
No transport, POST construction, signing, simulation, dispatch, or
financial action. Existing layouts and target graph retained.

## Verification

Synthetic inert calldata fixtures cover all four action policies, exact
ordered byte comparison, wrong wallet/chain/target/value, abbreviated
calldata, capability rejection, atomicity mismatch, strict fields,
estimated claim date and non-success status. No production transaction
payloads or live service traffic. See VERIFICATION.md for executed evidence.

Executed: Clang 23 RPC+Keccak+HTTPS 238/238, actual architecture, installation and standalone Earn 13/13 (session cb7a214c-3c8a-44df-9956-5c50bfb8086f exit 0); targeted ASan/UBSan 13/13 (session ffe7a8bc-4c22-4d09-979d-0827fadefe04 exit 0; leaks off). Pinned source layout, lexical architecture and diff checks PASS.
