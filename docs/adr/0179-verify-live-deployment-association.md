# ADR-0179: Public Verify registry deployment association

- Date: 2026-12-14
- Base: 2827ded
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af
- Status: Public read-only deployment association observed; source/ABI and attestation qualification remain open.

## Decision

Extend the independent VerifyRpc consumer with a separately opt-in fixed
deployment observation using installed EventsRpc, Https and Keccak. Keep
the neutral provider-isolation check before importing optional providers.
No production source or dependency change.

The official Base Verify guide identifies the testnet-only registry.
The previously reviewed explorer-published candidate implementation ABI
is associated with the fixed candidate address from ADR-0164. Use the
published ERC-1967 implementation reference to check the association
rather than deriving the expected implementation from the reply.
References reviewed 2026-12-14:

- https://docs.base.org/sdks/base-verify/verify-users-onchain
- https://sepolia.basescan.org/address/0x16617468cd2c249a85db54ee06b9f2df7771b384
- https://eips.ethereum.org/EIPS/eip-1967

Use verified TLS/DNS to sepolia.base.org, one shared 45-second deadline,
128 KiB reply limit, chain 84532 and one provider-reported finalized
block. Check the exact expected implementation reference, obtain nonempty
runtime code for the two fixed addresses at the same canonical block,
hash decoded code bytes with the installed Ethereum Keccak provider,
and recheck the selected header and parent by height. Six bounded
read-only application RPC calls. No arbitrary target selection, retry,
fallback, identity data, key, signature, account access, transaction,
or deployment. Log only public block identity and code digests.

The observed slot association and code hashes do not prove independent
consensus, runtime-to-source correspondence, the proxy's full delegation
behavior, audited ABI, current signer trust or actual service attestation.
Do not promote this historical observation into an automatic production
trust anchor.

## Observed evidence

Existing Clang 23 standalone installed consumer configured and built
the new target verify_deployment_live. Targeted CTest PASS 1/1 (0.97 s);
session b7df2d10-17ae-4bb4-ba92-b43f800e23cd exit 0.
Provider-reported finalized block 71580110,
hash 0x24e91854461675db435bff976ffc7226a32ac65efdb9018ff241d62eed2bbc55.
Expected registry-to-implementation association matched.
Observed runtime Keccak-256:

- Registry: 0x076874ce3e92091768272adf04b38dc035b3a56b7c1f9d4f20d5ea25ef63acd7
- Implementation: 0x0eb42246d9dae16dc16845cadc62662b10a08194a0d2849c665da8ec8f3a5869

Pinned formatter/layout PASS after correcting namespace-scope declaration
spacing. No production rebuild, previous test-suite repetition, or
hosted CI. Independent signature fixture and authenticated service access,
complete source/ABI provenance and remaining P08/P09/P10/P11 gates open.
