# ADR-0115: Exact Verify message signature recovery boundary

- Date: 2026-12-13
- Status: Implemented; positive real-cryptography Verify fixture, replay protection and authenticated backend integration remain open.
- Base: 9150addaf814d693efe04b40a6b655eee26aec73.
- Authority: efea260e0e1412bf476f5b90ec66551ec159e6af.

## Decision

Add the owning VerifiedRequest type to the existing optional Verify component. Validate the complete original request against independent backend policy first, including the exact resource set. Check ERC-55 account spelling and derive the ERC-191 preimage from the byte length and full original message, including Resources. Recover the address using the existing abstract Crypto providers and require exact account equality. Preserve the signature, full message, digest, provider and action as owning values; expose no mutator. Retain typed policy, crypto and account-mismatch failures. Keep default SIWE validation and verification unchanged. The checksum and personal-message preimage logic follow the existing SIWE verification pattern; no generalized public cryptographic API is introduced.

The result is a local EOA recovery observation, not proof of account type, replay consumption, a service token, permission or session. The application must independently establish EOA eligibility, trusted providers and policy, and consume replay state before dispatch. No signing, secret management, network request or financial action is implemented. No new external dependency; Verify publicly uses the existing abstract Crypto owner.

## Evidence and limits

The provider stand-in test reuses the existing expired synthetic SIWE fixture values only as deterministic stub outputs. It independently compares the full ERC-191 preimage including resources, account checksum bytes, recovered-key bytes, ownership after caller data changes, provider failures, duplicate-resource rejection before hashing, checksum mismatch and account mismatch. The stub digest and signature are NOT a valid signature vector for the extended message. An attempted new offline signature fixture generation was blocked by the tool; no alternate signing was attempted. Positive real Keccak/Secp256k1 verification of a resource-bearing Verify fixture remains an explicit gate. Existing SIWE cryptographic evidence is separate. Complete manual engineering-authority audit remains open.

Executed: Clang 23 RPC+Keccak 181/181, installed consumer 7/7, targeted ASan/UBSan 7/7, actual and lexical architecture and pinned source layout PASS. Sessions cb513d73-f798-4125-aecb-b1cb87f07655 and 6d680b6b-6026-4745-82f3-b2861a3dcc07 exited zero. Leak detection disabled.
