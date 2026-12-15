# Architecture

## Style

A cohesive modular library with dependency inversion at genuine volatile boundaries (transport, signer, external service adapters). Value semantics and policy-based composition for deterministic codecs; explicit runtime injection where consumers choose providers. Compared with a single layered library, the selected decomposition permits independent consumers and tests. Microservices, plugin ABI, database and full DDD layering are deferred until a real requirement exists.

## Identity and ownership

Display name: Onchain SDK for Base. Derived repository slug: onchain-base-sdk. Technical identifiers derived from the approved name: CMake project Onchain_Base_SDK, CMake exported package OnchainBaseSdk, target namespace OnchainBaseSdk::, C++ module prefix onchain, C++ namespace onchain. Naming follows the pinned NAM rules. Source .cppm exports declarations; .cpp owns non-trivial implementations. No project headers except documented ABI boundaries.

## Planned dependency graph

An arrow points from consumer to dependency. Names represent responsibility, not already-built targets.

```mermaid
flowchart TD
  Apps[Consumer applications] --> Base[Base extensions]
  Apps --> EVM[EVM operations]
  Apps --> Adapters[Optional transport / caller-owned signer adapters]
  Base --> EVM
  EVM --> RPC[RPC protocol]
  EVM --> Codec[Encoding and crypto contracts]
  RPC --> Transport[Transport contract]
  Codec --> Core[Core value types]
  RPC --> Core
  EVM --> Core
  Adapters --> Transport
  Adapters --> Core
```

Text fallback: Core has no project or third-party dependency. Codec modules depend on Core where needed; the transport contract owns standard-library-only message/control values and has no project dependency. RPC depends on Core and transport contract. EVM depends on RPC, codec and Core. Base depends on EVM. Adapters depend inward on their stable contracts, never the reverse. Services such as x402 and identity enter through separate dependency-ready ADRs. Do not create empty scaffolding modules.

## Cross-platform implementation policy

The SDK uses Standard-First C++26, modules organized by feature responsibility, and one public contract across platforms. Do not duplicate a subsystem by OS or create empty platform directories. Introduce a component-local `platform/` directory only when native APIs are necessary to preserve an explicitly documented contract. Share adapters for OS families (e.g. POSIX), select mutually exclusive implementation units at configure time with target-local CMake, and confine small OS/feature macros to the selected native implementation. Public interfaces, domain algorithms and common implementation units must not expose OS headers, platform-dependent public layouts, or scattered platform conditionals. Native resources have deterministic RAII ownership. A private module partition may declare the internal adapter contract; it is not exported or installed. Unsupported native backends fail explicitly. Use independent hosted build, CTest, architecture, install/import and native behavior evidence before claiming platform qualification.

Journal is the reference: `src/evm/journal/journal.cppm` (stable API), `journal.cpp` (common reservation and recovery), `journal_backend.cppm` (private implementation partition), and `platform/posix.cpp` / `platform/windows.cpp` (exclusive selection by CMake). The optional legacy Linux API remains unchanged for compatibility. Architecture enforcement validates exact private partition ownership and importers and the implementation units selected for the configured target OS. See ADR-0040.

## Data and trust authority

The configured chain is authoritative for canonical balances and transaction status subject to finality and provider trust. A provider response is untrusted input, not proof of chain correctness. The caller controls endpoint configuration and explicit operation approval. The signer controls private-key material; core never owns custody. User-supplied chain/asset/amount and external transaction drafts require validation before signing. Amounts are exact integer base units, never floating point.

## Runtime and deployment

In-process library; consumers own event-loop scheduling and lifecycle. No mandatory daemon or database. Deterministic core operates offline. HTTP/TLS and WebSocket are replaceable adapters, async operations have explicit deadline/cancellation contracts. Do not expose Boost/OpenSSL/Qt types in core public interfaces.

## Enforcement

Before implementation: establish allowed edges per introduced target/module, test lexical negative cases and validate configured CMake File API and P1689 import graph. Core must not depend on Base, transport implementation, Qt, credentials or storage. The larger graph is planned. The observed current graph is recorded in architecture.json and docs/VERIFICATION.md: onchain.core and onchain.encoding.rlp are independent, dependency-free modules. RLP owns canonical wire encoding, with bounded resource use for byte strings, lists, and unsigned 256-bit integers. Shared frame validation bounds depth and total item count; list decode validates all descendants before copying immediate children. The ABI module onchain.encoding.abi depends on onchain.core for exact Address and UInt256. It owns strict scalar and flat-tuple head/tail encoding with a bounded size/parameter budget. The optional aggregate layer onchain.encoding.abi.aggregate depends on onchain.encoding.abi, validates schema/expanded node budgets, and recursively computes static widths and canonical local head/tail offsets using the scalar codec. No crypto, RPC or signer dependency. The independent onchain.crypto module depends only on core; it owns structural signature/public-key wire validation and deterministic provider dispatch helpers. Keccak and secp256k1 implementations enter through explicit caller-selected contracts; concrete adapter qualification is separate. The optional onchain.crypto.secp256k1 adapter depends inward on Crypto/Core and privately on the exact candidate provider. The optional onchain.crypto.keccak adapter depends inward on Crypto/Core and privately on ethash::keccak (standalone hash library only). Default, individual and combined opt-in build graphs have explicit profiles; separate optional component packaging prevents unrelated provider discovery. No custody or signing dependency. onchain.transport is independent of Core, ABI, Crypto and external providers; it owns validated message/deadline/cancellation/reply limits and asynchronous completion/delivery classification. The initial optional onchain.rpc.codec module owns bounded single-envelope JSON-RPC validation, exact string ID correlation and lossless numeric-token result/error-data serialization. It has no project dependency, and privately uses the explicitly selected Boost.JSON SAX parser candidate. The optional onchain.rpc.client module composes Codec and Transport with a client-local monotonic ID sequence and owned completion state. It introduces no external provider types or Core dependency. The experimental onchain.transport.https adapter depends inward on Transport only, privately using Asio/Beast/OpenSSL/Threads. Explicit numeric routing or opt-in asynchronous system name resolution with independent authenticated DNS identity, caller-driven single-exchange polling, bounded SDK route list and HTTP framing, mandatory TLS verification and conservative delivery evidence. Native resolver shutdown is not hard-deadline bounded. The experimental onchain.transport.websocket one-shot WSS adapter depends only on Transport, privately using the same Asio/Beast/OpenSSL candidates, with independent package/profile and bounded text read/write. The same Wss module now also exposes a separate sequential persistent WssSession with one accepted operation, explicit connection lifecycle, independent bounded send/receive and normal close. The codec also owns a bounded single-flight SessionRouter, independent of transport: reserved request ID and registered subscription IDs, strict per-message correlation and terminal invalidation. Applications compose it with WssSession; no new module edges or queued dispatch. Concurrent session I/O and automatic subscription orchestration remain planned. See ADR-0011 through ADR-0020. The default onchain.evm.events module depends only on Core and owns explicit block/log identities and a bounded parent-linked block continuity cursor. It is independent of transaction signing, storage, transport and RPC; caller attests and rolls back effects before explicit rewind. BlockLogCursor composes BlockCursor for complete fixed-filter log identity replay and explicit rollback, with bounded owned histories and no new module edges. NotificationQueue remains connection-local in RpcCodec. See ADR-0036, ADR-0037 and ADR-0041.

`onchain.evm.contract` depends on Core and internally on Abi; it owns passive chain-bound call assembly from a fixed selector and already encoded ABI words. `onchain.evm.contract.erc20` depends on Contract, Core and Abi; it provides typed ERC-20 call preparation and strict ABI result decoding. Neither depends on RPC, signing, network adapters, journal or an external crypto provider. They are additive default installed components. See ADR-0052.

## P04 NFT call boundaries

`onchain.evm.contract.erc721` composes Contract, Core and ABI for ERC-721 read, approval, transfer, metadata and ERC-165 calls. `onchain.evm.contract.erc1155` composes Contract, Core, ABI and AbiAggregate for ERC-1155 reads, operator approvals, single/batch safe transfers, URI and ERC-165 calls. The latter retains bounded dynamic array handling (1,024 items) and strict ABI result decoding. Both remain offline call-preparation modules; neither depends on RPC, transport, signing, wallet or storage. See ADR-0053.


## Solidity ABI JSON code generation

`tools/abi_codegen.py` is a Python 3.10+ developer utility, not an SDK runtime component. It reads a standard Solidity ABI array or a compiler artifact containing an `abi` array, derives canonical function signatures and Ethereum Keccak selectors, and writes a C++26 module interface plus implementation. The generated module composes `onchain.encoding.abi.aggregate` and `onchain.evm.contract`, producing owning selector-prefixed calls and strict typed result decoders.

The generator supports scalar address/bool/int/uint/fixed-bytes/dynamic-bytes/string/function types, tuples and nested fixed/dynamic arrays. Generated functions preflight expanded value-node and aggregate dynamic-byte budgets before allocating owning ABI nodes. The aggregate codec remains the authority for canonical offsets, fixed-array lengths, total encoded size and expanded node limits; schema nodes are capped at the codec's 4,096-node limit. Parsing rejects duplicate JSON keys, duplicate signatures, four-byte selector collisions, malformed parameter objects, unsupported types, excessive ABI size/count/depth and payable methods (the current `contract::Call` has no value field). Generated functions include passive call preparation and strict `decodeResult_<function>` output decoders. Multiple return values use generated result structs; zero-return functions reject unexpected response bytes. Event/error/constructor bindings are not generated. No RPC, signing, network or submission code is emitted.

The script is installed under `share/OnchainBaseSdk/tools/abi_codegen.py` and can also be used from a source checkout:

```sh
python3 tools/abi_codegen.py --input Token.json --module-name onchain.generated.token --output-dir generated --stem token
```

The CMake build compiles a generated fixture as a real C++ module and tests exact selector/calldata bytes, tuple/array layout and ownership, plus typed output decoding for scalar, tuple, tuple-array and multi-output forms. Python parser tests cover the CLI and malformed/ambiguous inputs. Python is required only to run the generator or SDK test suite; the installed SDK libraries have no Python runtime dependency.

## P07 passive payment requirements

`onchain.payment.x402` owns validation of one projected x402 V2 exact EVM
EIP-3009 authorization option against independent caller constraints. It imports
only Core for exact integers and addresses. The default installed X402 component
has no runtime dependency on a JSON library, HTTP, RPC, signer or facilitator.
This boundary is passive. The optional `onchain.encoding.json` module owns the
shared bounded duplicate-aware JSON parser previously private to RpcCodec.
`onchain.payment.x402.json` composes that parser and X402, never RpcCodec or a
network adapter. Both JSON components are currently selected by the existing
experimental RPC build profile and explicit Boost.JSON prefix; X402 itself
remains independent. Default `onchain.encoding.base64` owns canonical RFC 4648
encoding/decoding without third-party dependencies. Optional `onchain.payment.x402.http`
composes Base64, X402Json and the provider-neutral Http response contract for
passive HTTP 402 projection; it imports no concrete network adapter and performs
no I/O, signature construction, approval or settlement.
The provider-neutral `onchain.transport.http` module adds an independent owning
HTTP request/response and asynchronous exchange contract using existing transport
controls and delivery evidence. It retains final status and separate header
occurrences, including non-2xx responses, with no network provider dependency.
The existing body-only RPC Transport and HttpsTransport public contract retain
RPC status mapping. The optional Https component now also exports
`HttpsHttpTransport`, which shares the private TLS/routing/I/O engine and returns
the owning Http response. The HTTP adapter permits explicit-length or bodyless
final responses only; parsed repeated field occurrences are retained, but
provider grouping can change order across different names.
The typed response overload preserves all initial field occurrences and delegates
to the original borrowed-header decoder, never interpreting the body as a challenge.
The optional combined RPC/HTTPS test profile exercises the entire passive
TLS-to-x402 projection using a pinned PaymentRequired fixture; this adds no
production dependency or automatic payment flow.
The default X402Authorization component adds an owning unsigned preparation
snapshot, dependent only on X402 and Core. It revalidates the mutable requirement
against independent policy and checks explicit payer, nonce and time bounds.
No cryptography, signer, I/O or approval is involved.
X402Digest consumes the immutable authorization snapshot and the existing
caller-selected Crypto KeccakProvider. Its fixed-size EIP-712 encoding has no
concrete provider, signer or network dependency. X402Approval binds the immutable reviewed authorization, digest, independent policy bounds and caller-attested block/domain/nonce observation. It requires explicit approval and revalidation before subsequent use; no signer or network dependency. The real-provider integration fixture verifies that equal EIP-712 digests for
distinct resource identities do not make local approvals interchangeable.
X402Verification rechecks the approved review, rederives all three hashes and
uses the existing recovery and Keccak interfaces to check a supplied EOA signature.
No signer, key custody, wire payment or settlement dependency.
The combined Keccak/secp256k1 test profile qualifies passive verification with
an independent offline public signature vector, without changing the default
provider-neutral production graph. X402Json also projects bounded V2 settlement
reports against independent expected network, payer and amount. Remote claims,
including pending or reported success, are not confirmation or retry authority.
X402Http projects a unique PAYMENT-RESPONSE header through the same bounded
Base64 and JSON validation, retaining the final HTTP status independently of
the remote settlement claim. X402Json also compares a bounded PaymentPayload
against independently supplied exact reviewed values; it shares the accepted
option decoder without adding a cryptographic provider or submission path.
X402Payload composes the existing JSON matcher and immutable verified record,
rechecking independent current approval evidence before matching exact values.
It introduces no concrete provider or submission dependency.
The combined RPC/Keccak/secp256k1 test profile qualifies this boundary
against the existing offline public signature fixture. X402Settlement reconciles caller-attested typed receipt events with the historical
verified authorization and independently classifies canonical finality. No network
or receipt acquisition is implicit. Reconciliation results retain chain, reported
transaction and observed block identities even when evidence conflicts or is
noncanonical. A bounded receipt/block JSON projection supplies owning decoded
observations with exact selected-token event ABI validation; no implicit RPC
acquisition. Offline integration verifies correlated RPC results and the raw
receipt log budget without introducing a production dependency on RpcCodec.
The combined TLS and crypto regression receives synthetic settlement and
correlated receipt/block result envelopes over authenticated loopback HTTP,
then reconciles against an independently verified offline authorization.
An isolated Base-identity EVM read-only oracle independently checks the
EIP-712 digest and recovered payer against the expired public test vector.
No production chain policy or state-changing submission is added.
A historical isolated Cancun fixture exercises exact synthetic token state,
nonce consumption, explicit preflight and actual mined receipt reconciliation.
See ADR-0074 through ADR-0098.

## P08 identity

The default Siwe component (`onchain.identity.siwe`) imports only Core. It validates a bounded, restricted ERC-4361 message against independent relying-party expectations and preserves the original bytes. ADR-0155 adds a separate extended policy for explicitly expected statement, not-before, request ID and ordered HTTPS resources, revalidated throughout the signature, account and challenge flow without adding dependencies. The separate default SiweVerification component composes Siwe and Crypto to check canonical ERC-55 spelling and ERC-191 EOA recovery against the original message. Origin authentication, account-type determination, replay state and session establishment remain application responsibilities. The installed verification consumer also checks the fixed expired vector against a network-isolated read-only EVM oracle. The separate default SiweChallenge component revalidates current policy and delegates one atomic compare-and-consume request to an application-owned store. No production store, retry or session issuance is implicit. A standalone SQLite qualification fixture verifies process restart, transactional competition and ambiguous commit behavior without adding SQLite to SDK dependencies. The separate default SiweAccount component reuses BaseFinality to qualify independently attested current-head empty-code evidence against a revalidated message. Its explicit checkAndConsume operation composes that validation with SiweChallenge's atomic store boundary (ADR-0153). It does not infer EOA type or session authority. The explicit establishSession and establishSessionExtended paths additionally compose account evidence with an application-owned SessionStore that consumes the challenge and establishes a non-bearer session record in one durable transaction (ADR-0161). The SDK does not issue credentials or provide session authentication; the new record expiration cannot exceed signed expiration. ADR-0162 adds explicit coherent record inspection and atomic permanent revocation through a separate application-owned SessionLifecycleStore. Successful inspection is historical, not authorization, and caller-owned session IDs are not credentials. SQLite remains a disposable standalone fixture. The optional SiweAccountRpc component acquires bounded provider-attested empty-code evidence with a caller-driven six-request session and does not depend on an account store implementation (ADR-0154). An installed standalone RPC fixture qualifies actual isolated read-only account code and head result acquisition with reconstructed correlated envelopes and explicit negative cases. See ADR-0099 through ADR-0105.

## P09 framework-neutral external signer boundary

Owner-directed correction: no Qt-specific adapters in this repository. The
existing `onchain.evm.transaction.signing` module and TransactionSigning
component own the optional CallbackSigner convenience and caller-driven
single-use AsyncSession. Request data uses owning STL and existing domain
types; attempt IDs are explicit caller-unique 16-byte values, not authorization
tokens. Reuse canonical compact signature validation and VerifiedSignature
block/digest/address checks. The session retains no callback, worker, provider
reference or transport; ambiguous failures after handoff require reconciliation.
No additional module edge, component, concrete provider, or platform framework
dependency. Framework bindings are downstream integrations; portability of the
SDK itself remains a separate tested toolchain claim. See ADR-0072.

The default Basenames component (`onchain.identity.basenames`) imports only Core and Crypto. It owns bounded local ENS namehash and Base-specific reverse-node derivation. Explicit caller-selected KeccakProvider, no resolver, transport, signer or concrete hash adapter dependency. The native resolver and normalization expansion remain separate upcoming increments; namehash is not identity proof. See ADR-0106 and ADR-0107.

The additive BasenamesResolver component depends publicly on Core, ABI and Contract, privately on Basenames for the shared chain-to-coin-type mapping. It owns passive read-only calldata and strict bounded result decoding. RPC correlation, deployment authority, block identity and primary-name confirmation remain outside this component. No concrete crypto provider or RPC dependency is introduced. See ADR-0108.

Optional BasenamesResolverRpc composes the existing Resolver and RPC Client/Codec owners, using the established caller-driven one-shot read-session pattern. It does not introduce a transport or concrete crypto provider. Typed registry/address/name observations retain the actual prepared call, node and caller-selected/rechecked block. Multi-record primary confirmation and independent deployment qualification remain separate. See ADR-0109.

BasenamesResolverRpc also correlates four caller-attested native observations in one selected block, reusing Basenames namehash and the passive Resolver methods to recompute expected calls. It has a private Basenames dependency and publicly exposes the abstract Crypto provider only; no concrete provider is loaded. See ADR-0110.

Optional Verify owns passive bounded service-response projection using Core and the existing JSON owner. It introduces no transport, secret handling, identity proof or claim authorization. See ADR-0113.

Verify now reuses the restricted Siwe owner for identity-prefix validation and owns exact service-specific resource-set correlation. It does not change the default SIWE grammar or provide a signature-verified request. See ADR-0114.

Verify additionally composes the abstract Crypto owner for exact original-message EOA recovery after service policy validation. No concrete provider, signing, replay store or transport is selected. See ADR-0115.

Verify composes the existing SiweChallenge owner for application-owned challenge consumption, retaining exact service-specific signed message and policy correlation. No persistence adapter or network request is introduced. See ADR-0116.

Verify owns a passive backend JSON projection gated by the existing challenge-consumption contract, with owned wallet/action response expectations. No new transport or credential owner is introduced. See ADR-0117.

Verify owns the passive token-claim projection and an application-owned atomic TokenStore interface distinct from SiweChallenge. The standalone SQLite challenge consumer shares a disposable fixture store with the original SIWE consumer; no SQLite production dependency is introduced. See ADR-0118.

The independent installed Verify SQLite fixture now qualifies the TokenStore contract using application/token uniqueness across independent processes, separate from challenge persistence. No production persistence dependency is introduced. See ADR-0119.

Verify additionally offers explicit account-checked preparation using the existing SiweAccount and BaseFinality owners before one confirmed challenge consume. The returned check-time snapshot is passive, not dispatch authorization or proof of account state at commit. The legacy preparation path remains available; no new external provider or transport dependency. See ADR-0160.

The optional Earn owner uses Core and the existing JSON owner for passive mainnet vault discovery. It selects no transport, signer, vault, financial action or deployment trust anchor. See ADR-0120.

Earn owns a separate additive vault-details projection with independent identity correlation and bounded exact financial quantities; the existing discovery projection remains unchanged. See ADR-0121.

Earn additionally owns bounded position and earnings projections; independent wallet/vault policy and reported token metadata are distinct from deployment authenticity. No transport or transaction owner is introduced. See ADR-0122.

Earn additionally owns passive queued-redemption and incentive status observations; the additive wrapper preserves existing detail layout. No claim or financial execution owner is introduced. See ADR-0123.

The optional Stocks owner composes Core and JSON for passive reference catalog projection. It does not select a transport, wallet, verified contract, execution route or legal eligibility policy. See ADR-0124.

Stocks additionally owns passive protocol address, NAV feed and normalized supply observations with independent chain/token selection; no concrete transport or trust anchor is introduced. See ADR-0125.

Stocks additionally owns passive metadata and cached document reference projections, keeping stable API links distinct from reported document availability. No transport, PDF processor or document trust owner is introduced. See ADR-0126.

Stocks additionally owns passive corporate action summaries and details, distinguishing API UUIDs from opaque event IDs and reported history from independently verified chain state. See ADR-0127.

Stocks owns passive fixed-origin read request plans and decoder-policy correlation without importing a concrete transport or introducing an automatic dispatch path. See ADR-0128.

Earn owns passive fixed-origin GET plans with owning vault/wallet policy and typed decoder correlation; the transport and financial action boundaries remain independent. See ADR-0129.

The separate ReadHttp owner depends on Earn, Stocks and abstract Http, leaving passive plans independent of transport. Origin configuration is explicitly declared by the caller, not proven by the bridge. See ADR-0130.

The optional ReadHttps owner composes ReadHttp and Https only in the combined RPC/HTTPS profile. It rejects mismatched retained concrete endpoint identity before accepting a read; neither passive plans nor the abstract bridge acquire concrete dependencies. See ADR-0132.

Stocks owns passive non-JSON asset request plans and redirect observations separately from JSON reads. No asset transport or destination trust policy is introduced. See ADR-0133.

ReadHttp and ReadHttps also compose the passive Stocks asset reference owner with bounded single HTTP exchanges. No download or redirect destination transport is introduced. See ADR-0134.

Earn owns the enriched discovery projection, sharing bounded catalog and incentive parsing with existing read-side decoders while retaining the legacy public layouts. See ADR-0135.

The enriched Earn catalog plan reuses the existing bounded JSON HTTP bridge and concrete origin check through additive overloads; legacy plans and result layouts remain independent. See ADR-0136.

Earn owns passive unsigned envelope inspection, separate from transport and transaction execution. Independent semantic call expectations are mandatory; no executable result is exposed. See ADR-0137. ADR-0167 adds independent six-call Morpho ERC-4626 vault observation and API quantity comparison, using existing ABI, ERC20, Contract and BaseFinality owners. Caller authenticates the deployed code, provider and canonical block; differing observations are not assumed simultaneous. ADR-0168 adds the separate opt-in EarnRpc owner for a bounded nine-request vault observation/comparison session, with exact block/parent recheck and no partial result. ADR-0169 extends that session with same-block wallet share balance and exact gross ERC-4626 conversion (eleven reads), optionally compared with the independently associated position response. No implicit RPC dispatch by the passive Earn owner or financial action.

The existing HTTPS owner also accepts a single bounded HTTP/1.1 chunked response coding; dechunked body and initial field observations remain separate from trailers and wire serialization. See ADR-0138.

The Verify owner separates passive Onchain response inspection from the existing social verification token lifecycle (ADR-0140). ADR-0163 adds restricted Base Sepolia EOA request validation and passive JSON preparation using explicit consumer identity, exact signed-resource validation, account evidence and atomic challenge consumption. ADR-0164 adds explicit candidate SignerRegistry view-call preparation and block/call/reply correlation, consuming existing ABI and Contract owners; caller authenticates registry deployment, consumer policy and provider evidence. ADR-0165 adds the opt-in VerifyRpc component, a caller-driven four-request registry read session with exact network, EIP-1898 block-hash call, unchanged latest header/time and fresh response validation. ADR-0166 additionally supports caller-driven current head acquisition (finalized/safe/latest, six reads in total) without requiring externally assembled head evidence. No onchain authorization, signing, credential dispatch or write execution boundary is added.

## Native ENSIP-15 (ADR-0197)

`onchain.identity.basenames.ensip15` owns the native Unicode/ENS normalization
algorithm and immutable compiled reference tables. It depends inward on the
existing Basenames and Crypto contracts; the lightweight ASCII/namehash and
resolver components do not depend on it. Applications select its bounded
`NativeEnsNormalizer` explicitly. The installed static component links no
foreign normalization provider. Raw and canonical Unicode qualification
operations use a separately documented 128 KiB cap; the resolver profile
remains unchanged. Table generation is deterministic developer tooling, not
part of the build or runtime. Reference data license is installed separately.


## E01 — EntryPoint v0.7 UserOperation boundary

`onchain.evm.account.operation` imports Core and Crypto only. This default
installed component owns bounded passive packed UserOperation fields and
version-specific hashing; it cannot sign, submit, resolve a deployment or
select a sponsor. It is not the existing EIP-1559 transaction subsystem.
Future bundler, account policy and paymaster composition must point inward
and preserve the explicit version and independently authenticated identity.
See ADR-0199 and the extension register in ROADMAP.md.


E01 versioned digest profiles share the existing operation-field validation
and word encoding; explicit v0.8/v0.9 EIP-712 methods preserve v0.7.
The optional `onchain.evm.account.bundler` module imports Core, RpcCodec
and Json; it owns passive read plans and strict correlated receipt projection,
not endpoint selection, I/O, signing or finality. See ADR-0200.


E01/E02 Bundler now additionally imports the existing UserOperation module
for shared packed operation fields and checked gas widths. Estimation and
sponsor wire plans and typed response projection reuse existing JSON/RPC
boundaries; no signing, transport, service selection or custody is added.


E01 default SimpleAccount component imports Core, Abi and Contract; it owns
the bounded reference execution/factory ABI profile without authorization or
network access. Bundler additionally imports Crypto to capture the explicit
version-specific operation digest and own the full reviewed wire snapshot.
Caller-attested simulation, explicit approval, external signer/verifier and
passive submission/lookup plans remain separate boundaries. No custody,
automatic dispatch or finality. See ADR-0201.


E03 BaseBridge imports Core, Crypto, Abi and Contract. Passive transfer
calls preserve native value and explicit chain pair; withdrawal hash
and read flags are separate protocol observations. No provider selection,
token approval, proof construction, transaction dispatch or finality
inference. See ADR-0202.


E03 BaseBridge reuses the existing AbiAggregate encoder as a private
implementation dependency for Portal2 v1.8 nested proof/finalization calls.
Version-zero output-root and withdrawal commitments correlate to explicit
caller observations. BaseBridge privately reuses Rlp for bounded, read-only
account and storage trie membership verification against independently
authenticated output roots and message passer code hashes. Deployment,
proxy implementation, dispute-game and canonicality authority remain external.
The existing passive Portal2 call preparation does not imply proof verification. BaseBridge also reuses Events log/block identities to decode owned MessagePassed observations, recompute withdrawal hashes and correlate restart status reads on the two chains. Readiness and finalized flags are observational, not dispatch authorization or successful recipient execution.


E04 BaseDenim imports Core, Events, EventsRpc and RpcCodec under the
existing RPC profile. It projects optional millisecond timestamps and
validates adjacent 200ms canonical block observations; existing cursor,
subscription and finality owners retain their responsibilities. The
retired Flashblocks wire protocol is superseded rather than duplicated.
See ADR-0204.


Denim TimedCursor composes the existing BlockCursor for structural
continuity and retains only bounded timing metadata alongside that
history. Staged observation prevents timing failures from advancing
the underlying cursor. Mined transaction and log projections correlate
against explicit header identity; existing event RPC decoding remains
the owner of log ordering and removal validation. No duplicate
transport or durable storage implementation.


E05 Defi imports Core, Abi and Contract with a private AbiAggregate
implementation dependency. Initial reference Uniswap V2 and Aave V3
profiles own typed passive call encoding and strict numeric projections.
No duplicate ABI encoder, new dependency, transport or authorization.
The owner-approved scope also requires separate Uniswap V3/V4 profiles
with their own wire semantics, bounds and deployment verification;
ADR-0205 records this acceptance expansion.


E05 Defi reuses the existing Core, Abi, AbiAggregate and Crypto provider
interfaces for versioned V3/V4 contract encodings. V4 owns the fixed
typed single-pool action sequences, pool key and bounded Permit2 wire
profile; existing integer-width helpers are shared with V3. No new
external dependencies, transport, signing or automatic authorization.
See ADR-0206 and ADR-0207.


E05 BaseExecutionReview composes Core, BaseFees, Contract and Transaction
at the Base layer. It owns immutable economic review terms and
caller-attested same-block simulation evidence, checks exact unsigned
preimage identity, ERC20 gross effects and native fee/value budgets,
and emits passive unsigned approval output. Defi remains independent
of Base-specific fee policy. No duplicate encoding, fee arithmetic,
simulation engine, signer or transport. See ADR-0220.


BaseExecutionReviewRpc is an optional RPC-layer adapter over the
existing economic review, TransactionRpc and BaseOracleRpc owners.
It adds a serialized read-only account observation session and
correlates the exact prepared transaction, block, fee call identities
and caller-authenticated supplemental evidence. No new transport,
fee arithmetic implementation, signer or submission path. ADR-0221.
