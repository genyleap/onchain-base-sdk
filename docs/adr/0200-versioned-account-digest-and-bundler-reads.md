# ADR-0200 — Versioned account digest and bounded bundler reads

Status: implemented bounded E01/E02 increment; full acceptance remains open.

Context: EntryPoint v0.8 and v0.9 use EIP-712 rather than the v0.7 hash domain.
Their canonical EIP-7702 marker replaces the initCode prefix with the
delegate for hashing. In v0.9, a recognized nonempty paymaster signature
suffix commits the magic while excluding the actual signature and length.
A reported receipt must not be confused with an individual execution
success or independent canonical inclusion.

Reference inputs observed 2026-12-14:
eth-infinitism/account-abstraction annotated v0.8.0 tag
27377b14ba66bb3eb034fbd3b62d777cc05eef1b, commit
4cbc06072cdc19fd60f285c5997f4f7f57a588de; UserOperationLib.sol
e6f50c6e5bc4555a59de7d6792822582a08c150a, EntryPoint.sol
7c2ddce14fb7c3b6bbacce6a83aa7bfb6c6f4219, Eip7702Support.sol
bf8e035c7208440222fc75864f822a9dde4c73e3. v0.9.0 commit
b36a1ed52ae00da6f8a4c8d50181e2877e4fa410; UserOperationLib.sol
c3fda269986ed74ba2aa6090d5f684138bc34b94, EntryPoint.sol
3b4feb6ec0ed1cf41310b24858c81f5012572af9, Eip7702Support.sol
51cababded8e1d0eb2dae0f52b51c6bf6b7976bb, Helpers.sol
b00524b24d0c8baaa6cacfb29a7c7ff603d1ce33. Read-only RPC methods and
receipt schema: https://eips.ethereum.org/EIPS/eip-7769 (observed
2026-12-14; not a pinned deployment).

Decision: preserve hashV07 and its public field layout. Add explicit
hashV08/hashV09 functions, shared validation and fixed-word encoding,
PackedOperation alias and packDelegatedInitCode. Delegate identity is
independently supplied; require canonical 20-byte marker and nonzero
delegate together. Short 2–19 byte marker forms remain rejected under
the SDK's local resource/identity profile. No implicit delegate discovery,
authorization or signature. Decode v0.9 suffix length only when the
minimum prefix and complete magic are present, reject overflow into
paymaster prefix, preserve raw hashing for zero length and v0.8. Use the
existing KeccakProvider; no new dependency.

Add optional Bundler module under existing RPC/JSON profile. Own passive
eth_supportedEntryPoints and eth_getUserOperationReceipt plans, bound
discovery to 32 distinct nonzero addresses, strictly parse and correlate
receipt hash, EntryPoint, sender, nonce and sponsor to independently
expected identity. Require canonical quantities and successful nested
bundle status; preserve individual operation failure separately. Null
receipt is unobserved, not dropped. No automatic endpoint/chain verification,
dispatch, retry, logs projection, fee limit, independent inclusion or finality.
Reuse existing JSON parser and RPC codec; no new transport or runtime.

Alternatives: a single generic hash method would risk silent version
selection; separate explicit public methods keep the signed domain visible.
A provider-specific bundler client would duplicate existing transport
and correlation; compose read plans with the established RPC client instead.

Consequences: no v0.6, account creation/execution binding, EIP-7702
authorization signing/verification, bundler simulation/submission or
paymaster service integration claimed. Production trust anchors and
reference onchain integration remain independent gates. See VERIFICATION.md
for observed executable evidence and limitations.
