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

HTTPS candidate boundary: verify the peer certificate and configured DNS identity before writing, no implicit redirects/proxies/retries, explicit caller-selected numeric route or opt-in system resolution and trust file, TLS 1.2 minimum, bounded headers/body/staging buffer, no compression decode or EOF-delimited success, Unknown delivery after write initiation. Local loopback trust/limit/cancellation tests are development evidence only. Caller-pumped single-thread lifecycle, provider exceptional-resource failures, certificate policy/provenance, native DNS resource and shutdown qualification, real external endpoint behavior and broader fault/reentrancy qualification remain open.

WSS candidate: mandatory verified TLS, numeric route, no compression, outbound UTF-8 validation, bounded application reads with one sentinel byte and no automatic retry. Upgrade uses provider-specific HTTP limits. Separate persistent WssSession supports sequential bounded send/receive and explicit normal close, but no guarantee of graceful shutdown on failure, concurrent session I/O or unsolicited message correlation. No automatic reconnect/replay. First text message is not authenticated RPC correlation. The separate SessionRouter admits only the reserved response ID and locally registered subscription IDs, fails closed on unknown or malformed inbound messages, and requires the caller to abort the connection and invalidate on transport failure. No event queue or replay. Broader protocol/fault/resource and provider security qualification remains open.

Production security and external audit are NOT VERIFIED. No credentials, funds or live signing are needed for the initial baseline. Revisit before each new trust boundary.
