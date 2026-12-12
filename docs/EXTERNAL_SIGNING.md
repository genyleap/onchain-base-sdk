# External signing integration (C++26)

Link the existing `OnchainBaseSdk::TransactionSigning` target from an installed
SDK. Import `onchain.evm.transaction.signing`. No framework-specific package
or types are required. Concrete hash and recovery providers are caller-selected;
the default target contains neither a signing implementation nor a key store.

`PreparedTransaction::capture` creates an immutable canonical unsigned type-2
capture. Record independently authenticated simulation evidence and explicitly
approve the exact capture at the observed block. For synchronous signing,
implement `Signer` or supply an owning move-only `SignerCallback` to
`CallbackSigner`. Use `VerifiedSignature::request` with a current attested
block and trusted providers. A raw compact reply contains 64 bytes (r || s)
and explicit parity 0 or 1. Malformed length, noncanonical scalars and invalid
parity fail; address recovery and digest checks remain mandatory.

For caller-driven asynchronous signing:

1. Construct a noncopyable `AsyncSession` for one approved capture and
   caller-unique nonzero 16-byte `AttemptId`.
2. Call `begin(current, keccak)`. It validates the block and digest and
   returns an owning `AsyncRequest` only on success. Handoff must be treated
   as potentially dispatched.
3. The caller owns external authorization, authenticated transport,
   scheduling, deadlines and response routing. Return an owning
   `AsyncReply` correlated to the exact attempt, with the fresh attested
   block and trusted providers, using `complete`.
4. Only a verified result can be passed to `SignedTransaction::assemble`.
   It is not permission to broadcast. Cancellation before handoff is a
   terminal local cancellation. Cancellation after handoff and ambiguous
   errors require reconciliation; a trusted explicit rejection is terminal.
   Never reset or automatically retry a session. Keep external durable
   evidence until resolved.

Calls must be serialized on the owner thread, without reentry. The session
retains neither callback nor provider reference, owns no worker or timer,
and does not promise remote cancellation or independent chain freshness.
A request identifier is not an authentication token. No framework binding
is shipped in this SDK; applications adapt the owning types at their own
boundary. See ADR-0072 and P09_EXIT_REVIEW.md for current verification scope.
