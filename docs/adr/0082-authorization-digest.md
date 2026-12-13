# ADR-0082: Provider-neutral EIP-712 authorization digest

- Date: 2026-12-13
- Status: Bounded development increment verified; production qualification open.
- Authority: efea260e0e1412bf476f5b90ec66551ec159e6af.
- Scope: V3 additive default component.

## Decision

Pin the x402 exact EVM profile to 5a7491165101cfeb52125fed3e7dd364978ed236 (specs/schemes/exact/scheme_exact_evm.md). Consult ERC-3009 and EIP-712 at https://eips.ethereum.org/EIPS/eip-3009 and https://eips.ethereum.org/EIPS/eip-712. The exact x402 authorization flow uses the TransferWithAuthorization message and the four-field token domain.

Add X402Digest, dependent only on X402Authorization, X402, Core and the existing Crypto interface. Copy snapshot fields before crossing the synchronous caller-selected Keccak boundary. Encode explicit fixed-width words, with left-zero-padded addresses and Unix timestamps, exact uint256 amount and chain, and a 32-byte nonce. Hash the domain and authorization structures, then their EIP-712 envelope. Do not add a generic ABI or typed-data parser, new provider, signer, signature, payment, or I/O. Propagate the first typed crypto error without further calls.

Return passive typed hashes. Resource identity and independent policy are not part of the EIP-3009 digest; future approval must bind the original capture, policy, resource and current independent evidence. No deployed domain or nonce freshness proof, approval or time revalidation is implied.

## Verification

Default recording provider checks exact encoded bytes and failure propagation at each of seven calls. Optional existing EthashKeccak is checked against a synthetic fixture generated with a separate Python Keccak-f[1600] implementation using legacy Keccak padding; cross-checked against empty/abc and published ERC-3009 domain and transfer type hashes. The Python reference was executed in the local analysis environment, not installed in the SDK or used as a production implementation. No live token or key material. See VERIFICATION.md for observed results.
