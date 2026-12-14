# ADR-0222 — Checked ERC20 transfer-effect reconciliation

Status: bounded passive projection implemented; E05 remains open.

Extend the existing BaseExecutionReview module without a new dependency
or change to the existing review structures. deriveEffects accepts an
ordered, bounded batch (at most 1024) of raw ERC20 Transfer logs and
before/after balance observations for the exact reviewed asset list
(at most 16 token/account pairs). Caller supplies the complete ordered
non-reverted Transfer evidence of one isolated simulated execution.

Check the exact Transfer signature, three topics, canonical indexed
address padding, exact uint256 data width, nonzero emitter and strictly
increasing log index. Mint/burn may have one zero endpoint; reject
both zero. For each endpoint, the sender and every reviewed account
are protected: reject even zero-amount transfers touching a protected
account without a matching token/account limit. Ignore movements
between unprotected accounts after structural validation.

Accumulate gross debit and credit separately using checked UInt256
addition; replay each reviewed balance in log order using checked
subtraction/addition, and compare the exact final balance. Self-transfer
consumes both gross totals; net-zero movement does not erase debit
budget usage. Reject duplicate/misaligned limits, underflow, overflow,
missing or inconsistent balance evidence, and violated gross limits.
Return owning effects in original limit order, suitable for the existing
economic review or its RPC SupplementalEvidence.

No trace acquisition, state override, signer, dispatch or new dependency.
Log and balance inputs must be authenticated and correlated to the
same exact execution by the caller. Reconciliation does not prove
complete or honest logs, actual token semantics, state roots, allowance
changes, NFT/debt/native effects, or future execution. This profile
excludes nonstandard or rebasing token behavior and is not independent
consensus or security qualification. See VERIFICATION.md.
