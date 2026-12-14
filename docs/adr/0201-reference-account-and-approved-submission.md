# ADR-0201 — Reference account calls and approved operation submission plans

Status: implemented bounded E01/E02 development increment; full acceptance open.

Context: account execution and factory calls are versioned contract ABI
operations, not a generic smart-account policy. ERC-7769 lookup must compare
the actual operation, not trust a returned block identity alone. The v0.9
digest does not commit the appended paymaster signature; approval must
therefore bind the full reviewed wire snapshot, not merely its digest.

Reference: account-abstraction v0.8.0 commit
4cbc06072cdc19fd60f285c5997f4f7f57a588de, BaseAccount.sol blob
60d0ccd1968455e47f8d53d16ce5513eb12d0fd6, SimpleAccountFactory.sol
2f368f404df4dcac662cc653e6b015df25f731b7; v0.9.0 commit
b36a1ed52ae00da6f8a4c8d50181e2877e4fa410, BaseAccount.sol
275b86d4b9488fcf261cd5840cf824b0452286cb, SimpleAccountFactory.sol
524fab59e9df8d99913ffdbd31b85952a2b08b5a. ERC-7769 public specification
observed 2026-12-14: https://eips.ethereum.org/EIPS/eip-7769.

Decision: add default SimpleAccount component for the explicit reference
v0.8/v0.9 execute(address,uint256,bytes), createAccount(address,uint256)
and getAddress(address,uint256) contracts. Reuse Core, Abi and Contract.
Require nonzero chain, account/factory and related identity; cap execution
calldata to the existing 128 KiB operation boundary including ABI overhead.
Decode a canonical nonzero factory address. Selectors independently checked
with host Keccak permutation; no new SDK dependency. No deployment proof,
universal account ABI, batch execution, signing or dispatch implied.

Extend Bundler with an owning strict by-hash lookup snapshot, exact comparison
of all returned split operation fields including signature, and all-null or
all-present inclusion triple. Reject altered signatures, alternate field
sets, EIP-7702 authorization tuples, mixed/partial inclusion and malformed
quantities. Hex digits may differ in case. Strict comparison is deliberately
narrower than some providers' normalization and v0.9 sponsor signature
replacement; no automatic relaxation. Null means unobserved.

Capture immutable unsigned JSON and the version-specific digest, explicit
delegate and domain in PreparedOperation; bind successful caller-attested
simulation and explicit approval to the same capture and block. Require
the approved block again before external signing and creation of a passive
submission plan. Invoke caller-selected signer and independent account
signature verifier once per request; no EOA assumption or key custody.
Enforce signature byte limit, preserve provider failures and reject returned
hash mismatch. Caller must authenticate account, block, simulation, decision,
signer/verifier, RPC correlation and endpoint independently; must refresh
observation before dispatch and reconcile unknown outcomes without blind
retry. No automatic dispatch, retry, replay protection, durable journal,
independent fee policy, actual simulation, cryptographic account-specific
verification implementation or finality claim.

Consequences: local preparation/approval/signature-provider/send-plan/
lookup flow available, not a verified real bundler transaction lifecycle.
Reference isolated deployment/execution, sponsor policy/economic checks,
real account verifier and durable reconciliation remain open. No new
dependencies or release. See VERIFICATION.md.
