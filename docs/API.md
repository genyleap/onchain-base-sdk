# Public API (pre-release)

## CMake

Install to a consumer-controlled prefix. Use the same qualified compiler and standard-library configuration; cross-toolchain module or static-library ABI compatibility is not claimed.

```cmake
find_package(OnchainBaseSdk 0.1.0 EXACT CONFIG REQUIRED)
target_link_libraries(MyApp PRIVATE OnchainBaseSdk::Core OnchainBaseSdk::Rlp OnchainBaseSdk::Abi OnchainBaseSdk::AbiAggregate OnchainBaseSdk::Crypto OnchainBaseSdk::Transport)
set_property(TARGET MyApp PROPERTY CXX_SCAN_FOR_MODULES ON)
```

## Available modules

| Import | Namespace | CMake target |
|---|---|---|
| onchain.core | onchain::core | OnchainBaseSdk::Core |
| onchain.encoding.base64 | onchain::encoding::base64 | OnchainBaseSdk::Base64 |
| onchain.encoding.rlp | onchain::encoding::rlp | OnchainBaseSdk::Rlp |
| onchain.encoding.abi | onchain::encoding::abi | OnchainBaseSdk::Abi |
| onchain.encoding.abi.aggregate | onchain::encoding::abi::aggregate | OnchainBaseSdk::AbiAggregate |
| onchain.crypto | onchain::crypto | OnchainBaseSdk::Crypto |
| onchain.evm.transaction | onchain::evm::transaction | OnchainBaseSdk::Transaction |
| onchain.evm.transaction.signing | onchain::evm::transaction::signing | OnchainBaseSdk::TransactionSigning |
| onchain.evm.contract | onchain::evm::contract | OnchainBaseSdk::Contract |
| onchain.evm.contract.erc20 | onchain::evm::contract::erc20 | OnchainBaseSdk::Erc20 |
| onchain.evm.contract.erc721 | onchain::evm::contract::erc721 | OnchainBaseSdk::Erc721 |
| onchain.evm.contract.erc1155 | onchain::evm::contract::erc1155 | OnchainBaseSdk::Erc1155 |
| onchain.transport | onchain::transport | OnchainBaseSdk::Transport |
| onchain.transport.http | onchain::transport::http | OnchainBaseSdk::Http |
| onchain.identity.basenames | onchain::identity::basenames | OnchainBaseSdk::Basenames |
| onchain.identity.basenames.ensip15 | onchain::identity::basenames::ensip15 | OnchainBaseSdk::BasenamesEnsip15 |
| onchain.identity.basenames.resolver | onchain::identity::basenames::resolver | OnchainBaseSdk::BasenamesResolver |
| onchain.identity.basenames.resolver.rpc | onchain::identity::basenames::resolver::rpc | OnchainBaseSdk::BasenamesResolverRpc |
| onchain.identity.siwe | onchain::identity::siwe | OnchainBaseSdk::Siwe |
| onchain.identity.siwe.verification | onchain::identity::siwe::verification | OnchainBaseSdk::SiweVerification |
| onchain.identity.siwe.challenge | onchain::identity::siwe::challenge | OnchainBaseSdk::SiweChallenge |
| onchain.identity.siwe.account | onchain::identity::siwe::account | OnchainBaseSdk::SiweAccount |
| onchain.identity.siwe.account.rpc (opt-in) | onchain::identity::siwe::account::rpc | OnchainBaseSdk::SiweAccountRpc |
| onchain.payment.x402 | onchain::payment::x402 | OnchainBaseSdk::X402 |
| onchain.payment.x402.authorization | onchain::payment::x402::authorization | OnchainBaseSdk::X402Authorization |
| onchain.payment.x402.digest | onchain::payment::x402::digest | OnchainBaseSdk::X402Digest |
| onchain.payment.x402.approval | onchain::payment::x402::approval | OnchainBaseSdk::X402Approval |
| onchain.payment.x402.verification | onchain::payment::x402::verification | OnchainBaseSdk::X402Verification |
| onchain.encoding.json (opt-in) | onchain::encoding::json | OnchainBaseSdk::Json |
| onchain.payment.x402.json (opt-in) | onchain::payment::x402::json | OnchainBaseSdk::X402Json |
| onchain.payment.x402.payload (opt-in) | onchain::payment::x402::payload | OnchainBaseSdk::X402Payload |
| onchain.payment.x402.settlement (opt-in) | onchain::payment::x402::settlement | OnchainBaseSdk::X402Settlement |
| onchain.payment.x402.http (opt-in) | onchain::payment::x402::http | OnchainBaseSdk::X402Http |

Core exports Address, Hash256, UInt256 and typed parse/arithmetic errors. Address parsing does not validate ERC-55 checksums. UInt256 uses exact base-unit integers and checked addition/subtraction. `UInt256::fromDecimal` parses canonical unsigned decimal integer text (zero or 1–78 ASCII digits, no leading zero padding); `toDecimal` emits the corresponding canonical text. `DecimalError` distinguishes empty input, invalid digits, noncanonical spelling and overflow. This is raw-unit conversion, not a token display-scale converter, asset validation or payment approval. Existing hexadecimal APIs and representation are unchanged. See [ADR-0073](adr/0073-exact-decimal-amounts.md).

RLP exports encodeBytes/decodeBytes, encodeList/decodeList, and encodeUnsigned/decodeUnsigned. Byte-string APIs encode exactly one canonical byte string; list APIs accept or return owning encoded immediate child items and validate all descendants. Integer APIs accept big-endian input up to 32 bytes, remove leading zero padding when encoding, and reject leading zeros when decoding; zero decodes to empty bytes. Limits are 1 MiB payload per item, 32 nested list levels and 65,536 items per tree including the root. Truncated, noncanonical, wrong-kind, trailing and oversized input produce typed errors. These limits are SDK resource policies, not Ethereum wire-format limits. Calls borrow input only synchronously and return owning vectors; recoverable errors use std::expected, allocation failures may throw. Include owning standard headers for standard-library operations used by consumers (e.g. <vector> for vector comparison); project imports are not a replacement for standard-library headers.

Protocol reference: https://ethereum.org/developers/docs/data-structures-and-encoding/rlp/

Initial P03 increment: `onchain.evm.transaction` exports `Fields`, `Error`, `Preimage`, `maximumCalldataSize` and `prepare(expectedChainId, fields)`. It creates owning unsigned EIP-1559 type-2 preimage bytes (not a signed transaction or an approval artifact), with an empty access list, explicit chain equality, nonzero chain and gas limit, priority fee no greater than maximum fee, exact UInt256 amounts, and a 64 KiB calldata limit. An absent destination denotes creation; an explicit zero address is distinct. Calldata is borrowed only for the call; the output is mutable owning bytes. No network observation, digest, signer, submission, fee estimation, intrinsic-gas validation or L2 fee cap is supplied. The initial increment was delivered at f87f830 following hosted baseline and formatter qualification; production qualification remains separate. See [ADR-0021](adr/0021-offline-transaction-preparation.md).

Signing digest increment: `deriveSigningDigest(expectedChainId, fields, provider)` reuses canonical preparation and invokes the explicitly selected KeccakProvider only after validation. Returns owning `SigningDigest` or `DigestError` preserving the original transaction/crypto error. No default provider, signer, approval or network operation. Scripted and experimental EthashKeccak vectors passed locally; hosted baseline and formatter passed at dfe896c. See [ADR-0022](adr/0022-transaction-signing-digest.md).

Snapshot increment (delivered at 87bb14f): `PreparedTransaction::capture` binds the validated chain, intended signer, canonical preimage and digest into private immutable shared storage. Accessors return values or an independent owning byte copy. Copy/rvalue construction preserves both handles; assignment/default construction are disabled. This is not simulation, approval or a proof of signer identity. See [ADR-0023](adr/0023-immutable-transaction-snapshot.md).

Approval increment (delivered at 3cc7a74): `SimulationEvidence::record` accepts caller-attested success for the exact prepared capture and observed block; `ApprovedTransaction::approve` requires explicit approval and the same observed chain, height and block hash. `checkCurrent` rejects changed observations. Copies preserve capture identity; independent captures do not, even with identical bytes/digests. No actual RPC simulation, independent canonicality/freshness proof, replay prevention, or signer invocation. See [ADR-0024](adr/0024-simulation-evidence-and-approval.md).

Signer boundary (delivered at 454b2cb): `VerifiedSignature::request` accepts an `ApprovedTransaction`, caller-observed block, explicit external `Signer`, Keccak and recovery providers. Checks block and recomputes digest before invoking signer once, validates recovered expected address, retains approval and canonical signature. No default signer, key custody, retry, signed wire or submission. Caller must supply fresh authenticated evidence and handle unknown signer outcomes/replay. See [ADR-0025](adr/0025-external-signer-boundary.md).

Signed envelope increment (delivered at f84445b): `SignedTransaction::assemble` uses a previously verified signature and explicitly trusted Keccak provider, preserves canonical unsigned RLP fields, appends canonical parity/r/s, and returns immutable wire, nonce, original verification and distinct `TransactionHash`. The original preimage digest is rechecked; no signer reinvocation or network. Wire access returns an independent owning copy. Not submission authorization. See [ADR-0026](adr/0026-signed-transaction-envelope.md).

Submission tracker (delivered at 24a0aa2): `SubmissionTracker` binds one signed transaction to an explicit, single local attempt and observed delivery/receipt states. `begin` requires a distinct submission decision and matching current block. `recordDelivery` distinguishes not sent, unknown and matching acknowledgement; wrong hash remains unknown. `observeReceipt` validates chain/hash, `observeReorg` clears inclusion on same-height changed block identity and requires a fresh matching observation. No network, automatic retry, durable journal or finality proof. See [ADR-0027](adr/0027-submission-reconciliation.md).

Optional RPC simulation (delivered at f68beb5): `onchain.evm.transaction.rpc` / `OnchainBaseSdk::TransactionRpc`, opt-in RPC profile. `SimulationSession::create` captures the immutable preimage projection, intended sender, block observation and operation controls. Caller-driven `advance` submits `eth_chainId`, then only on an exact match submits `eth_call` with type-2 fields, EIP-1898 block hash and requireCanonical. Returns owning call output and capture-bound evidence, not approval or proof of full transaction validity. Same-thread serialized Client/transport, shared absolute deadline, no retry or fallback. See [ADR-0028](adr/0028-rpc-simulation-session.md). An isolated [installed Base Sepolia simulation smoke](../tests/consumer/base-sepolia-simulation/README.md) exercises the public read-only identity-precompile call with real Keccak and HTTPS; delivered at 007c7bd after two successful local observations. Live execution is opt-in, not a production approval.

RPC submission increment (delivered at 0654644): `SubmissionSession` exclusively borrows the caller's `RpcClient` and `SubmissionTracker`; reserves one attempt, verifies `eth_chainId`, rechecks caller-attested block and explicit decision before one write dispatch, and records a matching acknowledgement or conservative delivery classification. Only definitely-not-sent evidence yields NotSent; remote/protocol/ambiguous errors yield Unknown after dispatch. The caller must persist identity before advance and serialize access; no automatic retry, signer invocation, nonce change, or durable recovery. See [ADR-0029](adr/0029-rpc-submission-session.md).

RPC reconciliation observations (delivered at b285fdc): `ReconciliationSession` reads the original signed transaction hash receipt and sender account nonce through `RpcClient`. It validates chain, receipt identity/status, reported receipt block and caller-selected nonce block against provider observations; the nonce request is pinned using EIP-1898 requireCanonical. Returns passive owning observations, including an optional receipt, not proof of non-delivery, finality or permission to resend. The codec's `projectStrings` reuses bounded duplicate-aware parsing for up to 16 distinct required string fields. `projectFields` and `projectRows` extend the same projection contract to exact JSON string/boolean values in one object or an ordered array of objects, respectively. Each required field must exist with the declared type; unknown fields are fully validated, duplicate keys are rejected and empty arrays still validate the schema. No coercion, partial row results or inferred defaults. See [ADR-0030](adr/0030-rpc-reconciliation-observations.md).

Reconciliation application (delivered at 4db80fc): `applyReconciliation` checks the observation's hash, sender, transaction nonce and chain against the tracker, applies optional receipt and explicit replacement block together through `SubmissionTracker::reconcile`, and returns the local state and numerical nonce relation. Failed transitions leave the tracker unchanged; absence of a receipt or a changed nonce does not clear inclusion or enable resend. The caller authenticates observations and serializes access. See [ADR-0031](adr/0031-atomic-reconciliation-application.md).

Recovery record (delivered at e76924f): `RecoveryRecord::capture` projects a signed transaction to its passive chain/sender/nonce/hash identity. `encode` and `decode` use a fixed 129-byte versioned wire record and caller-selected Keccak checksum; malformed size/header/version, zero chain and checksum mismatch are typed failures. No private keys, signed wire, approval or recovered dispatch authority. Storage authentication, durable write/reservation and restart query integration are separate. See [ADR-0032](adr/0032-recovery-record-format.md).

Journal-gated submission (delivered at 55a1b7b): `AttemptJournal` is an explicitly supplied durable reservation contract keyed by chain/sender/nonce. `JournaledSubmissionSession` reserves once before delegating to the existing submission session and never dispatches if reservation fails, throws or has unknown commit. No implicit release. The caller must supply a storage implementation that actually provides cross-process atomicity and durability. The existing manual SubmissionSession retains its explicit caller-persistence contract. See [ADR-0033](adr/0033-journal-reservation-boundary.md).

Restart observations (delivered at ad3142f): `RecoveryObservationSession` accepts a decoded `RecoveryRecord` and caller-selected nonce block; it retains only passive identity and shares the existing chain/receipt/block/nonce validation engine. No signed wire, signer, approval, tracker construction or write RPC is required or returned. The caller authenticates storage and observations; a missing receipt or changed nonce does not authorize a resend. See [ADR-0034](adr/0034-restart-observations.md).

Native journal: configure `-DONCHAIN_ENABLE_JOURNAL=ON`, import `onchain.evm.transaction.journal` and request `OnchainBaseSdk::Journal`. `FileJournal::open` takes a pre-existing trusted private directory and explicit Keccak provider. Linux and macOS share the POSIX backend; macOS is an APFS-only qualification candidate, not a verified release target. `reserve(UserOperationRecord)` stores passive identity; `reserve(SignedUserOperationRecord)` durably stores the exact caller-validated signed JSON snapshot in the same exclusive chain/EntryPoint/sender/nonce reservation slot. The signed form contains replayable signature bytes and must be kept in the private directory. `load` recovers identity from either format; `loadSigned` recovers the exact bounded snapshot. Both formats use versioned checksummed records; corrupt or incomplete records block reuse. The journal treats signed JSON as opaque bytes and does not recompute its hash; caller validates the snapshot before reservation and revalidates hash/domain after recovery. No automatic creation, release, dispatch or retry. Linux compatibility retains the original `LinuxJournal` class, component and option. Windows adds a local fixed NTFS candidate using native protected owner-only ACLs, exclusive creation and write-through plus explicit flush. All other platforms fail explicitly for this backend; applications may implement `signing::AttemptJournal`. No macOS or Windows release qualification is implied. See [ADR-0035](adr/0035-linux-attempt-journal.md), [native journal migration](adr/0038-native-attempt-journal.md) and [Windows candidate](adr/0039-windows-journal-candidate.md).

ABI exports encode/decode for ordered flat tuples of uint256, address, bool, bytes32 and dynamic bytes. Import both onchain.core and onchain.encoding.abi when naming core types. Value is an owning std::variant; decode takes the explicit ordered Type schema. Complete ABI parameter data excludes the function selector. Canonical head/tail offsets must be contiguous and in declaration order; the decoder rejects gaps, overlap, nonzero padding, invalid boolean/address words, trailing bytes and out-of-range lengths. Limits are 1 MiB total encoding and 4,096 parameters. Standard-library headers for variant/vector/array operations belong in the importer. The existing encode/decode API remains unchanged. The additive encodeScalars/decodeScalars API takes an explicit ScalarType schema: unsigned and signed widths 8–256 bits in steps of 8, fixed bytes widths 1–32, and width zero for address, bool, dynamic bytes and string. ScalarValue is an owning variant. SignedWord contains a fully sign-extended 32-byte two's-complement value, not a native signed integer. Values outside the declared width and noncanonical padding are rejected, never truncated. Strings must be valid UTF-8, including embedded NUL; malformed byte sequences are rejected. Existing total size and parameter limits apply before dynamic payload copies. The isValidScalarType utility validates scalar schemas without inspecting a value. makeFixedPointType(kind, bits, decimals) constructs fixed/ufixed schemas for bit widths 8–256 in multiples of eight and decimal scales 1–80. The existing ScalarType layout is retained; for fixed-point kinds width encodes byte width in its high byte and decimal scale in its low byte. Values are already-scaled exact integers: SignedWord for fixed, UInt256 for ufixed. For example -12.34 at scale 2 uses -1234, fully sign-extended; no floating-point conversion or rounding occurs. Function with width zero uses exactly 24 bytes (20-byte address followed by four-byte selector) and canonical right padding.

The aggregate module supplies separate encode/decode functions taking an owning Schema tree and a Node value tree. Import onchain.encoding.abi and onchain.encoding.abi.aggregate; import onchain.core when naming core types. The root must be a tuple; Kind::Scalar selects a validated ScalarType, Kind::Tuple contains ordered child schemas, and Kind::FixedArray/Kind::DynamicArray each contain exactly one element schema. Fixed arrays have a positive count; dynamic arrays and tuples require count zero. Node holds either an owning ScalarValue or a vector of child Nodes. Empty tuples and dynamic arrays are supported; zero-length fixed arrays are rejected because Solidity does not compile them. Offsets are relative to each enclosing tuple; dynamic array element offsets start after the array length word. The decoder validates strict canonical offsets, recursive scalar constraints and complete consumption. Limits are 32 schema/value levels, 4,096 schema nodes and 4,096 expanded value nodes including the root, and 1 MiB complete encoding. Allocation failures may propagate; input trees must remain valid and unchanged during a synchronous call. Packed encoding remains unimplemented. The installed developer utility `share/OnchainBaseSdk/tools/abi_codegen.py` reads Solidity ABI JSON arrays or artifact objects containing an `abi` array and emits a C++26 module interface/implementation pair for passive calldata preparation and typed ABI result decoding. It computes canonical tuple signatures and four-byte selectors with Ethereum Keccak-256 (not NIST SHA3-256), supports address, bool, signed/unsigned integers, fixed/dynamic bytes, string, function values, tuples and nested fixed/dynamic arrays, and rejects malformed JSON, duplicate keys/signatures, selector collisions, excessive nesting/size/counts and payable functions. Generated calls preflight expanded value-node and aggregate dynamic-byte budgets before copying into owning ABI nodes, then use the existing bounded ABI aggregate codec and Contract binder; fixed array lengths and complete encoded resource limits are checked at call preparation. For every function, the generator emits `decodeResult_<function>` with strict canonical ABI output decoding: zero outputs require an empty response, one output returns its typed value directly, and multiple outputs use a generated `Result_<function>` struct. Scalar, tuple, nested fixed/dynamic array, bytes and string outputs reuse the aggregate decoder and its size/node limits. Event/error/constructor bindings, payable value transfer, RPC, signing and submission are not generated. It is a Python 3.10+ build-time tool and adds no SDK runtime dependency; the installed CMake package exposes its path as `OnchainBaseSdk_ABI_CODEGEN_EXECUTABLE` for custom commands. Example: `python3 share/OnchainBaseSdk/tools/abi_codegen.py --input Token.json --module-name onchain.generated.token --output-dir generated --stem token`. Selector derivation for the existing crypto API remains available only through an explicitly supplied Keccak provider. Fixed-point and function representations reuse scalar validation inside aggregate schemas.

Protocol reference: https://docs.soliditylang.org/en/latest/abi-spec.html

Crypto exports validated compact Signature (64-byte r||s plus normalized parity 0/1, nonzero r/s below secp256k1 order, low-S only), PublicKey (65-byte uncompressed SEC1 wire shape, not proof of curve membership), and explicit KeccakProvider and RecoveryProvider contracts. deriveFunctionSelector hashes caller-canonical ABI signature text (non-space printable ASCII, at most 4,096 bytes); it does not parse ABI signatures. verifyRecoveredKey compares the recovered public key against the expected key with recovery parity honored. recoverAddress derives the final 20 bytes of the Keccak digest of recovered x||y coordinates, excluding SEC1 prefix. All provider failures propagate as typed errors. Consumers must supply trusted concrete providers; no default, fake or SHA3 fallback is shipped. Experimental secp256k1 and Keccak adapters are documented below. Provider-independent tests use scripted test doubles, not cryptographic verification. No private keys are accepted or held by this module.

### Experimental secp256k1 component

Build with ONCHAIN_ENABLE_EXPERIMENTAL_SECP256K1=ON and ONCHAIN_SECP_PREFIX pointing to an explicit libsecp256k1 0.8.0 installation. This is a test-qualified candidate, not production-approved. Source tag signature verification and external security review remain pending. The default SDK build and ordinary find_package do not load it.

```cmake
# Set OnchainBaseSdk_SECP256K1_PREFIX to the explicit provider installation.
find_package(OnchainBaseSdk 0.1.0 EXACT CONFIG REQUIRED COMPONENTS Secp256k1)
target_link_libraries(MyApp PRIVATE OnchainBaseSdk::Secp256k1Recovery)
```

Import onchain.core, onchain.crypto and onchain.crypto.secp256k1 for named types; Secp256k1Recovery implements RecoveryProvider in onchain::crypto. It uses the provider's static verification context, performs one-time library self-test, parses compact signatures, recovers and verifies the key, and serializes uncompressed SEC1 bytes. The provider self-test may abort on an internal platform/library failure. No signing, custody or key generation. Instances are stateless; simultaneous calls use the read-only context. A different digest can recover a different valid key; always compare against the trusted expected identity. No implicit trust or cryptographic proof of source provenance follows from a successful recovery.

### Experimental Keccak component

Build with ONCHAIN_ENABLE_EXPERIMENTAL_KECCAK=ON and ONCHAIN_KECCAK_PREFIX pointing to an explicit ethash 1.1.0 installation containing ethash::keccak. Only the standalone hash library is required; proof-of-work components are not linked. Source provenance/security qualification is pending. This adapter is a candidate, not a replacement for OpenSSL's future TLS role.

```cmake
# Set OnchainBaseSdk_KECCAK_PREFIX to the explicit provider installation.
find_package(OnchainBaseSdk 0.1.0 EXACT CONFIG REQUIRED COMPONENTS Keccak)
target_link_libraries(MyApp PRIVATE OnchainBaseSdk::Keccak)
```

Import onchain.core, onchain.crypto and onchain.crypto.keccak. EthashKeccak implements KeccakProvider in onchain::crypto; it accepts binary spans up to maximumKeccakInputSize (1 MiB), returns a 32-byte Ethereum Keccak-256 digest, and has no mutable state. Empty input is valid. Larger inputs return SizeLimit. No SHA3 fallback. Both components may be requested together with COMPONENTS Secp256k1 Keccak; supply both explicit prefixes. The installed integration fixture verifies end-to-end EVM address recovery and transfer(address,uint256) selector using real adapters. Ordinary consumers do not import either provider.

### Transport contract (P02 initial increment)

Import onchain.transport and link OnchainBaseSdk::Transport. Request::create validates and owns a complete message, absolute steady_clock deadline, stop_token and positive reply size limit. The initial per-message upper bound is 4 MiB, default reply limit 1 MiB; these are resource policies, not wire limits or performance SLOs. A Request payload view is tied to its owning lvalue; rvalue access is deleted. Explicit now enables deterministic tests. Cancellation takes precedence over deadline expiry. acceptReply validates a complete reply before copying; adapters must additionally bound receive buffers during I/O and enforce controls throughout an operation.

Transport::submit takes Request and a move-only nonthrowing Completion by value. Acceptance means exactly one terminal completion, potentially inline; immediate failure means no send and no completion. Accepted operations must retain owned request/callback state until completion. Adapters document scheduling, queue capacity, concurrency and shutdown, and cannot block awaiting I/O in submit. No automatic retry/redirect. Failure contains a typed Error and Delivery evidence (Unknown by default, NotSent, ReplyReceived); a received reply is not proof of remote execution. Cancellation/timeout after possible sending must not be classified NotSent without evidence. Caller owns the adapter and the lifetime of any externally referenced callback state. No secret logging.

The transport contract also supports the experimental HTTPS adapter described below; the deterministic deferred fixture remains test-only.

### Experimental JSON-RPC codec

Build with ONCHAIN_ENABLE_EXPERIMENTAL_RPC=ON and ONCHAIN_BOOST_JSON_PREFIX pointing to an explicitly installed exact Boost 1.83.0 distribution (initial host candidate, not production-approved). Import onchain.rpc.codec; link OnchainBaseSdk::RpcCodec. Installed consumers request COMPONENTS RpcCodec and set OnchainBaseSdk_BOOST_JSON_PREFIX. Ordinary imports never resolve Boost.JSON.

encodeRequest(RequestId{uint64_t}, method, params = "[]") creates one JSON-RPC 2.0 envelope. The ID is encoded as a decimal JSON string, not a JSON number. The caller assigns IDs and must not reuse them across outstanding exchanges. Method names use a restricted 1–128 ASCII letters/digits/underscore/dot profile, excluding rpc. prefix. Params must be a complete object or array. decodeResponse(expectedId, payload) validates the version, exact decoded string ID and exclusive result/error fields. A valid remote error is a Reply alternative (RemoteError with signed 64-bit integer code, decoded message and optional owned JSON data); local parsing, correlation, resource and envelope failures are typed Error values. A JSON null result or null error.data is distinct from absent data. Unknown fields are validated then ignored. Result/data may normalize whitespace and string escapes; number token spelling is preserved, never converted through double. Requests preserve validated parameter bytes. encodeRequest/decodeResponse remain the single-request API, without batch, notification dispatch or network I/O. The additive decodeInbound(payload) classifier parses one complete message into Response{RequestId, Reply} or SubscriptionNotification{subscription, Success result}. It rejects mixed response/notification envelopes, noncanonical decimal uint64 response IDs, unknown notification methods and malformed eth_subscription params. Subscription IDs are opaque decoded nonempty visible ASCII strings of at most 256 bytes; preserve exact case and leading zeros. Unknown nonconflicting fields are validated and ignored. Existing size/depth/node/duplicate checks and exact result numeric tokens apply. The returned response ID still requires outstanding-request correlation, and a notification still requires a registered subscription match. See ADR-0018 and the bounded SessionRouter below.

Initial limits apply to the complete message: 1 MiB, 32 nested object/array levels, 4096 value nodes (including root and envelope fields), 1024 members per container, 256 decoded key bytes, 256 KiB decoded string bytes, 128 number token bytes. Provider-specific numeric exponent restrictions may be stricter. Reject duplicate decoded keys at any depth (including escaped-equivalent names), invalid UTF-8, incomplete/trailing JSON, nonstandard comments/trailing commas, incorrect ID type/value, ambiguous envelope and non-integer/out-of-range error code. All inputs are borrowed only synchronously, outputs owned. Allocation failure may throw. These are structural resource limits, not a hard allocator quota. No external provider types in the interface. See ADR-0012 and https://www.jsonrpc.org/specification.

### Experimental asynchronous RPC client

Request COMPONENTS RpcClient and set OnchainBaseSdk_BOOST_JSON_PREFIX in the installed package; link OnchainBaseSdk::RpcClient and import onchain.rpc.client, onchain.rpc.codec and onchain.transport for the named public types. The RPC profile provides both codec and client. Client borrows a caller-owned Transport and is noncopyable/nonmovable. Each client owns a monotonic uint64_t ID sequence starting at one by default, with zero denoting exhaustion; consumed IDs are not reused after rejection or encoding failure. Callers must serialize submit/destruction and avoid collisions across clients sharing a multiplexed transport.

Client::submit(method, params, options, completion) returns the assigned ID on transport acceptance (not remote success) or a typed failure with NotSent. Completion may be inline. The callback captures ID, controls and the owning move-only completion, not Client, so accepted operations may complete after Client destruction provided the transport and any externally captured state remain valid. Transport is responsible for exactly-once completion and active cancellation/deadline enforcement. Client checks controls before submission and before/after synchronous response decoding; it cannot preempt parsing or I/O. Preserve transport failure delivery evidence verbatim, including Unknown; malformed/mismatched/late complete replies have ReplyReceived. A correlated RemoteError remains an RPC outcome, not a local failure. No implicit retries. Allocation exceptions may propagate before acceptance; reply decoding allocation failure or unexpected exceptions become typed completion failures. Tests use a scripted transport only.

### Experimental caller-polled HTTPS adapter

Enable ONCHAIN_ENABLE_EXPERIMENTAL_HTTPS with explicit ONCHAIN_HTTPS_BOOST_PREFIX and ONCHAIN_HTTPS_OPENSSL_PREFIX pointing to exact installed Boost 1.83.0 and OpenSSL 3.5 or newer (minimum at build, package import and runtime initialization). Installed consumers request COMPONENTS Https with OnchainBaseSdk_HTTPS_BOOST_PREFIX and OnchainBaseSdk_HTTPS_OPENSSL_PREFIX; link OnchainBaseSdk::Https and import onchain.transport and onchain.transport.https. These candidates are not production-approved. No ordinary import resolves the network providers.

HttpsEndpoint owns a numeric IPv4/IPv6 routing address (required by create), DNS hostname for SNI and certificate verification, origin-form target (up to 2048 visible ASCII bytes, no fragment/backslash or absolute URI), port (default 443), and optional caller-approved CA file. Empty CA file uses system trust paths. Factory validates endpoint and configures minimum TLS 1.2 and mandatory peer/hostname verification. No insecure verification switch, implicit proxy, redirects, application retry or connection pooling. A new TCP/TLS connection is used per POST, with Host and application/json headers and identity encoding requested.

The separate createResolved factory requires an empty routing address and explicitly opts in to asynchronous system hostname resolution. It retains no more than 16 returned entries, deduplicates them and tries TCP candidates in resolver order only before TLS/application write. There is no alternate route after a TLS failure and no POST retry. The configured hostname remains the TLS/HTTP identity. Resolution failure is IoFailure/NotSent; an oversized result is SizeLimit/NotSent. The SDK route budget does not cap native resolver allocations. A provider lookup may use a worker and may not be interruptible at the OS level. Cancellation/expiry delivers the terminal callback on poll without awaiting a cancelled native lookup; late results are ignored, and idle remains false and submit is refused until the resolver handler drains. Destruction may wait for native resolver shutdown. See ADR-0015.

HttpsTransport::submit accepts one bounded exchange or rejects with no send/callback; no I/O is initiated until caller calls poll(). The owner serializes submit/poll/cancel/destruction on one thread and pumps regularly. The stop token, absolute deadline and explicit cancel are observed by polling; cancellation does not progress without pumping. No SDK-owned I/O worker. Accepted operation owns all buffers through terminal completion; callback may submit another operation if idle, but must not recursively poll or destroy the adapter. Drain before destruction; defensive destruction cancels, drains native socket operations and may invoke the callback. Keep captured state valid. Native provider fatal resource/internal failure handling is not fully qualified.

Cap response headers at 16 KiB, receive staging buffer at 64 KiB, body at per-request replyLimit; use Beast HTTP framing, reject EOF-delimited replies and non-identity content encoding, no decompression. Complete 2xx nonempty framed reply returns owning bytes; complete 429 maps to RateLimited, other non-2xx to RemoteRejected. Partial/oversized/incomplete reply retains Unknown delivery; connect/handshake failures before write are NotSent. Starting a write conservatively changes delivery to Unknown; a complete response has ReplyReceived. Close the one-shot connection after completion rather than reuse it. No retry or implication of remote execution.

Local tests use actual loopback TCP/TLS with an ephemeral test-only certificate/key and HTTP fixtures. When both experimental RPC and HTTPS options are enabled, RpcClient can compose directly with HttpsTransport; the combined rpc_https test profile exercises the complete request/response path. Installed consumers may request COMPONENTS RpcClient Https together with all three explicit provider prefixes. The caller still drives HttpsTransport::poll() and retains both transport and externally captured callback state. The loopback test chain ID is simulated. Separately, the installed consumer in tests/consumer/base-sepolia has successfully used createResolved, RpcClient, Address and UInt256 to query https://sepolia.base.org: eth_chainId must match 84532 before eth_getBalance for the fixed zero address at latest. This is endpoint-reported identity/balance, not an independently verified chain proof or a pinned block snapshot. Explicit opt-in live test only, two requests, no retry, no credentials, no transaction. Offline consumer checks quantity rejection and prevents balance lookup on chain mismatch. System name resolution succeeded; DNS wire queries, IPv6 and native resolver resource bounds are not independently qualified. Public Base endpoints are HTTP(S)-only, so WSS remains loopback-qualified. See P02_EXIT_REVIEW.md. No signing, wallet custody or payments yet.

### Experimental one-shot WSS transport

Enable ONCHAIN_ENABLE_EXPERIMENTAL_WSS with the same explicit ONCHAIN_HTTPS_BOOST_PREFIX and ONCHAIN_HTTPS_OPENSSL_PREFIX used for network candidates. Request COMPONENTS Wss in the installed package with OnchainBaseSdk_HTTPS_BOOST_PREFIX and OnchainBaseSdk_HTTPS_OPENSSL_PREFIX; link OnchainBaseSdk::Wss and import onchain.transport and onchain.transport.websocket. The component is independent of HTTPS and RPC.

WssTransport::create accepts WssEndpoint (explicit numeric address, DNS hostname, origin-form target, port default 443, optional CA file). It requires TLS 1.2 or later, peer and hostname verification, SNI and system or explicit trust configuration. No DNS lookup, proxy, redirect, retry, reconnect or TLS bypass. Each accepted exchange is TCP connect, TLS handshake, WebSocket upgrade, one UTF-8 text write and one complete text read. Reject invalid outbound UTF-8 with the appended transport::Error::InvalidPayload before acceptance. No compression. The reply budget is enforced incrementally with a one-byte sentinel; absolute provider message cap is maximumPayloadSize + 1. A provider-level protocol/teardown error may remain InvalidReply rather than SizeLimit. Upgrade response parsing uses the Boost 1.83 provider defaults (8 KiB headers and 8 MiB response body), not the application reply limit.

One in-flight exchange, caller-polled and serialized on one thread; no network I/O until poll. Cancellation/deadline progress requires polling. Before starting the text write, failures are NotSent; afterwards Unknown until a complete message is observed. A binary complete response is InvalidReply/ReplyReceived. The first complete text message is returned, not proof of RPC correlation or remote execution; use only where that first message is expected to be the reply. The underlying socket closes on terminal completion. No graceful close guarantee, persistent session, subscription, notification routing or concurrent outstanding requests. Keep callback captures valid; no recursive poll or destruction from callbacks. Drain before destruction; defensive destruction cancels/drains and may call completion. See ADR-0016. RpcClient can compose with WssTransport when both opt-in components are enabled; the rpc_wss integration profile tests correlated replies and rejection of unrelated/notification frames over actual loopback TLS/WS. An installed consumer can request COMPONENTS RpcClient Wss with the explicit JSON and network provider prefixes. A one-shot exchange terminates on an unsolicited message, rather than routing it as a subscription event. Loopback TLS/WebSocket fixture is not a live service or production qualification. The separate persistent transport and routing slices implement parts of ADR-0017; concurrent session I/O and automatic dispatch remain proposed.

### Experimental sequential persistent WSS session

The existing optional Wss component also exposes WssSession, SessionState, SessionStatus and SessionCompletion. WssSession::create(WssEndpoint) validates the numeric route and mandatory TLS configuration before I/O. Connect, send, receive and close each accept Options with an absolute monotonic deadline, stop token and a valid replyLimit; only receive uses the limit. Connect/send/close use a status callback (expected<void, Failure>); receive uses the owning transport::Result callback. Immediate rejection produces Error and no callback; accepted operations complete exactly once through poll. Use one serialized caller thread, no recursive poll or destruction from callbacks, no automatic worker or reconnect. Only one accepted operation total; send and receive are independent but must be sequential.

State begins Idle, transitions Connecting -> Open -> Closing -> Closed. Successful send/receive retain Open; clean peer close observed by provider produces PeerClosed and Closed; other accepted-operation failures/expiry/abort terminate the connection as Failed. Terminal objects cannot reopen. Send copies and validates a nonempty bounded UTF-8 message; local write completion is not remote delivery proof. Receive accepts one complete text message, including empty text, with replyLimit plus one sentinel and absolute provider cap. Binary, oversized and incomplete messages terminate the connection. Connect/pre-write failure is NotSent; send after initiation is Unknown; receive complete frame evidence is ReplyReceived and not RPC correlation. Close uses normal WebSocket close with provider TLS teardown, bounded by the caller-polled operation deadline; abnormal shutdown can still be abrupt.

No automatic idle reads, ping scheduler, unsolicited callback, transport-owned subscription registry, concurrent writes/reads or replay. Applications must explicitly receive and route messages (using SessionRouter or their own correlation state), and pump frequently. Callback can submit the next operation after previous storage is cleared, if state permits. Drain before destruction; defensive destructor aborts/drains and may invoke callback; exceptional provider resource failures and destructor latency not independently qualified. See ADR-0019.

### Experimental bounded session routing

SessionRouter in onchain.rpc.codec owns one logical connection's routing state, not its transport. begin(method, params) returns an owning PendingRequest with a reserved nonzero monotonically increasing ID and encoded wire text, or RoutingFailure (codec Error or RoutingError). Only one pending response; max uint64 is used once, then exhausted. Validation failure before reservation consumes no ID. Send the returned wire explicitly through WssSession. On transport failure or abandonment invalidate the router and close/abort the session; never replay a request with uncertain delivery.

Register decoded opaque subscription IDs explicitly only after checking the successful subscribe response; remove after confirmed unsubscribe. Up to 64 registered IDs, each at most 256 visible nonspace ASCII bytes, exact spelling. Registration/removal are local operations, not remote calls. route(payload) returns the owning Inbound variant from a complete message: a matching response clears the pending request, and a registered notification leaves it unchanged. An unknown subscription, unexpected response, malformed envelope or processing resource failure permanently invalidates the router; caller must abort the associated session. No queued event storage, automatic subscribe/unsubscribe, deadline scheduler, callback dispatch, idle reads or reconnect. Handle returned events before receiving another message. Serialize calls and never reuse a router for another logical connection. Loopback composition exercises interleaved notifications; live Base subscriptions remain unverified. See ADR-0020.

P06 notification queue (delivered at 05097fa): `onchain.rpc.codec::NotificationQueue` owns copies of already-routed subscription notifications, with FIFO order, duplicate preservation, 64-item and 1 MiB logical payload budgets. Admission failure closes ingress permanently and retains a typed sticky failure; existing messages may be drained but do not establish continuity. The caller aborts/reconciles before starting another queue. `close` is graceful and never clears a prior failure. No new dependency or automatic subscription/replay. See [ADR-0036](adr/0036-bounded-notification-queue.md).

`onchain.rpc.codec::SubscriptionSession` composes a dedicated connection's `SessionRouter` and `NotificationQueue`. `subscribe` reserves `eth_subscribe` with caller-supplied JSON array parameters; `receive` correlates and validates the opaque string acknowledgement, admits only registered notifications, and preserves FIFO order. `unsubscribe` reserves `eth_unsubscribe` using the exact escaped ID and closes only on a correlated Boolean true. Notifications arriving while unsubscribe is pending remain drainable. Queue failure, malformed or unexpected messages, remote rejection and explicit `abandon` fail closed. The caller serializes I/O and aborts the connection on failure, then reconciles the missing interval before using a new session. No automatic reconnect or exactly-once processing. The local TLS/WebSocket composition tests exercise successful unsubscribe and cancellation while awaiting acknowledgement. See [ADR-0044](adr/0044-subscription-lifecycle.md).

P06 block continuity (hosted six-environment qualification at 02640c5): import `onchain.evm.events`, link `OnchainBaseSdk::Events`. `BlockPosition` and `LogPosition` preserve chain and fork identity; `BlockHeader` carries parent hash. `BlockCursor::start` requires an explicit nonzero-chain anchor; `observe` accepts exact retained duplicates or the next parent-linked block, with a 64-header history. Faults freeze advancement; caller must authenticate a retained common ancestor, undo dependent effects and explicitly `rewind` before resuming. No network, durable checkpoint or proof of canonicality. See [ADR-0037](adr/0037-block-continuity-cursor.md).

`BlockLogCursor` adds complete filtered block-log identity batches to the same continuity contract. Start with an attested header and ordered log positions, then call `observe` with each complete batch (including empty blocks). Exact retained replay returns `Duplicate`; changed identities, wrong block, non-increasing block-wide indexes, or more than 1024 logs fail closed. The cursor retains up to 64 blocks, owns input identities, and is move-only. `rewind` discards later batches only after the caller establishes the common ancestor and rolls back effects. The caller owns the fixed filter, payload integrity and atomic application checkpoint; the cursor does not authenticate payloads, execute effects or provide durable exactly-once processing. See [ADR-0041](adr/0041-bounded-block-log-replay.md).

On interrupted delivery, call `BlockLogCursor::interrupt` to freeze advancement. `planRecovery(canonicalTipHeight, descendingHeaders)` checks a caller-attested descending parent-linked path beginning at the lesser of the canonical and retained tip heights. It returns the highest matching retained header and the number of blocks to roll back without changing the cursor; an incomplete path is distinct from exhausted history. The caller must separately validate retained log identities and effects, roll back external effects and invoke `rewind` before advancing. Notifications from a new subscription are hints only, not complete batches or proof of canonicality. See [ADR-0045](adr/0045-interrupted-replay-recovery.md). The [installed Events/WSS fixture](../tests/consumer/events-wss/README.md) exercises actual loopback TLS connection replacement after peer TCP loss, a fresh subscription ID, block-hash-pinned read orchestration and explicit recovery/replay, including a changed-header rejection and stale subscription ID. This is caller-driven composition against controlled responses, not automatic reconnect or live EVM qualification. A separate [read-only Base Sepolia Events fixture](../tests/consumer/base-sepolia-events/README.md) verifies actual provider-attested consecutive finalized block identities and complete unfiltered log results, checkpoint round-trip, explicit recovery and duplicate replay. It is opt-in for live access and does not prove independent finality or live reorg behavior.

`checkpoint()` copies the complete retained history of a healthy `BlockLogCursor` as owning `CheckpointBlock` values; `restore(chain, blocks)` validates the explicit chain, contiguous header order and complete ordered log identity batches through the existing cursor rules. Restoration always freezes progress until the caller establishes the common ancestor and verifies application effects. This is a typed in-memory interchange contract, not a wire format, authenticated record, durable store or atomic application transaction. See [ADR-0046](adr/0046-event-checkpoint-snapshot.md).

`encodeCheckpoint(chain, stream, blocks)` and `decodeCheckpoint(chain, stream, bytes)` define an exact portable version-one identity encoding, bound to the explicitly selected chain and caller-managed stable stream/filter identifier. The maximum is 2,626,246 bytes; decode rejects unknown versions, wrong chain/stream, truncation, trailing bytes, excess counts and invalid continuity/log order. This format does not authenticate or checksum stored data; the trusted adapter owns integrity, effect semantics and durable atomic storage. See [ADR-0048](adr/0048-event-checkpoint-encoding.md).

`ReplayCommitter` owns a cursor corresponding to the authenticated committed state and borrows a dedicated `CheckpointStore`. It stages the next batch or attested recovery, then calls the store with full expected and replacement checkpoint snapshots. The store must atomically compare the expected state, commit application effects and checkpoint in one durable transaction, and report `Committed`, `NotCommitted`, `Conflict` or `Unknown`. The coordinator advances only on confirmed commit; exact duplicates invoke no store write, definite noncommit leaves the previous state, and conflict/unknown require authoritative reload and a new coordinator. The adapter owns filter identity, effect mapping, isolation and durability; no irreversible side effects outside the transaction. No built-in durable adapter or exactly-once claim. See [ADR-0047](adr/0047-atomic-event-replay.md). An isolated [installed SQLite fixture](../tests/consumer/events-sqlite/README.md) demonstrates one application-owned synthetic effect mapping and atomic checkpoint transaction, including abrupt process termination and recovery. SQLite is not a dependency of the SDK; this fixture is not a production adapter.

Optional `OnchainBaseSdk::EventsRpc` (`import onchain.evm.events.rpc;`) converts correlated RPC results to typed observations using the same strict codec. `decodeHeader` validates the mined header identity, `decodeLog` retains the genuine JSON `removed` flag, and `decodeBlockLogs` validates a complete ordered non-removed batch against the caller-attested block. The codec's resource budgets still apply. No network dispatch, automatic cursor mutation, payload authentication or proof of canonicality. See [ADR-0042](adr/0042-typed-event-rpc-observations.md).

`BlockReadSession` in the same optional module composes `RpcClient` and the decoders into four explicit read-only calls: `eth_chainId`, `eth_getBlockByHash` (hash and false), `eth_getLogs` (blockHash, unfiltered), and `eth_getBlockByNumber` (observed height and false). It returns one owning `BlockBatch` only if the final header still matches. A single cancellation token and absolute deadline cover every exchange; no retry, partial result, implicit cursor update or finality guarantee. The caller serializes and drains transport operations, authenticates the provider and applies application effects. See [ADR-0043](adr/0043-block-rpc-read-session.md).

## Contract and ERC-20 preparation

Import `onchain.evm.contract` and link `OnchainBaseSdk::Contract`. `Target` binds caller-selected chain ID and address; `bindCall` prefixes a four-byte selector to previously encoded ABI parameters, rejecting a zero chain, non-word-aligned input and parameters beyond the 1 MiB ABI limit. Returned `Call` owns calldata; this does not authenticate deployed code or the ABI schema. Transaction and transport limits remain independent.

Import `onchain.evm.contract.erc20` and link `OnchainBaseSdk::Erc20`. Prepare `totalSupply`, `balanceOf`, `allowance`, `transfer`, `approve`, `transferFrom`, and optional `name`, `symbol`, `decimals` queries, all with an explicit target. Amounts are exact `core::UInt256` base units. `decodeAmount`, `decodeSuccess`, `decodeDecimals` and `decodeText` enforce canonical ABI results; false is not success and empty/nonstandard results are not silently accepted. No default decimals, balance checks, approval-race mitigation, signing or dispatch. Callers verify target identity and approve any subsequent transaction separately. See [ADR-0052](adr/0052-passive-contract-calls-and-erc20.md).

## ERC-721 and ERC-1155 call preparation (P04 second slice)

Import `onchain.evm.contract.erc721` and link `OnchainBaseSdk::Erc721` for `balanceOf`, `ownerOf`, `getApproved`, `isApprovedForAll`, `transferFrom`, both `safeTransferFrom` overloads, `approve`, `setApprovalForAll`, optional `name`, `symbol`, `tokenURI`, and ERC-165 `supportsInterface`. Decoders expose canonical uint256, address, bool and UTF-8 ABI string values.

Import `onchain.evm.contract.erc1155` and link `OnchainBaseSdk::Erc1155` for `balanceOf`, `balanceOfBatch`, `isApprovedForAll`, `setApprovalForAll`, `safeTransferFrom`, `safeBatchTransferFrom`, optional `uri`, and ERC-165 `supportsInterface`. Dynamic arrays and bytes use the existing canonical ABI aggregate codec. Batch IDs/amounts and owner/ID arrays must have equal lengths; each batch is capped at 1,024 elements. `decodeAmounts` enforces the same cap. Array order and duplicate IDs are preserved.

All token IDs and amounts are exact `core::UInt256` values. Dynamic bytes are copied into owning ABI values after an early size check, then the aggregate/scalar encoder enforces the final 1 MiB encoded tuple limit. These APIs do not check token ownership or approval, perform RPC, simulate, sign or submit. A decoded false is not success; metadata strings are returned as data without URI resolution or fallback. See [ADR-0053](adr/0053-erc721-erc1155-preparation.md).

P05 initial increment: `onchain.base.fees` (`OnchainBaseSdk::BaseFees`) exports `Inputs`, `Breakdown`, `Error` and `compose`. The inputs explicitly supply gas units, price per gas (wei), L1 data fee (wei) and operator fee (wei). Outputs preserve the component fees and checked exact total, excluding transferred value. Execution multiplication and total addition overflow have distinct typed errors. No online fee observation, fork inference, guaranteed cap or implicit approval. See [ADR-0058](adr/0058-base-fee-composition.md).

P05 GasPriceOracle: `onchain.base.gas_price_oracle` (`OnchainBaseSdk::BaseOracle`) prepares `getL1Fee`, `getL1FeeUpperBound` and `getOperatorFee` for explicit Base Mainnet/Sepolia chain and caller-selected method-availability profile (`Bedrock`, `Fjord`, `Isthmus`). `decodeFee` requires exactly one canonical uint256 return word in wei. Unsigned wire bytes are caller-validated, nonempty and bounded at 128 KiB. Profiles do not assert exact active fork or network state; no implicit fallback, fee formula, I/O or authorization. See [ADR-0059](adr/0059-base-gas-price-oracle.md).

P05 block-pinned oracle RPC: optional `onchain.base.gas_price_oracle.rpc` (`OnchainBaseSdk::BaseOracleRpc`) exports a caller-driven `ReadSession`, typed `L1Fee`, `L1UpperBound`, `OperatorFee` queries and `Observation`. Creation owns the exact call, with explicit chain, capability profile and block number/hash. Three correlated read-only RPCs check the chain, call by EIP-1898 hash with requireCanonical, and recheck the block identity by number before publishing the fee. Shared deadline/cancellation; no retry, fallback, signing or submission. Provider evidence is not independent finality proof. See [ADR-0060](adr/0060-base-oracle-rpc-observation.md).

P05 passive finality: `onchain.base.finality` (`OnchainBaseSdk::BaseFinality`) reuses `BlockPosition`, exports `Heads`, `Status`, `Error` and `classify`. Accept coherent caller-attested unsafe/safe/finalized heads and a candidate on Base Mainnet/Sepolia. An exact head or explicit same-view canonical identity at the candidate height establishes membership; absent evidence yields Unknown, mismatching identity yields Noncanonical. Reject inconsistent chain, order and hashes. Heights alone are insufficient. No independent ancestry or L1 finality proof, withdrawal settlement, Flashblocks or time heuristic. See [ADR-0061](adr/0061-base-finality-classification.md).

P05 finality RPC: `onchain.base.finality.rpc` (`OnchainBaseSdk::BaseFinalityRpc`) exposes a caller-driven `ReadSession` for one explicit candidate identity. It reads chain ID, finalized/safe/latest heads, optional historical canonical header, and rechecks captured headers by number before producing an owning `Observation`. At most nine correlated read-only requests; rejects inconsistent head order, adjacent parent links, changed head/candidate and malformed replies. No retries or fallback. Sequential provider evidence is not an atomic snapshot or independent consensus proof. See [ADR-0062](adr/0062-base-finality-rpc.md).

P05 ERC-8021 compact suffixes: `onchain.base.attribution` (`OnchainBaseSdk::BaseAttribution`) exports `Attribution`, `Registry`, `Decoded`, `encode` and `decode`. Schema 0 uses the implicit canonical registry; schema 1 uses explicit registry address and minimal big-endian chain ID (draft PR 1209 cross-chain profile). Encoding returns suffix only, decoding returns owning attribution and original-data boundary, no marker returns absence. Nonempty printable ASCII, delimiter and 255-byte budget, nonzero 256-bit chain ID limits; unknown schemas including CBOR are rejected. No registry verification or automatic transaction mutation. See [ADR-0063](adr/0063-erc8021-attribution.md).

P05 structured attribution: `StructuredAttribution`, `encodeStructured` and `decodeStructured` in BaseAttribution implement ERC-8021 draft schema 2 (application, wallet, services, custom registry identities, owning CBOR metadata). Explicit compact API remains unchanged. Payload <=65535 bytes, <=4096 parsed nodes, metadata depth <=16; definite-length minimal integer/length encoding, UTF-8 strings, byte strings, arrays, text-keyed maps, boolean/null and signed/unsigned CBOR integers. Duplicate keys, unsupported fields/types, tags, floats and indefinite lengths fail closed. Raw metadata is validated and preserved, not canonicalized. See [ADR-0064](adr/0064-erc8021-structured-attribution.md).

P05 explicit attribution transaction preparation: `onchain.base.attribution.transaction` (`OnchainBaseSdk::BaseAttributionTransaction`) exports `prepare`, `Value`, `TrailingDataPolicy` and owning `Prepared` with attributed calldata and unsigned type-2 preimage. Supports the bounded three-schema profile on Base Mainnet/Sepolia only, with explicit target trailing-data attestation; rejects creation, existing marker, wrong chain and combined calldata overflow. No implicit gas adjustment, signing or dispatch. See [ADR-0065](adr/0065-attribution-transaction-integration.md).

P05 Base receipt fee projection: `onchain.base.receipt.rpc` (`OnchainBaseSdk::BaseReceiptRpc`) exposes `decodeFees` and owning `FeeObservation` for a correlated type-2 `eth_getTransactionReceipt` response on a caller-attested Base chain. Requires matching transaction hash and explicit gasUsed, effectiveGasPrice and l1Fee; null is absence, malformed/missing fields fail closed. No implicit operator fee, total charge, transport, or finality claim. See [ADR-0066](adr/0066-base-receipt-fee-observation.md).

P05 versioned operator fee: `onchain.base.fees` adds `OperatorFormula`, `OperatorInputs` and `operatorFee`. Explicit Isthmus floor(gas * scalar / 1000000) + constant or Jovian gas * scalar * 100 + constant, with uint64 gas/constant and uint32 scalar. Portable exact UInt256 arithmetic, no active-fork inference, deposit/refund accounting or charged-fee proof. Existing compose unchanged. See [ADR-0067](adr/0067-versioned-operator-fee.md).

P05 explicit receipt operator parameters: `decodeFeesWithOperatorParameters` returns an owning `ExtendedFeeObservation` containing the unchanged type-2 fee observation and an optional `OperatorParameters` pair (uint32 scalar, uint64 constant). Both fields absent means unobserved, both present zero is distinct explicit evidence, and partial/malformed/overflowing values fail. `onchain::rpc::codec::projectOptionalStrings` reuses strict bounded object parsing without coercing present null to absence. No active-fork or charged-fee inference. See [ADR-0068](adr/0068-receipt-operator-parameters.md).

## x402 V2 passive requirements (P07)

Import `onchain.payment.x402` and link `OnchainBaseSdk::X402`. `RequirementFields` is a borrowed projection of one selected option and resource, not a complete JSON/HTTP decoder. `validate(fields, policy)` checks the version, exact scheme, canonical Base CAIP-2 network, positive raw-unit amount against an explicit ceiling, nonzero exact asset and recipient identities, positive timeout against a caller ceiling, independent resource and domain identity, and the EIP-3009 authorization transfer method/flow. Absent method/flow resolve to the protocol defaults; explicit empty or unsupported alternatives fail. Text has SDK-local bounded ASCII restrictions. `Requirement` owns its output strings; it remains mutable passive data and does not convey authorization or proof of deployed token capabilities. The caller supplies trusted policy independently of the response. No URL interpretation, JSON type/duplicate checking, unknown-field/extension handling, EIP-712 digest, signature, network request or settlement. See [ADR-0074](adr/0074-x402-exact-requirements.md).

### Bounded PaymentRequired JSON (experimental provider profile)

With the existing explicit experimental RPC build profile and Boost.JSON prefix, installed consumers can request COMPONENTS X402Json (or Json for the structural parser). Import `onchain.payment.x402.json` and `onchain.payment.x402`, link `OnchainBaseSdk::X402Json`. Import `onchain.encoding.json` if naming the structural error type. `decode(input, policy)` returns an owning passive Requirement or a variant preserving the JSON, wire-schema or X402 policy failure. The input is complete decoded JSON, not a base64 or HTTP header. Local bounds: 16 KiB, depth 8, 128 nodes; precisely one accepts option; no unknown fields or nonempty extensions. Optional resource description/mimeType and error text are type checked and discarded. Other discovery metadata is unsupported. Exact unsigned integer token types are required for version/timeout and strings for atomic amounts. This narrower profile is not general x402 conformance. Json's shared parse preserves numeric spelling, rejects duplicate decoded keys and enforces the existing parser bounds, with optional smaller depth/node budgets. See ADR-0075.

### Base64 and passive x402 HTTP projection

Import `onchain.encoding.base64` and link `OnchainBaseSdk::Base64` for owning RFC 4648 standard Base64 encode/decode of binary-safe strings. Strict canonical padding and zero unused bits; no whitespace or URL-safe alphabet. Decoded byte budget is at most 1 MiB, caller may reduce it. Optional `onchain.payment.x402.http` / `OnchainBaseSdk::X402Http` uses the existing explicit JSON provider profile. `decodeRequired(status, headers, policy)` requires status 402 and exactly one case-insensitive PAYMENT-REQUIRED field; caller supplies an independently parsed response preserving duplicate field occurrences. Boundary space/tab is trimmed; no comma-combined values or embedded whitespace. Limits are 128 fields, 32 KiB aggregate field name/value bytes, and 16 KiB decoded JSON. Returns owning passive Requirement or layered failure. No raw HTTP parser, origin authentication, request submission, retry, signing or settlement; existing JSON-RPC message transport is unchanged. See ADR-0076.

### Provider-neutral HTTP exchange

Import `onchain.transport.http` and `onchain.transport`, link `OnchainBaseSdk::Http`. The default component has no network provider dependency. `http::Request::create` owns a GET/POST request with an origin-form target (maximum 2048 bytes), caller header fields and binary-safe body. GET has no body; request headers have unique case-insensitive names and exclude adapter-controlled routing/framing/encoding fields. Header profile: ASCII token names, ASCII visible values plus space/tab, at most 128 fields and 32 KiB aggregate name/value bytes. Reuse Transport Options and Failure, including cancellation precedence and absolute deadline. `http::acceptReply` accepts a complete independently framed final response (status 200–599), preserves header occurrences, and permits empty bodies; 204/205/304 cannot have content. Non-2xx responses, including 402/429, remain inspectable results. Invalid/late complete replies carry ReplyReceived evidence. Adapter owns origin authentication, framing, bounded receive buffers and initial headers distinct from trailers; no redirect, retry, proxy, upgrade or payment. `http::Transport::submit` uses the existing ownership and exactly-one-terminal-callback convention, separately from RPC message Transport. The default Http component remains provider-neutral. The optional Https component provides a concrete adapter described below; see ADR-0077.

The additive `onchain::payment::x402::http::decodeRequired(response, policy)` overload consumes a const reference to an owning `onchain::transport::http::Response`. Import both modules; X402Http links the default Http component transitively. Every initial field occurrence is projected in order into bounded temporary views; the existing decoder applies exactly the same rules. The body is ignored, and the returned Requirement owns all data. A Response is not proof of authenticated origin, payment authorization or settlement. Caller must establish origin and independent policy. See ADR-0078.

### Caller-polled HTTPS HTTP adapter (experimental)

Request the existing `Https` component with its explicit Boost and OpenSSL prefixes. Import `onchain.transport.https`, `onchain.transport.http` and `onchain.transport`. `HttpsHttpTransport::create(HttpsOrigin)` selects a numeric route and authenticated DNS hostname; `createResolved` explicitly opts into system DNS. Each owning HTTP request supplies its own origin-form target, method, body and allowed fields. The shared engine uses TLS 1.2 or later, peer and hostname verification, no redirect, retry, proxy or connection reuse, one accepted exchange and the same serialized caller-poll/lifetime contract as HttpsTransport. The new adapter returns 402/429/other final statuses as Http Response values, with a 32 KiB provider header budget and the Http body/field limits. Retains separate parsed fields and same-name order; provider may group duplicate names, not preserve interleaving across different names. Explicit Content-Length, bodyless framing or a single HTTP/1.1 chunked transfer coding; body is dechunked and initial fields are observations, not a reserializable wire message. No other transfer codings, trailers, upgrade, interim response, EOF-delimited body or non-identity content encoding. See ADR-0138. RPC adapter retains its prior status/error and framing contract, including chunked body support. No new provider dependency; local TLS fixtures are not production qualification or payment authorization. See ADR-0079.

### Unsigned EIP-3009 preparation

Import `onchain.payment.x402.authorization`, link `OnchainBaseSdk::X402Authorization`. `PreparedAuthorization::capture` revalidates a passive Requirement using the existing x402 validator and independently supplied Policy. Explicit payer must equal the nonzero expected payer; nonce must be nonzero (local restriction). Caller-observed Unix seconds must lie strictly between validAfter and validBefore. Remaining lifetime cannot exceed the validated requirement timeout and backdate cannot exceed a separate positive caller bound. Subtractions occur only after ordering checks. The snapshot owns its strings and returns copies. No approval, signature, cryptographic digest, randomness, nonce uniqueness, chain evidence or payment. Recheck current policy/time and chain evidence before any later use. See ADR-0081.

### Passive authorization digest

Import `onchain.payment.x402.digest` and link `OnchainBaseSdk::X402Digest`. `digest::derive(prepared, provider)` borrows an immutable PreparedAuthorization and explicitly selected synchronous Ethereum KeccakProvider. Returns domain separator, TransferWithAuthorization struct hash and EIP-712 digest, or the original crypto error. Fixed-size canonical 32-byte words and 66-byte final preimage; no generic typed-data parser or alternate domain schema. The resource URL and local policy are not included in the EIP-3009 signed message; any later approval must independently bind those values to the exact capture. Derivation does not recheck current time, policy, nonce freshness, deployed token domain or signer ownership. No signature, key custody, signing callback, network or payment. See ADR-0082.

### Explicit local authorization review and approval

Import `onchain.payment.x402.approval`; link `OnchainBaseSdk::X402Approval`. `Review::capture` revalidates the prepared snapshot and independent policy, checks the caller-attested block/asset/payer/nonce/domain observation and its freshness, derives the digest, and compares the observed domain separator. The immutable review retains the exact snapshot (including resource), digest, observation and limits. `ApprovedAuthorization::approve` requires explicit `Decision::Approve` on that review; `checkCurrent` requires the identical observation and policy limits, revalidates all requirement and time constraints and rejects caller time earlier than review or approval. Any changed observation or policy requires a fresh review. Time is caller supplied; no stateful tracking of successive checks. No independent chain observation, UI authentication, signer, signature, replay protection or payment. See ADR-0083.

### Passive typed-data signature verification

Import `onchain.payment.x402.verification`; link `OnchainBaseSdk::X402Verification`. `VerifiedAuthorization::verify` takes an existing approved review, independent current observation and policy, canonical caller-supplied `crypto::Signature`, and trusted synchronous Keccak and recovery providers. It checks current approval before invoking either provider, rederives and compares all three EIP-712 hashes, then compares the recovered EVM address with the exact approved payer. Returns an owning copy of the approved review and signature or a layered typed failure. Copies are not replay protection or fresh approval. No EIP-1271, signing, key management, network, wire payment or settlement. Caller remains responsible for evidence, clock, provider and account-type verification. See ADR-0085.

### Passive x402 settlement report

The existing optional `onchain.payment.x402.json` module and `OnchainBaseSdk::X402Json` component export `decodeSettlement(input, SettlementPolicy)`. The independent expected Base chain, payer and amount are required. The bounded V2 schema accepts a boolean success, exact CAIP-2 network and a transaction string (nonzero hash or empty when neither success nor pending); optional payer and canonical decimal amount must match when present. Unknown fields, duplicate keys and nonempty extensions are rejected. The local profile rejects error fields on success and bounds nonempty error reason/message to 128/1024 bytes with no ASCII control bytes. `SettlementReport` owns the optional claims and distinguishes ReportedSuccess, ReportedFailure and Pending. Absent optional fields remain absent; neither a report nor a matching hash establishes on-chain settlement, finality, resource delivery or retry safety. Error text remains untrusted. See ADR-0087.

### Passive PAYMENT-RESPONSE projection

`onchain.payment.x402.http` / `OnchainBaseSdk::X402Http` exports `decodeResponse(status, headers, SettlementPolicy)` and an overload accepting the owning `transport::http::Response`. The unique case-insensitive PAYMENT-RESPONSE header is required; only outer SP/HTAB is trimmed. Duplicate occurrences, excessive field count or aggregate bytes, invalid canonical Base64 and invalid settlement JSON are rejected. The original PAYMENT-REQUIRED decoder shares the same selection and projection primitives without changing its 402 restriction or existing error values. The returned owning `SettlementResponse` preserves the final HTTP status (200–599) independently of the remote settlement report; conflicting HTTP and settlement claims remain untrusted and are not erased or interpreted as retry authority. The response body is ignored. Caller owns origin authentication, request correlation and independent chain reconciliation. No signing, payment, request submission or automatic retry. See ADR-0088.

### Passive PaymentPayload matching

`X402Json::validatePayload` (namespace `onchain::payment::x402::json`) compares a complete bounded V2 payload with independent `PayloadExpectation`. Supply exact reviewed requirement values in the Policy's amount and timeout fields, expected payer, nonce, Unix-second bounds and independently verified signature text. Resource is mandatory in this local profile. Reuse the PaymentRequired option decoder; require exact amount/timeout rather than merely a ceiling, exact authorization identities and canonical decimal times and amount. Compare the 65-byte wire signature's nonzero r/s and 27/28 recovery byte; mixed-case hex digits are accepted. This structural comparison does not establish scalar range, low-S, cryptographic validity, current approval or freshness. Caller must independently bind the expectation to verified review and recheck current policy and evidence. No output payload, signature generation, request construction or submission. See ADR-0089.

### Typed passive payload matching

Request optional `X402Payload`, import `onchain.payment.x402.payload` and link `OnchainBaseSdk::X402Payload`. `payload::validate(input, verified, current, policy)` rechecks the immutable verified record's approval with caller-authenticated current observation and policy, then compares the supplied JSON against the exact captured requirement, authorization and canonical signature. No caller-supplied replacement signature or amount ceiling is used as the comparison value. The temporary wire comparison stays private. Returns void on match or the original approval/payload failure; all views are borrowed synchronously and allocation may throw. No signer, payload output, replay protection, I/O or settlement. See ADR-0090.

### Typed passive settlement reconciliation

Request optional `X402Settlement`, import `onchain.payment.x402.settlement` and link `OnchainBaseSdk::X402Settlement`. `reconcile(verified, report, receipt, heads, canonicalAtHeight)` compares a historical verified intent to independent caller-attested receipt evidence. The borrowed event span is bounded to 128 entries; every supplied event must match receipt identity and strictly increasing log index. A successful receipt must fall within the original exclusive authorization window and after the reviewed block. Matching requires exactly one selected-token Transfer and AuthorizationUsed; additional events of either type from the selected token are rejected as ambiguous. Return reported status, observed evidence status and existing Base finality classification separately. Matched is not finality, a consensus proof or delivery/retry authority. The result owns chain ID, optional reported transaction hash and optional observed block identity, including for noncanonical blocks. Retain the verified intent with the result for application correlation. See ADR-0093 for the pre-release aggregate layout change. Current approval freshness is deliberately not required for historical reconciliation. Caller authenticates token semantics, receipt completeness, decoded events, time and coherent head view. No raw RPC/log decoder or network access. See ADR-0092.

### Passive settlement receipt decoding

`settlement::decodeReceipt(receiptJson, blockJson, chainId, expectedTransaction, token)` accepts already correlated result JSON, not RPC envelopes. A null receipt yields absence; otherwise the block result must match its hash and height and supply a canonical timestamp. The shared JSON budgets apply; at most 128 receipt logs are accepted. Validate log identity, order, optional removal flag, topics and hex data, then decode exact selected-token Transfer and AuthorizationUsed ABI words. Other event types are ignored after structural validation. Returned ReceiptObservation owns its events; its const lvalue `view()` borrows storage for reconciliation and is invalidated by mutation, move or destruction. Caller authenticates RPC correlation, chain, token and completeness. No acquisition, inclusion proof, submission or finality inference. See ADR-0094.

### Restricted passive SIWE validation

`OnchainBaseSdk::Siwe`, import `onchain.identity.siwe`. `siwe::validate(input, policy)` checks the restricted version-1 message against the independent expected account, Base chain, lowercase domain, same-origin simple HTTPS URI, nonce and trusted `std::chrono::sys_seconds` clock. Required expiration, UTC seconds or exactly three fractional digits (`.sssZ`, 1970–9999, no leap seconds), and exact wire lifetime up to 24 hours; 4096-byte message cap. The unchanged whole-second Message/store contract rounds the issue time up and expiration down; the effective interval must remain nonempty and contain the trusted clock instant. Not-before in the extended profile uses the same grammar, exact ordering and an upward whole-second boundary. No time-window expansion or rewriting of signed bytes. The narrow profile rejects statement, not-before, request ID, resources, ports, query and fragment. The returned passive Message owns original input bytes; no normalization, signature/ERC-55 checksum validation, replay consumption, origin authentication, session or I/O. Caller owns the policy and backing text during validation. See ADR-0099.

`siwe::ExtendedPolicy` and `validateExtended` add explicitly expected optional statement, not-before, request ID and ordered HTTPS resource URIs while retaining the mandatory expiration and independent base policy. Unexpected, malformed, missing or reordered fields fail closed. The original full message is preserved for ERC-191. Use `VerifiedMessage::verifyExtended`, `challenge::consumeExtended`, `account::checkExtended` and `account::checkAndConsumeExtended` for the extended flow; each current-policy boundary revalidates the complete message. Resources are inert references, never retrieved. The legacy API remains restricted. See ADR-0155.

### SIWE EOA verification

Request `SiweVerification`, import `onchain.identity.siwe.verification` and link `OnchainBaseSdk::SiweVerification`. `verification::VerifiedMessage::verify(input, policy, signature, keccak, recovery)` validates raw message and current independently supplied policy, checks canonical ERC-55 address spelling, derives the ERC-191 version 0x45 digest of the exact original bytes and matches the recovered address. `message()` returns an independent owned copy; `digest()` returns the digest. No concrete crypto provider is loaded by the default component. The result is not proof of EOA account type, challenge freshness beyond supplied policy, atomic nonce consumption or session establishment. The relying party authenticates origin and account eligibility, providers and clock and independently enforces one-time nonce use. See ADR-0100.

### SIWE atomic challenge boundary

Request `SiweChallenge`, import `onchain.identity.siwe.challenge` and link `OnchainBaseSdk::SiweChallenge`. `challenge::consume(verified, current, scope, store)` revalidates the original bytes under the current independently authenticated policy, requires nonzero relying-party and session identifiers, then makes exactly one synchronous `Store::compareAndConsume` call. The store owns authoritative commit-time validation, exact issued-record matching, durable atomic consumption and nonce uniqueness per relying party across sessions and restarts. Request views are borrowed only for the call. Success denotes confirmed consumption, not session issuance. Unknown or indeterminate outcomes fail closed without automatic retry. Allocation may fail before dispatch; the store translates its own failures into typed outcomes. No production storage adapter or session implementation is supplied. See ADR-0102.

### SIWE current-head account observation

Request `SiweAccount`, import `onchain.identity.siwe.account` and link `OnchainBaseSdk::SiweAccount`. `account::check(verified, current, observation, heads, maximumAge)` revalidates the message, requires a correlated empty-code result (exact DATA value `0x`) at the independently attested current unsafe head and uses BaseFinality to check coherent block identity. Require block time within the current message window and the positive maximum age (at most 24 hours). Return a passive owning snapshot; any missing or nonempty code fails closed. The caller authenticates chain, clock, account, block and RPC result correlation. Empty code is not proof of account type or future state; no RPC, nonce consumption or session issuance is implicit. See ADR-0104.

`account::checkAndConsume` explicitly composes the current account check with one atomic challenge consumption. It returns the checked snapshot only after confirmed consumption and preserves separate evidence and store failures. It does not re-observe account state at commit time or issue a session. See ADR-0153.

With the optional RPC profile, request `SiweAccountRpc`, import `onchain.identity.siwe.account.rpc` and link `OnchainBaseSdk::SiweAccountRpc`. Its caller-driven `account::rpc::ReadSession` takes the independently selected chain, address, client and absolute operation controls. Up to six read-only requests check chain ID, finalized/safe/latest heads, exact empty-code DATA at an EIP-1898 canonical block hash and a repeated latest header and timestamp. The owning `Evidence` supplies `observation()` and `heads` for the existing explicit account check or checked consumption, using the caller's current policy and clock. No automatic store call, retries, session issuance or consensus/account-type proof. Only Base and Base Sepolia are supported. Borrow the client exclusively, serialize callbacks and advance, and drain accepted I/O after destruction. See ADR-0154.

### Basenames local namehash

Request `Basenames`, import `onchain.identity.basenames` and link `OnchainBaseSdk::Basenames`. `basenames::nameHash(name, provider)` derives ENS namehash over canonical lowercase ASCII alphanumeric labels separated by dots; empty input is the root. SDK-local bounds: 255 bytes overall and 63 per label. Reject other characters, empty labels and excess length before provider dispatch. `basenames::reverseNode(account, chainId, provider)` derives chain-specific reverse nodes for Base 8453 or Base Sepolia 84532; unsupported chains fail. Caller selects KeccakProvider; no concrete provider loads by default. Errors propagate using Crypto's typed error vocabulary. This restricted subset does not normalize names, implement full ENSIP-15, perform RPC, verify registration or establish identity. See ADR-0107.

### Native ENSIP-15 normalization

Request `BasenamesEnsip15`, import `onchain.identity.basenames.ensip15`, and construct
`basenames::ensip15::NativeEnsNormalizer`. This project-owned C++26 implementation
uses compiled immutable ENS reference v1.11.1 / Unicode 17.0.0 tables and no
external normalization library, language runtime, or network call. It implements
the existing NameNormalizer contract with the 255-byte input/output and
63-byte output-label policy; root, invalid input and size failures remain
distinct. Pass it explicitly to the existing namehash and resolver UTF-8
contracts. No implicit normalization of signed or hashed bytes.

The distinct `normalizeRawEns` reference-profile operation and
`normalizeCanonical` Unicode NFC/NFD operation accept up to 128 KiB input/output
for conformance; they do not substitute for the bounded resolver profile.
Results own UTF-8, immutable tables are shared safely, and allocation exceptions
may propagate. No registration, display-safety or identity proof. See ADR-0197.

### Basenames native read-only call preparation

Request `BasenamesResolver`, import `onchain.identity.basenames.resolver` and link `OnchainBaseSdk::BasenamesResolver`. `getResolver(target, node)`, `getAddress(target, node)` and `getName(target, node)` prepare passive calls for `resolver(bytes32)`, `addr(bytes32,uint256)` and `name(bytes32)`. The target chain must be Base 8453 or 84532 and its address nonzero; the caller authenticates registry/resolver deployments and node provenance. `basenames::coinType(chainId)` owns the mapping used by both forward-call preparation and reverse-node derivation. Strict ABI decoders distinguish absent records (zero registry resolver or empty dynamic value) from malformed data; address records must contain exactly 20 nonzero-address bytes, name records are bounded to 255 UTF-8 bytes and remain unverified candidates. The component does not dispatch calls, establish a block-correlated observation, prove resolver identity, normalize text, or confirm primary names. No implicit fallback to legacy Ethereum address calls, wildcard resolution or CCIP-read. See ADR-0108.

### Basenames native RPC observation

Opt into the existing experimental RPC profile and request `BasenamesResolverRpc`. Import `onchain.identity.basenames.resolver.rpc`. `ReadSession::create(client, target, node, method, block, options)` validates the method and explicit destination and owns the prepared call. Drive `advance()` on the same serialized execution context as callbacks. Checks eth_chainId, uses EIP-1898 blockHash with requireCanonical for eth_call, and rechecks block number/hash before publishing one typed provider observation (registry, address or name). Empty outer optional means pending; the record's inner optional means absent. Failure is terminal; no fallback, implicit retries, signing or submission. Same absolute deadline and cancellation apply to each request. Caller authenticates provider/deployment, keeps client and transport alive and drains accepted operations even after session destruction. No independent finality, deployment proof, normalization or primary-name confirmation. See ADR-0109.

### Basenames primary-name correlation

`confirmPrimaryName(registry, account, block, reverseRegistry, reverseName, forwardRegistry, forwardAddress, provider)` recomputes both nodes and exact prepared calls, matches the explicitly selected registry, each resolved destination, chain and exact block identity, checks record types and rejects missing records, unsupported names and a different forward address. It returns an owning `PrimaryName` or typed `ConfirmationFailure`. Observations must come from trusted read sessions and the same authenticated provider/deployment; public observation DTOs are not proof objects. The function performs no I/O, accepts only the existing restricted ASCII name profile, and does not establish account ownership, authenticate a session or assert independent canonicality. See ADR-0110.

Explicit restricted ASCII normalization: `basenames::normalizeAsciiName(name)` lowercases only ASCII A-Z and applies the existing alphanumeric label and size validation, returning an owning string or typed Crypto error. Call explicitly before nameHash if appropriate. Existing strict nameHash and primary-name confirmation do not silently normalize. No full ENSIP-15 or deployment qualification is implied; see ADR-0112.

Extended ASCII is explicitly opt-in: `normalizeExtendedAsciiName` and `nameHashExtendedAscii` accept letters, digits, hyphens, dollar signs and leading underscores, with ENSIP-15 ASCII positional restrictions and existing local size limits. The hash function still requires canonical lowercase input. Legacy strict normalization, hashing, reverse-node and primary-name confirmation contracts are unchanged. This is not full Unicode normalization or a registration policy. See ADR-0143.

`NameNormalizer`, `normalizeUtf8Name` and `nameHashNormalizedUtf8` offer an explicit caller-selected ENS normalization boundary. The SDK checks the UTF-8 byte profile and size/label budgets, and hashes only byte-identical normalized input. No default normalizer, full ENSIP-15 conformance or change to resolver correlation is claimed. See ADR-0150.

`confirmPrimaryNameExtendedAscii` opts into the same extended canonical ASCII profile for passive same-block correlation. It retains all four observation, exact target/calldata, chain/block and address matching checks and never silently normalizes the reverse record. The original `confirmPrimaryName` remains strict. Neither operation authenticates an identity or proves registration or deployment provenance. See ADR-0144.

`confirmPrimaryNameNormalizedUtf8` adds the same passive correlation with an explicit `NameNormalizer` and requires byte-identical normalized reverse text. All original observation checks remain mandatory; the caller qualifies the normalizer and Keccak provider. See ADR-0151.

`PrimaryNameSession::create` and `advance` compose the four native reads with one explicit `PrimaryNameProfile` (restricted/extended ASCII or borrowed normalizer), block and absolute deadline. At most twelve requests; same child read and final correlation guarantees, no automatic retry or fallback. The session borrows the client and deterministic providers for its lifetime; drain accepted I/O after destruction. See ADR-0152.

### Base Verify (restricted backend response projection)

Opt into the existing RPC/JSON profile, request `Verify`, link `OnchainBaseSdk::Verify` and import `onchain.identity.verify`. `decodeResponse(status, body, policy)` yields an owning token report or a documented rejection, or a typed failure. Policy supplies independently selected wallet/action. Only strict documented response subset accepted; no token authenticity, authorization, replay consumption, request construction or network dispatch. The service requires backend-only credentials and exact SIWE resource/trait validation, which remain independent gates. See ADR-0113.

Base Verify request policy: `validateRequest(input, RequestPolicy)` checks the existing restricted SIWE prefix and the exact provider/action/trait resource set, retaining the full original signed text. The result is passive; it does not verify the complete signature or consume replay state. Supports documented boolean/integer traits, bounded unreserved ASCII string traits, and the documented X verified_type list operation with distinct known values in exact policy order. The optional caller-owned statement must match exactly. One provider and exact LF resource syntax remain mandatory. The SIWE timestamp profile accepts UTC seconds or exactly three fractional digits with exact wire lifetime and a conservative whole-second effective interval (ADR-0198). Other timestamp forms, percent-encoded or whitespace-containing string values and other list operations remain unsupported pending independent service semantics. Rebuild importers for the trailing RequestPolicy field and review exhaustive Operation switches. See ADR-0114 and ADR-0196.

Verify signature boundary: `VerifiedRequest::verify(input, RequestPolicy, signature, keccak, recovery)` validates the full request and checks ERC-55 spelling and ERC-191 account recovery using caller-selected abstract Crypto providers. The owning result retains exact signed bytes, signature, digest, provider and action; it is not replay consumption, a service token or authorization. The default SIWE profile remains unchanged. See ADR-0115.

Verify replay boundary: `consumeRequest(verified, current, scope, store)` revalidates the original signed message and current full Verify policy, then invokes the existing SIWE challenge store contract exactly once. Success records only a reported confirmed atomic challenge commit; it is not authorization, token consumption or dispatch. The application owns durable store semantics and a shared relying-party nonce namespace. See ADR-0116.

Verify backend projection: `PreparedRequest::prepare(verified, current, scope, store)` builds the credential-free JSON payload and returns it only after confirmed challenge consumption. `body()` borrows the exact JSON; `correlate(status, response)` uses the original wallet/action. The caller authenticates transport and associates responses; the move-only object is not a dispatch permit or a service token. See ADR-0117.

Verify token consumption: `PreparedRequest::consumeToken(status, response, application, store)` correlates a caller-authenticated service reply, then invokes the application-owned `TokenStore` once on a positive token report. Store uniqueness is stable service application ID plus exact token, never wallet/session/action. A confirmed commit is not a reward, authorization, or independent response authentication. See ADR-0118.

### Base Earn (restricted vault discovery)

Request the optional `Earn` component, link `OnchainBaseSdk::Earn` and import `onchain.base.earn`. `decodeCatalog(status, body)` projects one bounded mainnet catalog page into owned vault identity, distinct token metadata, provider/withdrawal mode, optional pause and redemption-lag fields and continuation metadata. Missing values remain unknown; metrics, fees, incentives, pagination traversal and writes are not implemented. See ADR-0120.

Earn detail projection: `decodeVault(status, body, VaultPolicy)` matches independent vault identity, provider, token addresses and decimals. `VaultDetails` retains optional APY windows in signed integer basis points, exact USD TVL text, underlying TVL, share price, total assets and supply, and UTC whole-second timestamps. Missing values remain unknown. No floating-point conversion, fee/incentive projection, freshness or onchain provenance claim. See ADR-0121.

Earn positions and earnings: `decodePosition(status, body, wallet, vault)`, `decodePositions(status, body, wallet, vaults)`, and `decodeEarnings(status, body, policy)` correlate reported identity with independent caller policy. Signed returns retain sign and UInt256 magnitude; missing earnings and incomplete rewards never imply zero. Period tags and supplied custom bounds are matched where reported; no implicit pagination, withdrawal, reward claim or live provenance. See ADR-0122.

`decodePositionObservation` and `decodePositionsObservation` add the exact reported gross-minus-net difference in asset atomic units, retaining missing net as unknown. The page observation also reports independently expected vault IDs absent from that page; a missing row does not imply zero, even when no continuation is reported. No fee schedule, guaranteed proceeds or total portfolio completeness. See ADR-0148.

`PositionReadRequest::position` and `PositionReadRequest::positions` own the same existing route and independent policy, with `PositionReadResult` selecting the enriched single or page observation. Both HTTP bridges support `submit` and `submitDetailed` using the corresponding `PositionCompletion` or `DetailedPositionCompletion`. Existing read results and failure channels remain unchanged. See ADR-0149.

Earn redemption: `decodeRedemption(status, body, RedemptionPolicy)` matches independent Upshift wallet/vault/date and preserves exact gross/net amounts and reported simulation. `decodeVaultObservation(status, body, VaultPolicy)` adds documented incentive flags and reported campaign count without changing VaultDetails. No fee schedule, eligibility, live proof or execution. See ADR-0123.

Earn service errors: `decodeServiceError(status, body)` independently projects the eight documented rejection statuses and owns the reported `errorType`, `errorMessage` and `correlationId`. The restricted profile rejects malformed/duplicate JSON, missing fields, oversized bodies and non-ASCII type/correlation IDs. Message text accepts validated UTF-8 within 2048 decoded bytes, excluding C0/C1 controls, DEL and Unicode line/paragraph separators (ADR-0145). These values are untrusted diagnostic metadata; redact before use. Existing success decoders retain their `UnsupportedStatus` behavior. The new decoder neither authenticates a reply nor schedules retries or authorizes execution. See ADR-0141.

### Tokenized Stocks (restricted reference catalog)

Request the optional `Stocks` component, link `OnchainBaseSdk::Stocks` and import `onchain.base.stocks`. `decodeCatalog(status, body)` projects one caller-associated public catalog response into owned contract identity, optional identifiers, normalized token-unit supply, multiplier, NAV and timestamps, opaque pause codes and continuation metadata. Numbers retain wire spelling; missing values stay unknown. No trading, custody, wallet data, eligibility or onchain proof. See ADR-0124.

Stocks reference endpoints: `decodeProtocolContracts(status, body, chainId)` selects a reported protocol-address tuple by numeric chain ID; `decodeNavFeed(status, body, TokenPolicy)` selects the optional reported feed for a Base mainnet token; `decodeTotalSupply(status, body, TokenPolicy)` preserves the bare normalized supply number lexeme. The supply response does not echo identity; caller owns authenticated association. No onchain or freshness proof. See ADR-0125.

Stocks metadata and cached prospectuses: `decodeMetadata(status, body, MetadataPolicy)` matches independent contract/ticker identity and returns owned optional reference text and stable API links. `decodeProspectuses(status, body)` returns bounded cached ticker/document entries with underlying ISIN, type, approval date and restricted ADGM PDF reference. No redirect, download or document authenticity/eligibility claim. See ADR-0126.

Stocks corporate actions: `decodeCorporateActions(status, body, optionalPolicy)` projects a bounded summary page; `decodeCorporateAction(status, body, ActionPolicy)` matches independent UUID and token identity and returns reported status, exact normalized multiplier lexemes, ordered announcement history and optional execution references. No state transition, chain provenance or balance adjustment. See ADR-0127.

Stocks read request plans: `ReadRequest` owns the fixed-origin GET target and decoder policy for the eight JSON endpoints. `target()` borrows the origin-form path; `nextPage(cursor)` retains original filters and safely encodes an opaque continuation; `correlate(status, body)` selects the typed result. The caller authenticates the origin and associates the actual reply. No automatic I/O or document retrieval. See ADR-0128.

`decodeCatalogSequence` aggregates up to eight already received Stocks catalog pages. It checks exact cursor progression, rejects cycles and repeated contract addresses across pages, and preserves record order and final continuation. Caller supplies authenticated, associated replies for unchanged request filters. No automatic traversal or claim of completeness or snapshot consistency. See ADR-0146.

`decodeCorporateActionSequence` applies the same bounded sequence rules to corporate action UUIDs (not token addresses), retaining a single optional independent token policy across every page. Distinct actions for one token remain valid. It does not establish an authoritative action history or apply economic adjustments. See ADR-0147.

`read_http::StocksSequenceSession::catalog` and `actions`, or the concrete origin-bound `read_https::catalogSequence` and `actionSequence` factories, acquire and aggregate these pages through the existing HTTP adapters with a selected 1–8 page budget. Advance explicitly with the current monotonic clock and drive the adapter separately. The initial filters and absolute deadline are retained; the session validates every page, rejects repeated cursors/identities, and returns the ordered owned sequence and final continuation only at successful completion. No implicit retries, redirects, trading, or completeness claim. See ADR-0156.

Earn read request plans: `ReadRequest` owns fixed-origin GET targets and independent decoder policy for all six documented read endpoints. `target()` borrows the origin-form path and `correlate(status, body)` returns the typed observation. Custom earnings bounds are encoded, and list-position policy is owned. Continuation metadata is retained without inventing undocumented query parameters. No dispatch or financial effect. See ADR-0129.

Earn/Stocks abstract HTTP bridge: request the optional `ReadHttp` component, link `OnchainBaseSdk::ReadHttp` and import `onchain.base.read_http`. The overloaded `submit(adapter, configuredOrigin, plan, options, now, completion)` creates an owning bounded GET, retains the plan through terminal completion, distinguishes start/transport/service/local failures and requires the restricted JSON media type on HTTP 200. The origin declaration is caller-supplied; a conforming adapter authenticates the actual origin and associates the reply. No credentials, retries, redirects, implicit pagination or financial effects. See ADR-0130.

Concrete Earn/Stocks HTTPS entry point: request the optional `ReadHttps` component, link `OnchainBaseSdk::ReadHttps` and import `onchain.base.read_https`. `submit(adapter, plan, options, now, completion)` checks the concrete adapter's configured DNS identity and port 443, then delegates to ReadHttp. No caller-declared origin; trust roots and actual TLS authentication remain adapter responsibilities. The legacy abstract bridge retains its explicit declaration contract. See ADR-0132.

Stocks non-JSON assets: `AssetReadRequest::create(kind, MetadataPolicy)` builds the fixed-origin Icon or Prospectus GET target. `correlate(status, locations)` interprets all caller-associated Location values and returns an owned untrusted reference or documented unavailable outcome. No HTTP dispatch, redirect following or retrieval. See ADR-0133.

The ReadHttp and ReadHttps `submit` overloads also accept a Stocks `AssetReadRequest` and owning `AssetCompletion`. Return typed redirect/unavailable observations, preserve all Location fields, cap ignored bodies at 16 KiB, and never follow a redirect. Concrete origin binding requires api.coinbase.com:443. See ADR-0134.

Earn `decodeCatalogObservation(status, body)` provides an additive enriched discovery page with optional APY/TVL metrics and Upshift incentive status for each row. The legacy Catalog and ReadResult remain unchanged. Campaign details and fee schedules are not inferred. See ADR-0135.

Detailed Earn failures: use `read_http::submitDetailed` or `read_https::submitDetailed` with `DetailedEarnCompletion` or `DetailedCatalogCompletion`. The opt-in failure variant preserves transport failure, status plus decoder failure, owned service diagnostics, status plus invalid-media/decoder-unavailable error, or the existing local bridge error. Non-200 bodies are parsed only with the restricted JSON media type and ADR-0141 bounds. Success decoding, origin checks, completion ownership, and existing submit overloads are unchanged; no retries, redirects or raw error-body retention. See ADR-0142.

Enriched Earn discovery: use `earn::CatalogReadRequest{}` with the ReadHttp or ReadHttps submit overload and `CatalogCompletion`. It returns `CatalogResult` containing the existing CatalogObservation, without changing the legacy ReadResult variant or issuing a second request. See ADR-0136.

Earn unsigned response inspection: `inspectUnsignedBatch(status, body, BatchPolicy)` passively compares the restricted unsigned envelope with independently reviewed ordered call targets/calldata, wallet, provider/action and atomicity. Returns only a summary; nonempty capabilities and unknown fields are rejected. No semantic authorization, signing or submission. See ADR-0137.

Stocks metadata descriptions support bounded JSON-validated UTF-8 and LF, not trusted display markup. The cached prospectus projection permits up to 512 entries subject to existing independent JSON/body limits, coalesces identical projected document references and rejects conflicting same-URL metadata. See ADR-0139.

Verify Onchain: `inspectOnchainResponse(status, body, OnchainInspectionPolicy)` inspects a restricted Base Sepolia success envelope and returns only expiration and remaining lifetime. It is structural inspection, not signature validation, identity correlation, authorization or submission. See ADR-0140.


## ERC-4337 EntryPoint v0.7 operation primitives (E01)

Request `UserOperation`, import `onchain.evm.account.operation`, link
`OnchainBaseSdk::UserOperation`. In `onchain::evm::account::operation`,
`packGasPair(high, low)` packs two UInt256 values into one exact 32-byte word,
rejecting either above 128 bits. `packFactory(factory, data)` owns address
and factory calldata; `packPaymaster(paymaster, verificationGas, postOpGas, data)`
owns the v0.7 52-byte prefix plus opaque bytes. Use an empty span to represent
absence in `UnsignedV07`. `hashV07(operation, entryPoint, chainId, provider)`
computes the chain/EntryPoint-bound v0.7 hash excluding the account signature.
All dynamic input spans are borrowed for the call only; each is limited to
128 KiB. Invalid identity, width, fee order, size and provider failures remain
typed. No wallet signature, account deployment, sponsorship approval,
simulation, RPC dispatch or v0.8/v0.9/EIP-7702 support. EntryPoint and chain
identity and execution-time gas/prefund admissibility are independent caller
and future integration gates. See ADR-0199.


### EntryPoint v0.8 and v0.9 digest profiles (E01/E02)

`PackedOperation` aliases the existing `UnsignedV07` field layout.
`packDelegatedInitCode(data)` creates the canonical 20-byte marker plus
initialization bytes. `hashV08` and `hashV09` require explicit chain,
EntryPoint, optional independently authenticated delegate and Keccak
provider. The delegate must be present exactly when the canonical marker
is present; short marker encodings are rejected. EIP-712 domain ERC4337/1
is bound to chain and EntryPoint. v0.8 commits all paymaster bytes; v0.9
excludes a recognized nonempty signature and its length while committing
the suffix magic, rejecting lengths extending before the paymaster data.
Zero-length suffixes remain committed in full. No authorization, signing,
delegate lookup, deployment proof or sponsorship decision. The existing
v0.7 digest remains unchanged. See ADR-0200.

### ERC-7769 bundler discovery and receipt projection (E01)

Request `Bundler` in the existing optional RPC/JSON profile, import
`onchain.evm.account.bundler`, link `OnchainBaseSdk::Bundler`.
`supportedEntryPointsRequest()` and `receiptRequest(hash)` produce
passive method/params plans for the caller-owned RPC client.
`decodeSupportedEntryPoints` accepts up to 32 unique nonzero addresses.
`decodeReceipt(expected, result)` correlates the operation hash, sender,
EntryPoint, nonce and optional paymaster, returning exact gas quantities,
per-operation success and nested bundle transaction/block identity.
Null means unobserved; failed operation is distinct from successful bundle.
Caller independently authenticates endpoint and chain and correlates
the JSON-RPC reply. No logs/revert-data projection, simulation, submission,
canonical inclusion, finality, fee limit or sponsorship approval.


### Bundler estimation and ERC-7677 sponsorship wire profile (E01/E02)

The optional Bundler component accepts packed fields with an explicit
`Domain` (chain, EntryPoint and v0.7/v0.8/v0.9). `estimateRequest`
produces owned split-field RPC parameters and an explicit stub signature.
The existing 128 KiB packed-data limit applies; signature limit 64 KiB.
Factory and paymaster groups are emitted together or omitted. Canonical
delegation marker is mapped to 0x7702 for v0.8/v0.9 only. No new authorization
tuple, state override, v0.6 compatibility or automatic dispatch.
`decodeEstimate` requires exact quantities and sponsor presence correlation;
reported postOp gas is not authoritative.

`sponsorRequest` emits unsigned ERC-7677 stub/final service parameters
with a bounded JSON context (16 KiB, depth 28, 4000 nodes), explicit sponsor
and chain. A final request requires existing matching sponsor data.
`decodeSponsor` matches the expected address, owns the returned bytes,
requires stub postOp gas, permits omitted final gas limits, rejects
legacy packed results and malformed quantities. `applySponsorResponse`
reconstructs the exact retained request and context, validates the response,
and returns owning `paymasterAndData` bytes. The caller must retain that
vector while binding its span to the operation. Capture the final operation,
review the local budget, simulate and explicitly approve before signing.
`reviewFinalSponsor` rejects changes outside the sponsor data and rechecks
the exact economic ceilings. isFinal is advisory, not permission to sign.
Before constructing an RPC client for a selected sponsorship service, compare
the concrete `HttpsTransport` configuration with independently approved DNS
hostname, port and exact origin-form target using `matchesEndpoint`. Reject a
mismatch before dispatch; hostname comparison is ASCII case-insensitive, target
comparison is byte-exact (including query bytes). This does not expose the
configured target or trust roots, perform I/O, or establish a completed TLS
handshake. The application must independently select trust roots, authenticate
service/chain, retain its sponsor/domain policy and correlate RPC replies.
No service trust, automatic sponsorship or production admission proof is
supplied. See ERC-7769 and ERC-7677, observed 2026-12-14.


### Reference SimpleAccount and explicit operation approval (E01)

Request `SimpleAccount`, import `onchain.evm.contract.simple_account`,
link `OnchainBaseSdk::SimpleAccount`. `execute`, `createAccount` and
`getAddress` prepare passive reference v0.8/v0.9 calls; `decodeAddress`
requires canonical nonzero address. Explicit chain/target/owner or destination
and raw native units; caller authenticates deployment and ABI. Execute
data is bounded so complete calldata fits the 128 KiB operation profile.
No batch execution, universal ABI, actual creation, signing or dispatch.

Bundler `lookupRequest` owns the exact expected signed split-field JSON
and locally computed hash. `decodeLookup` compares all fields including
signature, accepts hex digit case differences, requires all-null or complete
block/transaction identity and distinguishes unobserved from pending.
Strict profile rejects normalization through added/missing fields,
authorization tuples and altered v0.9 paymaster signatures.

`PreparedOperation::capture` binds full unsigned wire JSON, explicit
domain/delegate and locally computed version-specific hash. Copy handles
share immutable capture. `SimulationEvidence::record` requires caller
attestation of success at one block. `ApprovedOperation::approve` binds
explicit approval to that capture and unchanged block. `SignedOperation::request`
checks block, invokes caller-selected account signer once and independent
account-specific verifier once; no automatic EOA assumption. `submission`
returns a passive send plan for the same current block; `decodeSubmission`
requires matching hash. `lookup` recovers the exact signed snapshot.
`directOwnerCodeReadRequest` and `decodeDirectOwnerCodeRead` additionally bind
`eth_getCode` to the same canonical block hash and compare the runtime Keccak
digest with a caller-trusted deployment artifact. `DirectOwnerVerifier` rejects
observations without that code identity and implements the restricted
raw-digest v0.8/v0.9 ECDSA owner profile. This is endpoint-authenticated RPC
evidence, not a state proof; caller still authenticates the endpoint, artifact
and account policy.

`entryPointSimulationRequest` builds a block-hash-pinned `eth_call` to
`EntryPoint.handleOps` containing the exact signed PackedUserOperation and a
zero-sender sentinel. `decodeEntryPointSimulation` accepts only the expected
`FailedOp(1, "AA20 account not deployed")`; failures at index zero or other
reverts are not validation success. The `SimulationEvidence::record` overload
binds that correlated RPC result to the prepared operation hash, domain and
block before `ApprovedOperation::approve`. The caller supplies the signed
simulation snapshot and authenticates/correlates the RPC response. The sentinel
fails during the EntryPoint verification loop, before the execution loop; this
does not execute the target call or establish bundler trace/opcode compliance,
state-proof validity, canonical finality or production admission.

For target execution probing, `EntryPointSimulationArtifact` accepts a
release-matched `EntryPointSimulations` runtime bytecode and its trusted Keccak
hash. `entryPointExecutionSimulationRequest` verifies the version/hash and
uses the third `eth_call` state-override parameter to inject that runtime at the
EntryPoint address, then invokes `simulateHandleOp` with the signed packed
operation and optional target call. `decodeEntryPointExecutionSimulation`
strictly decodes `preOpGas`, `paid`, account/paymaster validation data and the
optional target result. `decodeValidationData` exposes the aggregator address,
`SIG_VALIDATION_FAILED`, aggregator requirement and decoded uint48
`validAfter` / `validUntil` bounds (zero `validUntil` maps to the uint48
maximum). `validationDataWithinRange` applies the pinned EntryPoint
version's actual range semantics to the raw word: v0.7 uses an inclusive
lower timestamp bound, v0.8/v0.9 use an exclusive lower bound, and v0.9
selects a block-number range if both decoded bounds have bit 47 set. The
upper bound is inclusive and an all-zero word is unrestricted. The
four-argument `decodeEntryPointExecutionSimulation` overload requires a
caller-authenticated block identity matching the immutable simulation
snapshot and that block's authenticated timestamp; it checks both account
and paymaster validity words, rejecting out-of-range results. It does not
authenticate the block or validate signatures by itself. The legacy
`ValidationData::withinTimeRange` is only a raw inclusive comparison, not
a version-aware check. The aggregator fields are observations, not
authorization; use the ERC-4337
aggregator pipeline below to validate and aggregate signatures. This requires an RPC
endpoint supporting state overrides. The helper ignores signature errors; validation-data fields remain
raw and must be interpreted by the caller. `targetSuccess` describes only the
optional post-operation target call, not the UserOperation's own execution
success. State changes are discarded by `eth_call`; no trace/opcode rules or
production admission are established. The runtime artifact is caller-supplied,
not downloaded or implicitly trusted.

`decodeEntryPointExecutionTrace` projects a single matching UserOperationEvent
from a correlated Geth-compatible callTracer response with logs. It requires
the expected root caller and EntryPoint, checks the event emitter, hash, sender,
paymaster and nonce, and decodes canonical success and gas fields. It considers
only the root and successful direct EntryPoint self-calls; reverted or unrelated
subtrees are not execution evidence. Duplicate matching events are rejected.
`LookupPlan` retains the local receipt identity. `ExecutionSimulationPlan` also
retains private snapshots of both generated requests and their bound execution
identity; decoders and the aggregator pipeline reject post-construction request,
trace, domain, block or operation mutation with `SnapshotMismatch`. The trace
request is passive; caller authentication and RPC correlation remain mandatory.
This is a bounded provider-reported observation, not an execution proof or
production admission. See ADR-0201.

### ERC-4337 aggregator-signature pipeline (E01)

The optional Bundler module provides a caller-driven aggregation pipeline.
`aggregatorCodeReadRequest` and `decodeAggregatorCodeRead` bind the
aggregator runtime code to a caller-trusted Keccak hash at the same canonical
block used for operation simulation. `aggregatorUserOpSignatureRequest` prepares
the block-pinned `IAggregator.validateUserOpSignature` call for the exact
signed PackedUserOperation. After decoding its alternate signature, the caller
must run `aggregatorReplacementExecutionSimulationRequest` and
`decodeAggregatorReplacementExecutionSimulation`; the latter accepts the
operation only when both account and paymaster `validationData` words are
unchanged. Only these revalidated signature objects can enter
`aggregatorAggregateSignaturesRequest`. Before grouping, the caller must also
check both raw validation words using `validationDataWithinRange` or the
four-argument `decodeEntryPointExecutionSimulation` overload against the
same authenticated block identity and timestamp. `BlockObservation`
intentionally does not invent or fetch a timestamp. The original account signature remains the signed
operation used by `eth_sendUserOperation`; the returned `sigForUserOp` fragment
is substituted only in the `PackedUserOperation` array for `handleAggregatedOps`.

`decodeAggregatorAggregateSignatures` owns the aggregate result.
`aggregatorValidateSignaturesRequest` and `decodeAggregatorValidation`
perform the block-pinned aggregator validation call and produce evidence for
`handleAggregatedOpsCalldata`. The final function returns calldata only;
it does not sign, submit or broadcast a transaction. The SDK caps each
aggregator group at 32 operations and one call at 32 distinct aggregator groups.
The returned validation evidence is a caller-correlated RPC observation, not a
cryptographic proof or a guarantee that the block remains current at submission.

For mixed bundles, `handleMixedAggregatedOpsCalldata` additionally accepts
one group of ordinary operations, supplied as a span of execution simulation
plans and an equally sized span of correlated RPC replies. The SDK rejects
signature-failure or aggregation-required replies, mismatched domains/blocks,
duplicate operation hashes and mutated simulation plans. It preserves the
ordinary signed tuples, appending one zero-address group with an empty
group signature after the address-ordered aggregate groups. Both kinds of
group count toward the 32-group limit, and the ordinary group is limited to
32 operations. The caller must validate time windows and execution ordering.
For caller-controlled aggregator stake policy, `aggregatorStakeReadRequest`
prepares a block-hash-pinned EntryPoint `getDepositInfo(address)` query.
`decodeAggregatorStakeRead` correlates the reconstructed request and
strictly decodes the five-word DepositInfo ABI shared by v0.7/v0.8/v0.9:
deposit (uint256), staked (bool), stake (uint112), unstakeDelaySec (uint32)
and withdrawTime (uint48). `checkAggregatorStake` requires the caller's
approved exact aggregator/domain/block/code identity, positive caller-selected
minimum locked stake and unstake delay, and no pending withdrawal.
This is a read-only stake policy helper; it does not authenticate the RPC.
The separate `checkAggregatorReputation` predicate checks a caller-authenticated
reputation report against an independently selected nonzero authority identity
and exact aggregator/domain/block/code identity. Only `Ok` is accepted;
missing, unknown, throttled, banned and unrecognized states are rejected.
This follows the conservative aggregator reputation requirement of ERC-7766
(https://eips.ethereum.org/EIPS/eip-7766). Reputation remains off-chain:
the review block is a correlation label, not proof of the report's freshness
or authenticity. No reputation query, computation, database, automatic
admission, or state mutation is provided. Full ERC-7562 opcode/storage
compliance, externally authenticated reputation evidence, proxy implementation/
upgrade state and live deployment qualification remain independent gates. Runtime code hash
matching is not a state proof. See ERC-4337, ERC-7769 and
[ADR-0226](adr/0226-erc4337-aggregator-signature-pipeline.md).


### Base standard bridge primitives (E03)

Request `BaseBridge`, import `onchain.base.bridge`, link
`OnchainBaseSdk::BaseBridge`. Supply explicit local and remote
bridge targets in `Route`. Supported chain pairs are Ethereum 1 /
Base 8453 and Ethereum Sepolia 11155111 / Base Sepolia 84532 in
both directions. `bridgeETHTo` returns a passive call with exact
native transaction value; `bridgeERC20To` returns zero native value
and encodes the exact local/remote token pair and raw token units.
Both require nonzero identities, amount and uint32 relay gas, reject
remote bridge recipient and limit extra data to 16 KiB. Caller
authenticates deployments, token mapping, allowances and recipient.
No fee estimate, automatic approval, signing, dispatch or delivery.

`hashWithdrawal` encodes nonce, sender, target, value, gas limit and
borrowed data according to the reference OP protocol, then uses the
explicit Keccak provider; data limited to 128 KiB. No chain binding
or inclusion proof. `sentMessages` and `finalizedWithdrawals` prepare
read calls for caller-authenticated Base message passer and Ethereum
portal; `decodeFlag` requires canonical bool. A true finalization flag
does not imply target execution success. Proof/finalize call lifecycle,
deployment qualification and independent cross-chain evidence remain
open. See ADR-0202.


### Portal2 v1.8 withdrawal proof and finalization (E03)

`PortalRoute` requires explicit matched Base message-passer and Ethereum
portal identities. `hashOutputRootV0` computes the four-word version-zero
output root commitment. `proveWithdrawalV180` constructs the reference
Portal2 v1.8 prove call, checks the withdrawal and root hashes against
caller-supplied expected hashes, and bounds the opaque proof to 256 nonempty
nodes and 128 KiB total node bytes. The existing aggregate ABI encoder
owns nested tuple and bytes-array encoding. `finalizeWithdrawalV180`
prepares the external-proof finalization with the explicit proof submitter;
`checkWithdrawalV180` prepares its read-only readiness check.
The mutating call plans require zero native transaction value.
The caller independently authenticates deployments, dispute-game selection,
expected hashes, actual trie proof and canonical chain evidence, checks
readiness at a current block, and explicitly authorizes execution.
No trie proof generation/verification, automatic finalization, dispatch,
timing estimate or target-execution guarantee. A successful readiness read
is only a portal observation at the selected block.


### Denim sub-second canonical block observations (E04)

Request `BaseDenim` under the existing optional RPC profile, import
`onchain.base.denim`, link `OnchainBaseSdk::BaseDenim`.
`subscribeHeads()`, `latestBlock()` and `blockByHash(hash)` return
passive standard RPC plans. `decodeHeader(chain, result)` accepts Base
mainnet/Sepolia mined headers, preserves exact whole-second timestamps
and optional `timestampMs` as uint64, and rejects contradictory or
malformed millisecond values. No milliseconds inferred from height or
whole seconds. `validateAdjacent(parent, child)` checks exact next
height, parent hash and 200ms progression for two post-Denim observations
with millisecond metadata. Use existing BlockCursor for duplicate,
gap, fork and rewind handling and existing finality modules for
provider-attested head classification. No implicit dispatch, stream
reconnection, consensus proof or finality inference. Flashblocks-specific
RPC streams are retired by Base; E04 tracks their replacement instead.
See ADR-0204.


### Denim timed continuity and mined projections

`TimedCursor::start` requires an authenticated post-Denim anchor with
explicit millisecond metadata. `observe` accepts typed headers or already
correlated notification results. It composes BlockCursor and a fixed
64-slot timestamp history, requires exact adjacent cadence, checks
duplicates against their retained timestamp, and freezes on the first
decode, timing, fork or continuity fault without advancing. `interrupt`
freezes after uncertain delivery. `rewind` requires an externally
authenticated retained ancestor and prior rollback of affected effects.
Neither a transport nor a durable effects transaction is supplied.

`decodeTransaction(block, expectedHash, result)` correlates mined
transaction hash, block hash/height and index; `decodeLog` preserves
removal status; `decodeBlockLogs` reuses ordered non-removed batch
validation. Returned timestamps come only from the supplied header;
the transaction/log projections do not authenticate chain membership.
Historical headers without millisecond metadata remain supported for
projection, not for TimedCursor. No finality promotion, implicit network
read, or automatic recovery.


### Reference DeFi interfaces (E05)

Request `Defi`, import `onchain.evm.contract.defi`, link
`OnchainBaseSdk::Defi`. The `uniswap_v2` profile prepares
`getAmountsOut`, `swapExactTokensForTokens`, `addLiquidity` and
`removeLiquidity` calls. Paths have 2–5 distinct nonzero tokens.
Positive exact input and minima, bounded desired/minimum liquidity
quantities, explicit recipient and strictly future caller-observed
deadline are required for mutations. `decodeAmountsOut` requires
canonical array layout, expected input and exact path length.
The `aave_v3` profile prepares supply, withdraw, variable-rate borrow
and repay, and account-data reads. `decodeAccountData` retains exact
base-unit, basis-point and WAD quantities. Zero and max-uint256
amounts are rejected in this local call profile. All call plans require
zero native value; callers independently verify ABI, deployment, quote,
allowances, balances, economic limits and authorization. No automatic
approval, signing, dispatch or financial decision.

Uniswap V3 and V4 are mandatory E05 deliverables. See ADR-0205 for
scope and reference inputs and the following V3 section for implemented
coverage.


### Uniswap V3 reference profile (E05)

The existing Defi component now exposes `uniswap_v3`. The
`packPath` helper accepts forward token order and fees in millionths;
exact output reverses tokens and fees. `swap` and `swapSingle` prepare
the deadline-bearing reference ISwapRouter ABI, not SwapRouter02 or
Universal Router. Positive explicit input/output limits are required.
Single exact input uses an explicit nonzero uint160 price limit and
may spend less than the cap; single exact output requires zero price
limit to enforce full delivery in the reference router.
`quote` and `decodeQuote` support QuoterV2 multi-hop simulation and
strict hop-count/uint160/uint32 projection. `mint`, `increaseLiquidity`,
`decreaseLiquidity` and `collect` prepare reference NFT position
manager calls, with signed aligned ticks, explicit spacing, two-sided
positive minima and checked uint128 liquidity/collection limits.
All plans require zero native value. Caller independently verifies
deployment, pool, ownership, balances, approvals, current block/time
and economic policy. No position reads, burn, one-sided position
profile, automatic approval, signing, dispatch or live execution.
See ADR-0206 for V3 and the following section for the separate V4 profile.


### Uniswap V4 hookless reference profile (E05)

`uniswap_v4::PoolKey` describes ordered ERC20 currencies, static fee,
tick spacing and zero hook address. `poolId` uses an explicit existing
Keccak provider; the protocol hash does not identify a chain or manager.
`swapExactInput` and `swapExactOutput` prepare the pinned Universal
Router V4 single-pool swap, with explicit amounts, output floor/input
cap, optional X36 minimum hop price (zero disables that additional
check), deadline, bounded SETTLE_ALL and TAKE_ALL to the caller.
`mint`, `increaseLiquidity`, `decreaseLiquidity` and `collectFees`
prepare reference position-manager actions with exact liquidity and
explicit spending/output bounds. Increase closes both currencies to
the caller; fee collection can return zero. Caller authenticates the
position and pool before preparing existing-position calls.
`allowance` and `decodeAllowance` project Permit2 allowance, expiry
and nonce; `approve` prepares a finite nonzero uint160 amount and
future uint48 expiry no more than 24h, with explicit same-chain spender.
Token allowance, actual approval and dispatch are not automatic.
All plans require zero native value; native currencies, dynamic fees,
nonzero hooks, arbitrary action sequences, signed permits and deployment
qualification are outside this profile. See ADR-0207.


### V4 multi-hop and position observations

`uniswap_v4::swapPath` and `quotePath` accept forward-ordered
hookless ERC20 PoolKeys, initial currency and the existing direction enum.
Swaps require 2–4 hops, quotes 1–4. Disconnected or cyclic routes fail.
Exact output preserves pool order but encodes previous currency per hop.
Optional per-hop minimum X36 prices are empty or one per forward hop.
The existing settlement path bounds input and output and pays/takes for
the caller. `decodeQuote` validates two exact result words; quotes are
not proof of fill or future execution. `getPoolAndPositionInfo`,
`getPositionLiquidity`, `decodePositionInfo` and
`decodePositionLiquidity` expose reference position observations.
The decoder matches the packed 200-bit prefix to the full computed
PoolId and validates signed aligned ticks and subscriber flag. Caller
authenticates and correlates both reads at the same block and independently
establishes token ownership. No new dependency, implicit permit or dispatch.
See ADR-0208.


### V3 SwapRouter02 and position observations

`uniswap_v3::swapRouter02` and `swapSingleRouter02` prepare
reference Router02 swaps in a deadline-checked single-call multicall.
They are separate from the legacy ISwapRouter ABI. Explicit recipients
exclude router/sentinel addresses; exact-output single swaps require
zero price limit. All plans require zero native value.
`decodeRouter02Result` requires a canonical one-result bytes array
and validates the returned exact-input output floor or exact-output
input cap. `positions` and `decodePosition` expose all 12 reference
position fields, preserving exact quantities and signed ticks with
caller-authenticated spacing. The approved operator is not the NFT owner;
independently authenticate ownership, block, token and deployment.
No automatic approval or transaction dispatch. See ADR-0209.


### V4 native currency funding (ADR-0210)

A hookless static-fee `PoolKey` may now use zero currency0 for native
ETH. The other currency must be nonzero and sorted. Existing zero-value
swap APIs accept native output/intermediate currencies, not native input.
Quotes, pool IDs and position reads, decreases and fee collection accept
native pools. `swapNativeInput`, `swapNativeInputPath`, `mintNative`
and `increaseNativeLiquidity` return an owning `NativeCall` with
exact transaction value in wei and passive calldata. The separate
funded APIs require `NativeRefund::EntireContractBalanceToCaller`
explicitly. The refund is the reference contract's entire remaining
native balance to the actual caller, NOT a bounded per-transaction
refund. Independently authenticate an isolated, authorized funding
domain and bind exact value/caller/deployment/economic limits at
approval and execution. Do not use on an unqualified shared balance
domain. No arbitrary recipient or automatic dispatch. Native funded
position calls retain positive two-sided spending caps. Hook/dynamic
fee behavior and signed Permit2 remain outside this profile.


### Permit2 signed single-token allowance (ADR-0211)

`permitDomain` and `decodePermitDomain` expose deployed domain
observation. `PermitReview::capture` binds exact PermitTerms and a
caller-authenticated same-block PermitObservation, checks nonce and
deadlines, computes PermitSingle EIP-712 hashes and compares the
observed domain. `prepare` requires explicit approval, unchanged
observation, fresh caller time and external canonical EOA signature
recovered to the reviewed owner through trusted existing providers.
It returns passive zero-value permit calldata, not a signer or
dispatcher. Local limits: finite nonzero uint160 amount, expiry at
most 24h, observation age at most 120s, no maximum uint48 nonce.
`revokeAllowance` zeros the allowance; `invalidatePermitNonce`
increments the nonce by at most 65535. These operations are independent:
revocation does not invalidate outstanding signatures and nonce
invalidation does not revoke already granted allowance. Caller owns
authorization, actual sender, independent token-level allowance,
deployment and state validation. Batch permits, SignatureTransfer,
EIP-1271, EIP-2098 and atomic permit-and-swap are outside this profile.


### V4 reviewed beforeSwap hooks (ADR-0212)

`beforeSwapHookPool` checks the narrow beforeSwap-only permission mask
and accepts static fee below one million or `dynamicFeeFlag` (0x800000).
The ordinary swap and position mutation APIs still reject hooks.
`getSlot0` and `decodeSlot0` project the reference StateView price,
tick, packed directional protocol fees and cached LP fee.
`HookSwapReview::capture` binds exact single-pool ERC20-input terms,
expected hook code hash, pool identity, router/manager and same-block
observation. Both local observation freshness and deadline are limited
to 120 seconds from observed block time. `prepare` requires unchanged
observation and explicit approval, and emits the existing bounded
single-pool swap/settle/take plan with empty hookData. The observed LP fee
bound is not an execution-time override cap. Caller must independently
qualify hook behavior and dependencies, actual sender, deployment and
execution state. No generic hooks, native-funded hook swaps, hook data,
automatic approval or dispatch. See ADR-0212.


### Permit2 batch allowance (ADR-0213)

`PermitBatchReview::capture` accepts ordered matching spans of 2–16
distinct token terms and observations. Common owner, spender, target,
signature deadline, block and domain are mandatory; each nonce, amount
and expiration is checked independently. The batch EIP-712 details hash
is the hash of concatenated ordered per-token detail hashes. The review
owns its terms and observations. `prepare` requires explicit approval,
the same ordered observations and fresh time, and verifies an external
canonical EOA signature through the existing providers before preparing
the typed PermitBatch call. `revokeAllowances` prepares same-spender
lockdown for 2–16 distinct tokens; it does not invalidate outstanding
signatures. Actual sender, domain, state, provider and execution
authorization remain independently authenticated prerequisites. No
automatic signing, dispatch or new runtime dependency.


### Permit2 direct-owner SignatureTransfer (ADR-0214)

`splitTransferNonce` and `transferNonceUsed` model the full uint256
unordered nonce and its uint248 word/uint8 bit. `transferNonceBitmap`
and `decodeTransferNonceBitmap` prepare and project an owner-specific
bitmap read; `invalidateTransferNonce` prepares single-bit invalidation
by the actual owner. `SignatureTransferReview` accepts an authenticated
same-block nonce/domain observation, an exact amount and deadline, and
an explicit direct-owner spender. Preparation requires a fresh unchanged
observation, approval and a canonical external EOA signature. It returns
a passive call plus required sender. Standard SignatureTransfer does not
sign the recipient; the owner must separately authorize the exact
transaction. Third-party spenders, batch/witness profiles and automatic
dispatch are outside this initial profile. No new runtime dependency.

### Permit2 direct-owner batch SignatureTransfer (ADR-0215)

`SignatureTransferBatchReview` accepts 2–16 distinct ordered tokens,
one shared owner/direct-owner spender, nonce and deadline, and an
authenticated bitmap observation. Each amount and recipient is
reviewed independently. The batch signature binds ordered token
permissions, not recipients. Preparation requires unchanged fresh
observation, explicit approval and canonical EOA recovery; it returns
passive calldata with required sender. The actual owner must authorize
the exact transaction. No automatic dispatch or delegated/witness
profile. A single unordered nonce is consumed for the entire batch.

### Permit2 direct-owner transfer witness (ADR-0216)

`SignatureTransferReview::captureWitness` selects the fixed
`TransferIntent(address recipient,uint256 amount)` EIP-712 schema.
The immutable review exposes the optional witness hash and complete
permit digest. Preparation uses the reference single-token
`permitWitnessTransferFrom` ABI with the fixed type stub and exact
captured transfer details. The ordinary capture path remains
non-witness. The witness is signed but Permit2 does not itself compare
it to transferDetails; the actual owner must authorize the transaction.
No third-party spender, batch witness, generic witness schema or
automatic dispatch is exposed by this profile.

### Permit2 ordered batch transfer witness (ADR-0217)

`SignatureTransferBatchReview::captureWitness` selects a fixed
BatchTransferIntent containing an ordered array of recipient/amount
TransferIntent structs. The immutable review exposes the optional
witness hash and signs the ordered permissions and witness together.
It prepares the batch permitWitnessTransferFrom overload using the
same captured terms. All existing direct-owner, nonce, deadline,
amount and approval checks remain. Permit2 does not itself enforce
the equality of witness fields and transferDetails; the actual owner
must authorize the transaction. Delegated execution is not qualified.

### Reviewed V4 hook paths (ADR-0218)

`HookPathReview` captures two to four ordered ERC20 hops, at least one
with the restricted beforeSwap-only permission profile. Each hop owns
its pool key, expected hook code hash, nonzero minimum price and
cached LP fee ceiling. Observations must match the exact pool ids
and a common block/router/manager. `prepare` requires unchanged
ordered observations, fresh time and explicit approval; it returns
`HookPathCall` with required sender and passive zero-value calldata.
Static hookless hops may participate. A fee ceiling on an observation
does not cap dynamic execution-time fees. Ordinary swap/quote APIs
remain hookless. Caller independently qualifies hook behavior and
dependencies and authorizes the exact execution.

### Reviewed V4 liquidity hooks (ADR-0219)

`liquidityHookPool` admits static-fee ERC20 pools with exactly
beforeAddLiquidity and beforeRemoveLiquidity permissions.
`HookLiquidityReview` captures immutable mint/increase/decrease/collect
intent, the expected hook code hash, both managers and an authenticated
same-block observation. Existing positions require exact owner, token,
pool, tick range and liquidity, and no subscriber. Principal limits are
positive for mint/increase/decrease; collect uses zero limits and makes
no payout guarantee. Preparation requires explicit approval and
unchanged fresh evidence, and returns passive calldata with the owner
as required sender. Ordinary mutation APIs still reject hooks. Caller
independently qualifies hook behavior, deployment, state and execution.
No arbitrary hookData, returned deltas, native funding or dispatch.

### Base execution economic review (ADR-0220)

Link `OnchainBaseSdk::BaseExecutionReview` and import
`onchain.base.execution_review`. `Terms` combines a passive contract
call with required sender, exact native value, type-2 transaction fields,
explicit fee budgets, expiry and ordered ERC20 gross debit/credit limits.
`Observation` carries caller-authenticated same-block simulation evidence,
exact unsigned preimage, gas/fee estimates, sender balance and matching
asset effects. `Review::capture` validates bounds and composes estimated
and budgeted fee/value totals; `approve` requires unchanged evidence,
fresh time and explicit decision. Output is unsigned only. Preserve
required sender and value from protocol-specific plans; authenticate
the exact call and the underlying evidence independently. L1/operator
budgets are not execution-time caps. Native refunds, NFT/debt/approval
effects and arbitrary state changes are not modeled; no trace engine,
RPC, signing or dispatch is introduced.

### Base execution review RPC evidence (ADR-0221)

With the existing RPC profile, link `OnchainBaseSdk::BaseExecutionReviewRpc`
and import `onchain.base.execution_review.rpc`. AccountReadSession
reads chain, block-hash-pinned balance/nonce and canonical header
(timestamp/base fee). Combine its result with the existing
TransactionRpc SimulationResult and BaseOracleRpc L1Fee(preimage)
and OperatorFee(gas) results using `rpc::capture`. Supply explicit
SupplementalEvidence (same immutable simulation capture, estimated gas
and gross ERC20 effects). Capture correlates all identities and oracle
calldata and derives the effective gas price at the observed block,
then delegates to the existing economic review. Explicit approval is
separate. Simulation output, estimate, effects and provider provenance
still require independent qualification; no trace engine or dispatch.

### ERC20 transfer-effect reconciliation (ADR-0222)

`execution_review::deriveEffects` converts an authenticated complete
ordered batch of raw ERC20 Transfer logs and exact isolated before/after
balances to checked gross AssetEffect values in Terms.assets order.
It rejects noncanonical logs, unreviewed token movements touching
protected accounts, balance inconsistencies, overflow and gross budget
violations. Self-transfers count as both debit and credit. Pass the
derived result to the existing review Observation or RPC
SupplementalEvidence. Trace acquisition, token semantic validation,
provenance and same-execution binding remain caller responsibilities;
no generic trace or NFT/debt/approval model is implied.

### Persistent-state obligation review (ADR-0223)

`execution_review::ObligationReview` composes the existing economic
review with 1–32 exact ordered `Obligation` transitions: finite ERC20
allowance, ERC721 existence/owner/token-specific approval, or inactive
final ERC721 collection operator approval. `ObligationEvidence`
binds the observed transitions to the same block, sender and unsigned
preimage as the economic observation. Capture and approval reject
mismatched or duplicate entries, unrelated ownership, unlimited
final allowances and active final collection-wide approvals. NFT
mint/transfer must end with no token-specific approval. Caller attests
complete isolated state evidence. The existing ERC20 asset-review
requirements remain; no general debt/position-liquidity/Permit2
obligation model, trace verification, signer or submission path.

### Lending risk and position liquidity obligations (ADR-0224)

`LendingTransition` captures exact Aave V3 account collateral, debt
and health factor before/after, with explicit oracle/base-unit identity
and final maximum debt, minimum collateral and health-factor limits.
The floor is at least one WAD. The debt-free sentinel is validated.
`PositionLiquidityTransition` captures optional uint128 liquidity
before/after for a qualified V3/V4 NFT position. A matching
`NftTransition` must identify the same token, existence and sender
ownership, without final token-specific approval. Both alternatives
use the existing immutable ObligationReview; callers must rebuild
against the extended variant. No independent oracle, lending
valuation, position identity or trace proof is provided.

### Permit2 persistent-state obligations (ADR-0225)

`PermitAllowanceTransition` checks exact before/after uint160 allowance,
uint48 expiration and sequential nonce for a direct-owner Permit2
identity. Positive final allowances must be finite and expire within
24 hours of the observed block. `PermitNonceBitmapTransition` checks
exact uint248 word and uint256 bitmap, with no cleared bits.
Both alternatives integrate with ObligationReview and reject duplicate
identities. The caller authenticates all state evidence and semantic
correspondence to the operation; this is not independent trace or
deployment verification. Rebuild consumers against the extended variant.
