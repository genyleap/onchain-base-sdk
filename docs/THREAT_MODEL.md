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

## P10 release threat-model review (2026-12-14)

Reviewed source baseline: `3428eb8e523ffd727fad6730c124203cc77e76dd`.
This is a first-party design/contract review, not a complete source audit or
an external security assessment. The SDK is an in-process library, not a
wallet, identity authority, financial adviser, custody system, or consensus
verifier. Remote responses, user inputs, generated ABI descriptions and
application-supplied observations remain untrusted until validated at their
own boundaries. A trusted caller selects policy independently of a response;
the SDK cannot authenticate the caller's internal authorization decision.

### Security invariants and acceptance evidence

| Trust boundary / security objective | Existing control and observed evidence | Mandatory remaining acceptance |
|---|---|---|
| Untrusted codecs and ABI generation: integrity and bounded resource use | Exact arithmetic, canonical encoding, explicit size/depth/node bounds and duplicate-aware JSON; P01/P04 reviews and FUZZING.md record golden, negative, fuzz and instrumented executions | Current full-profile sanitizer/fuzz and independent source review; do not infer absence of defects from historic tests |
| Network origin and chain observations | HTTPS/WSS source checks peer verification, configured host identity and OpenSSL runtime floor; ADR-0190/0191/0192 show 3.5.9 development and provider-selection evidence; correlated block-bound reads reject changed headers | Exact SSL/Crypto binary and complete transitive runtime identities, approved patched providers, native resolver and platform lifecycle qualification; independent endpoint/chain trust |
| Transaction approval, external signer and submission | Immutable capture, explicit approval, digest/address correlation, attempt identity and conservative ambiguous-delivery state; P03 and EXTERNAL_SIGNING.md | Authenticated external signer, independent user authorization, application key custody and durable reconciliation; current platform fault and lifetime review |
| Durable journal and indexing effects | Explicit reservation/reconciliation and reorg recovery with caller-owned atomic effect/checkpoint commit; P03/P06 local EVM and SQLite restart evidence | Native platform filesystem and physical durability assumptions; production store integration, power-loss/rollback handling, leak-enabled current runtime qualification |
| Payment and settlement | Exact asset/amount/recipient and reviewed resource binding; EIP-3009 time/nonce/domain checks, explicit approval and verified payer; chain/receipt reconciliation distinguishes report, observation and finality (P07) | Independent token/facilitator trust and application replay/effect discipline; resource identity is not part of EIP-3009 digest, matching a digest alone cannot authorize a different resource |
| SIWE identity and session | Independent relying-party policy and clock, original-byte recovery, current-head account observation; application Store contract requires atomic compare-and-consume and confirmed commit (ADR-0100–0105, 0153–0155, 0161–0162) | Actual application store/session issuance and revocation, origin and account-type authority; empty code at one head does not establish EOA status at a later action |
| Basenames human-readable identity | Explicit trusted NameNormalizer interface, bounded input/output, independent fixed-block forward/reverse correlation; local and public read evidence (ADR-0150, 0173, 0194) | Native C++26 reference-table provenance and full current security/platform review (ADR-0197 records raw, bounded and NFC/NFD conformance); authentic resolver deployment; no name-to-address association alone proves ownership |
| Verify account traits and attestations | Exact provider/action/trait/statement policy and original signed bytes; replay store and separate block-bound registry correlation (ADR-0115, 0118–0119, 0163–0166, 0179, 0196) | Valid independent resource-bearing signature and credentialed backend response, registry/consumer trust and production store; never treat an opaque token or registry response as a reward grant |
| Earn/Stocks financial observations | Passive bounded schemas, independently selected vault/token identity and precision, exact quantities, caller-driven pinned-block reads, explicit comparison and reported age classification (ADR-0181–0188) | Independent deployed ABI/economic and service trust, common time/block anchor where claimed; no inferred financial approval or synchronized API accuracy |
| Distribution, provider and toolchain trust | Explicit candidate selection, current partial package inventory and schema-validated incomplete SBOM (ADR-0175–0177, 0190–0192) | Trusted source signatures, exact source/binary and transitive resolution, current license/advisory review, complete approved distribution notices and clean target-platform release evidence |

### Application-side responsibility and failure containment

Use separate authorization for signing, submission, credentialed service calls
and effects; an observation, successful HTTP result, verified signature or
consumed challenge alone is not that authorization. Treat unknown commit or
delivery outcomes as unresolved until independently reconciled, and do not
automatically repeat irreversible actions. Verify current time and policy
at the action boundary; use monotonic time for deadlines. Keep provider
credentials, session tokens, full signed identity messages, signatures and
wallet-specific data out of routine logs and release evidence. Apply bounded
diagnostics and access controls to application-owned state. The SDK has no
credential rotation, incident-response service or production storage owner.
Applications must define revocation, credential rotation, reconciliation,
recovery and escalation procedures before production operation.

### Current environment and hard gates

At this review, an attempt to inspect the known installed network-version
consumer's resolved libraries using `ldd` was denied before execution by the
server command policy. No alternate route was used to bypass the denial.
The prior observed 3.5.9 header/libcrypto runtime evidence is unchanged;
complete SSL/Crypto runtime linkage and source-to-binary provenance remain
NOT VERIFIED. Earlier Zig execution denial, LeakSanitizer runner restriction,
missing independently approved public keys, absent non-Linux runners and
missing authorized Verify input remain separate blockers. The owner must
approve SDK license/copyright scope; the proposed Apache-2.0 is not a grant.
The development/security gate split does not remove any release criterion.

Disposition: the threat-model inventory and its scoped contract review are
updated. Full manual security review, external audit, current integrated
security execution and P10 acceptance remain NOT VERIFIED. Do not create
additional feature work to substitute for these gates.

ADR-0197 supersedes the former Zig/native-archive blocker. Project-owned
immutable Unicode/ENS tables and C++26 algorithms now execute without an
external normalization provider; pinned raw/bounded ENS and NFC/NFD corpora
passed against the actual installed component. Independent security review,
current sanitizer/fault and platform qualification remain mandatory.
