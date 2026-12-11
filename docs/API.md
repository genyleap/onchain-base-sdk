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
| onchain.encoding.rlp | onchain::encoding::rlp | OnchainBaseSdk::Rlp |
| onchain.encoding.abi | onchain::encoding::abi | OnchainBaseSdk::Abi |
| onchain.encoding.abi.aggregate | onchain::encoding::abi::aggregate | OnchainBaseSdk::AbiAggregate |
| onchain.crypto | onchain::crypto | OnchainBaseSdk::Crypto |
| onchain.transport | onchain::transport | OnchainBaseSdk::Transport |

Core exports Address, Hash256, UInt256 and typed parse/arithmetic errors. Address parsing does not validate ERC-55 checksums. UInt256 uses exact base-unit integers and checked addition/subtraction.

RLP exports encodeBytes/decodeBytes, encodeList/decodeList, and encodeUnsigned/decodeUnsigned. Byte-string APIs encode exactly one canonical byte string; list APIs accept or return owning encoded immediate child items and validate all descendants. Integer APIs accept big-endian input up to 32 bytes, remove leading zero padding when encoding, and reject leading zeros when decoding; zero decodes to empty bytes. Limits are 1 MiB payload per item, 32 nested list levels and 65,536 items per tree including the root. Truncated, noncanonical, wrong-kind, trailing and oversized input produce typed errors. These limits are SDK resource policies, not Ethereum wire-format limits. Calls borrow input only synchronously and return owning vectors; recoverable errors use std::expected, allocation failures may throw. Include owning standard headers for standard-library operations used by consumers (e.g. <vector> for vector comparison); project imports are not a replacement for standard-library headers.

Protocol reference: https://ethereum.org/developers/docs/data-structures-and-encoding/rlp/

ABI exports encode/decode for ordered flat tuples of uint256, address, bool, bytes32 and dynamic bytes. Import both onchain.core and onchain.encoding.abi when naming core types. Value is an owning std::variant; decode takes the explicit ordered Type schema. Complete ABI parameter data excludes the function selector. Canonical head/tail offsets must be contiguous and in declaration order; the decoder rejects gaps, overlap, nonzero padding, invalid boolean/address words, trailing bytes and out-of-range lengths. Limits are 1 MiB total encoding and 4,096 parameters. Standard-library headers for variant/vector/array operations belong in the importer. The existing encode/decode API remains unchanged. The additive encodeScalars/decodeScalars API takes an explicit ScalarType schema: unsigned and signed widths 8–256 bits in steps of 8, fixed bytes widths 1–32, and width zero for address, bool, dynamic bytes and string. ScalarValue is an owning variant. SignedWord contains a fully sign-extended 32-byte two's-complement value, not a native signed integer. Values outside the declared width and noncanonical padding are rejected, never truncated. Strings must be valid UTF-8, including embedded NUL; malformed byte sequences are rejected. Existing total size and parameter limits apply before dynamic payload copies. The isValidScalarType utility validates scalar schemas without inspecting a value. makeFixedPointType(kind, bits, decimals) constructs fixed/ufixed schemas for bit widths 8–256 in multiples of eight and decimal scales 1–80. The existing ScalarType layout is retained; for fixed-point kinds width encodes byte width in its high byte and decimal scale in its low byte. Values are already-scaled exact integers: SignedWord for fixed, UInt256 for ufixed. For example -12.34 at scale 2 uses -1234, fully sign-extended; no floating-point conversion or rounding occurs. Function with width zero uses exactly 24 bytes (20-byte address followed by four-byte selector) and canonical right padding.

The aggregate module supplies separate encode/decode functions taking an owning Schema tree and a Node value tree. Import onchain.encoding.abi and onchain.encoding.abi.aggregate; import onchain.core when naming core types. The root must be a tuple; Kind::Scalar selects a validated ScalarType, Kind::Tuple contains ordered child schemas, and Kind::FixedArray/Kind::DynamicArray each contain exactly one element schema. Fixed arrays have a positive count; dynamic arrays and tuples require count zero. Node holds either an owning ScalarValue or a vector of child Nodes. Empty tuples and dynamic arrays are supported; zero-length fixed arrays are rejected because Solidity does not compile them. Offsets are relative to each enclosing tuple; dynamic array element offsets start after the array length word. The decoder validates strict canonical offsets, recursive scalar constraints and complete consumption. Limits are 32 schema/value levels, 4,096 schema nodes and 4,096 expanded value nodes including the root, and 1 MiB complete encoding. Allocation failures may propagate; input trees must remain valid and unchanged during a synchronous call. Packed encoding and ABI JSON parsing remain unimplemented. Selector derivation is available only through an explicitly supplied Keccak provider. Fixed-point and function representations reuse scalar validation inside aggregate schemas.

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

encodeRequest(RequestId{uint64_t}, method, params = "[]") creates one JSON-RPC 2.0 envelope. The ID is encoded as a decimal JSON string, not a JSON number. The caller assigns IDs and must not reuse them across outstanding exchanges. Method names use a restricted 1–128 ASCII letters/digits/underscore/dot profile, excluding rpc. prefix. Params must be a complete object or array. decodeResponse(expectedId, payload) validates the version, exact decoded string ID and exclusive result/error fields. A valid remote error is a Reply alternative (RemoteError with signed 64-bit integer code, decoded message and optional owned JSON data); local parsing, correlation, resource and envelope failures are typed Error values. A JSON null result or null error.data is distinct from absent data. Unknown fields are validated then ignored. Result/data may normalize whitespace and string escapes; number token spelling is preserved, never converted through double. Requests preserve validated parameter bytes. No batch, notifications, subscription correlation or network I/O yet.

Initial limits apply to the complete message: 1 MiB, 32 nested object/array levels, 4096 value nodes (including root and envelope fields), 1024 members per container, 256 decoded key bytes, 256 KiB decoded string bytes, 128 number token bytes. Provider-specific numeric exponent restrictions may be stricter. Reject duplicate decoded keys at any depth (including escaped-equivalent names), invalid UTF-8, incomplete/trailing JSON, nonstandard comments/trailing commas, incorrect ID type/value, ambiguous envelope and non-integer/out-of-range error code. All inputs are borrowed only synchronously, outputs owned. Allocation failure may throw. These are structural resource limits, not a hard allocator quota. No external provider types in the interface. See ADR-0012 and https://www.jsonrpc.org/specification.

### Experimental asynchronous RPC client

Request COMPONENTS RpcClient and set OnchainBaseSdk_BOOST_JSON_PREFIX in the installed package; link OnchainBaseSdk::RpcClient and import onchain.rpc.client, onchain.rpc.codec and onchain.transport for the named public types. The RPC profile provides both codec and client. Client borrows a caller-owned Transport and is noncopyable/nonmovable. Each client owns a monotonic uint64_t ID sequence starting at one by default, with zero denoting exhaustion; consumed IDs are not reused after rejection or encoding failure. Callers must serialize submit/destruction and avoid collisions across clients sharing a multiplexed transport.

Client::submit(method, params, options, completion) returns the assigned ID on transport acceptance (not remote success) or a typed failure with NotSent. Completion may be inline. The callback captures ID, controls and the owning move-only completion, not Client, so accepted operations may complete after Client destruction provided the transport and any externally captured state remain valid. Transport is responsible for exactly-once completion and active cancellation/deadline enforcement. Client checks controls before submission and before/after synchronous response decoding; it cannot preempt parsing or I/O. Preserve transport failure delivery evidence verbatim, including Unknown; malformed/mismatched/late complete replies have ReplyReceived. A correlated RemoteError remains an RPC outcome, not a local failure. No implicit retries. Allocation exceptions may propagate before acceptance; reply decoding allocation failure or unexpected exceptions become typed completion failures. Tests use a scripted transport only.

### Experimental caller-polled HTTPS adapter

Enable ONCHAIN_ENABLE_EXPERIMENTAL_HTTPS with explicit ONCHAIN_HTTPS_BOOST_PREFIX and ONCHAIN_HTTPS_OPENSSL_PREFIX pointing to exact installed Boost 1.83.0 and OpenSSL 3.0.13 host candidates. Installed consumers request COMPONENTS Https with OnchainBaseSdk_HTTPS_BOOST_PREFIX and OnchainBaseSdk_HTTPS_OPENSSL_PREFIX; link OnchainBaseSdk::Https and import onchain.transport and onchain.transport.https. These candidates are not production-approved. No ordinary import resolves the network providers.

HttpsEndpoint owns a numeric IPv4/IPv6 routing address, DNS hostname for SNI and certificate verification, origin-form target (up to 2048 visible ASCII bytes, no fragment/backslash or absolute URI), port (default 443), and optional caller-approved CA file. Empty CA file uses system trust paths. Factory validates endpoint and configures minimum TLS 1.2 and mandatory peer/hostname verification. No insecure verification switch, DNS lookup, implicit proxy, redirects, retry or connection pooling. A new TCP/TLS connection is used per POST, with Host and application/json headers and identity encoding requested.

HttpsTransport::submit accepts one bounded exchange or rejects with no send/callback; no I/O is initiated until caller calls poll(). The owner serializes submit/poll/cancel/destruction on one thread and pumps regularly. The stop token, absolute deadline and explicit cancel are observed by polling; cancellation does not progress without pumping. No internal worker. Accepted operation owns all buffers through terminal completion; callback may submit another operation, but must not recursively poll or destroy the adapter. Drain before destruction; defensive destruction cancels, drains native socket operations and may invoke the callback. Keep captured state valid. Native provider fatal resource/internal failure handling is not fully qualified.

Cap response headers at 16 KiB, receive staging buffer at 64 KiB, body at per-request replyLimit; use Beast HTTP framing, reject EOF-delimited replies and non-identity content encoding, no decompression. Complete 2xx nonempty framed reply returns owning bytes; complete 429 maps to RateLimited, other non-2xx to RemoteRejected. Partial/oversized/incomplete reply retains Unknown delivery; connect/handshake failures before write are NotSent. Starting a write conservatively changes delivery to Unknown; a complete response has ReplyReceived. Close the one-shot connection after completion rather than reuse it. No retry or implication of remote execution.

Local tests use actual loopback TCP/TLS with an ephemeral test-only certificate/key and HTTP fixtures. When both experimental RPC and HTTPS options are enabled, RpcClient can compose directly with HttpsTransport; the combined rpc_https test profile exercises the complete request/response path. Installed consumers may request COMPONENTS RpcClient Https together with all three explicit provider prefixes. The caller still drives HttpsTransport::poll() and retains both transport and externally captured callback state. The test chain ID is simulated, not evidence of live chain identity. No public endpoint, DNS, WebSocket, live Base integration, contract interaction, signing, wallet custody or payments yet.
