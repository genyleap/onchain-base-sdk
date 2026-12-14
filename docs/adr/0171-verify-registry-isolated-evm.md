# ADR-0171: Independent synthetic Verify registry ABI execution

- Date: 2026-12-14
- Base: bc4efb5
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Installed consumer PASS 5/5; independent synthetic EVM suite PASS with 21 exact reads across four scenarios. Real signature and deployment qualification remain open.

Add an opt-in installed VerifyRpc consumer and digest-checked Solidity ABI
oracle for the restricted candidate isValidVerification(address,address,bytes32,uint40,bytes)
profile from ADR-0164. The contract checks all five exact fixture arguments and
returns canonical bool. The signature is intentionally synthetic scalar data;
this is not a signature verifier, signer allowlist, EIP-712 policy or actual
Base service/deployment. No generation of a new private key or signature.

Reuse the pinned isolated Foundry node with network none, zero unlocked
accounts, historical clock and synthetic Sepolia chain identity. The
supervisor checks source/runtime digests and installed bytecode, fixes the
exact independent read sequence, encodes the candidate ABI including dynamic
bytes offset, length and padding, and compares actual replies. Selected-head
and acquired-head paths must return the expected correlated observation;
a different consumer returns false and fails without another read; a new
actual latest block between positive call and recheck must fail closed.
No state mutation outside the disposable fixture, no public network, no
signed transaction, no credentials and no hosted CI.

No production source or dependency change. The installed consumer uses only
VerifyRpc, with concrete-provider isolation. The previously blocked real
resource-bearing signature generation is not retried or bypassed; positive
real signature recovery, actual service attestation, deployed proxy linkage,
registry policy and signer provenance remain open. This increment qualifies
candidate ABI interoperability only. No comprehensive manual authority audit,
fresh sanitizers or non-Linux verification claimed. Record actual outcomes
before claiming the qualification.
