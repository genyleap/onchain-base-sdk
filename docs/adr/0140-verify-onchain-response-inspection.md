# ADR-0140: Passive Verify Onchain response inspection

- Date: 2026-12-13.
- Base: 7a8e7ac3f05b4e4b92dd79997a732b608c898a6b.
- Engineering authority: efea260e0e1412bf476f5b90ec66551ec159e6af.
- Status: Restricted local structural inspection; cryptographic and service qualification remain separate.

## References

Official documentation reviewed 2026-12-13:
- https://docs.base.org/sdks/base-verify/overview
- https://docs.base.org/sdks/base-verify/verify-users-onchain

The published Onchain service differs from the social verification token API.
It is currently Base Sepolia only (84532). The successful response has an
identityHash (bytes32), integer Unix expiration and signer signature.
The registry consumes uint40 expiration; the response omits the chain,
wallet, consumer contract and policy hash. No API key is required for
this distinct service, but the user's signed SIWE message is the credential.
No such credential is supplied or generated in this increment.

## Decision

Add inspectOnchainResponse with an explicitly selected Sepolia context,
caller time and local maximum remaining lifetime (1–3600 seconds).
Require HTTP 200, existing 16 KiB input bound, bounded duplicate-aware
JSON and exactly the three documented success fields. Check nonzero
bytes32 identity encoding, restricted 65-byte hex signature encoding,
and integer uint40 expiration strictly later than caller time. The
strict comparison is a conservative local profile, not an assertion
of exact registry timestamp semantics. The 65-byte encoding and upper
lifetime bound are local restrictions, not documented service guarantees.

Return only expiration and remaining seconds. Do not retain or expose
identity or signature bytes, or infer trusted eligibility. The syntax
check intentionally does not validate signature scalars, signer identity
or cryptographic validity. Caller-selected chain is context, not a
response echo. No independent wallet, contract or policy association
can be established from this envelope. Non-200 responses are rejected
without assuming undocumented error body structures. This is not a
service client or authorization boundary. Existing social verification
interfaces, result layouts and target graph remain unchanged.

## Verification scope

Inert byte patterns exercise syntax and time limits, nonzero identity,
strict fields, duplicate rejection, integer spelling, invalid chain,
unsupported status and input size. They are not signed credentials or
positive cryptographic fixtures. No signing, credentialed request, actual
verification, claim, contract deployment or financial action.
See VERIFICATION.md for executed evidence.

Executed: Clang 23 RPC+Keccak+HTTPS 240/240, actual architecture, updated install and installed Verify 11/11 (session 64f06c1c-0c0c-4c32-99df-856aba371c24 exit 0); ASan/UBSan 11/11 (session 1528e815-897f-436f-85af-6c7c5e15dc81 exit 0; leak detection off). Source layout, lexical architecture and diff checks PASS. No hosted CI used for these results.
