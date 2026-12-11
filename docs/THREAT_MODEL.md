# Initial threat model

Assets: transaction intent, chain identity, amounts, signing authority, private keys, endpoint credentials, and application availability. Attackers include malicious RPC providers, manipulated calldata/ABI, hostile remote inputs, compromised dependencies, and unauthorized application callers.

| Boundary | Risk | Mitigation / required verification |
|---|---|---|
| RPC/HTTP/WS | malformed responses, replay, oversized messages, stale or false chain state | strict schemas and bounds, TLS verification, chain identity checks, deadlines and negative/fault tests; document provider trust |
| Binary codecs | overflow, out-of-bounds access, noncanonical input | checked sizes and integer arithmetic, canonical validation, fuzz and sanitizer coverage |
| Signer | key disclosure, unauthorized or wrong-chain signature | separate signer contract, explicit approval, domain/chain validation, no secret logging or storage by default |
| Submission | duplicate transfers, ambiguous network failures, reorg | explicit lifecycle, hash/nonce reconciliation, bounded retry, no blind resubmission |
| Supply chain | malicious or incompatible dependencies | pin versions/provenance, license/vulnerability review, qualified crypto, SBOM at release |
| Integration | inadvertent Mainnet transfer | test-only development, explicit caller consent and network identity; no automatic send |

Production security and external audit are NOT VERIFIED. No credentials, funds or live signing are needed for the initial baseline. Revisit before each new trust boundary.
