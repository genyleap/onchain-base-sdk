module;

#include <cstdint>
#include <expected>
#include <functional>
#include <memory>
#include <span>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

export module onchain.evm.account.bundler;

import onchain.core;
import onchain.crypto;
import onchain.rpc.codec;
import onchain.encoding.json;
import onchain.evm.account.operation;

export namespace onchain::evm::account::bundler {

/** @brief Local request or response failure, distinct from remote RPC errors. */
enum class Error {
    InvalidIdentity,
    InvalidResult,
    IdentityMismatch,
    DuplicateEntryPoint,
    EntryPointLimit,
    InvalidQuantity,
    InvalidBundleStatus,
    UnsupportedVersion,
    InvalidOperation,
    SizeLimit,
    SponsorMismatch,
    InvalidSponsorData,
    IncompleteInclusion,
    InvalidObservation,
    SimulationUnsuccessful,
    SnapshotMismatch,
    NotApproved,
    BlockChanged,
    InvalidSignature,
    InvalidBudget,
    BudgetExceeded,
    CostOverflow,
    InvalidValidityRange
};

/** @brief Bounded JSON or typed projection failure. */
using Failure = std::variant<Error, encoding::json::Error, crypto::Error>;
using CodeFailure = Failure;

/** @brief Passive read-only RPC plan; method points to a static literal. */
struct ReadRequest final {
    std::string_view method;
    std::string params;
};

/** @brief Request supported EntryPoint addresses with no parameters. */
[[nodiscard]] auto supportedEntryPointsRequest() -> ReadRequest;

/** @brief Request the receipt for one nonzero locally known user operation hash. */
[[nodiscard]] auto receiptRequest(const core::Hash256& hash) -> std::expected<ReadRequest, Error>;

/**
 * @brief Project up to 32 distinct nonzero EntryPoint addresses from a correlated result.
 * @note Returned addresses are provider observations, not deployment trust anchors.
 */
[[nodiscard]] auto decodeSupportedEntryPoints(const rpc::codec::Success& result)
    -> std::expected<std::vector<core::Address>, Failure>;

/** @brief Independently selected chain and locally known signed-operation identity. */
struct ReceiptIdentity final {
    core::UInt256 chainId;
    core::Hash256 userOpHash;
    core::Address entryPoint;
    core::Address sender;
    core::UInt256 nonce;
    std::optional<core::Address> paymaster;

    [[nodiscard]] bool operator==(const ReceiptIdentity&) const noexcept = default;
};

/** @brief Provider-reported inclusion and per-operation gas evidence. */
struct Receipt final {
    ReceiptIdentity identity;
    core::UInt256 actualGasCost;
    core::UInt256 actualGasUsed;
    bool succeeded;
    core::Hash256 transactionHash;
    core::Hash256 blockHash;
    core::UInt256 blockNumber;
};

/**
 * @brief Decode a correlated ERC-7769 receipt against independent expected identity.
 * @note Null means unobserved, never dropped or failed. Require exact operation hash,
 * EntryPoint, sender, nonce and paymaster; absence may be omitted, null, empty or
 * zero address. The nested successful bundle receipt supplies block/transaction
 * identity, not the individual operation's success. Unknown fields and logs are
 * structurally validated but not projected. No chain, inclusion or finality proof,
 * fee-policy check, network dispatch or retry. The caller authenticates the endpoint
 * and matches its chain and JSON-RPC request before invoking this function.
 */
[[nodiscard]] auto decodeReceipt(const ReceiptIdentity& expected,
    const rpc::codec::Success& result) -> std::expected<std::optional<Receipt>, Failure>;

/** @brief Explicit packed EntryPoint RPC profiles; v0.6 is not supported. */
enum class Version {
    V07,
    V08,
    V09
};

/** @brief Independently selected chain, EntryPoint and wire version. */
struct Domain final {
    core::UInt256 chainId;
    core::Address entryPoint;
    Version version;
};

/** @brief Passive estimation plan with the sponsor presence captured from the input. */
struct EstimateRequest final {
    ReadRequest request;
    bool sponsored;
};

/**
 * @brief Encode a complete packed operation with an explicit stub signature for estimation.
 * @note Fields are borrowed only during the call; JSON is owned. Zero gas/fee quantities
 * are allowed. EIP-7702 marker requires an already authorized delegate and v0.8/v0.9;
 * no authorization tuple, state overrides, I/O, or approval is generated.
 */
[[nodiscard]] auto estimateRequest(const Domain& domain,
    const operation::PackedOperation& input, std::span<const std::uint8_t> stubSignature)
    -> std::expected<EstimateRequest, Error>;

/** @brief Provider estimates, not gas or spending authorization. */
struct GasEstimate final {
    core::UInt256 preVerificationGas;
    core::UInt256 verificationGasLimit;
    core::UInt256 callGasLimit;
    std::optional<core::UInt256> paymasterVerificationGasLimit;
    std::optional<core::UInt256> reportedPaymasterPostOpGasLimit;
};

/**
 * @brief Project canonical quantities from the correlated estimate response.
 * @note Match sponsorship presence; require sponsor validation gas when sponsored.
 * Reported postOp gas is observational only; use independently approved sponsor limits.
 */
[[nodiscard]] auto decodeEstimate(const EstimateRequest& request,
    const rpc::codec::Success& result) -> std::expected<GasEstimate, Failure>;

/** @brief ERC-7677 service stage; no stage transition or dispatch is automatic. */
enum class SponsorStage {
    Stub,
    Final
};

/** @brief Owned unsigned service request and explicit expected sponsor identity. */
struct SponsorRequest final {
    std::string_view method;
    std::string params;
    SponsorStage stage;
    core::Address expectedPaymaster;
};

/**
 * @brief Prepare a version-matched unsigned sponsorship service request.
 * @note Context must be a complete bounded JSON object (at most 16 KiB).
 * Caller selects and authenticates the service and sponsor. No account signature,
 * authorization tuple or automatic network action. Existing paymaster must match
 * the expected sponsor when present. Final requests require prior sponsor data.
 */
[[nodiscard]] auto sponsorRequest(const Domain& domain, const operation::PackedOperation& input,
    SponsorStage stage, const core::Address& expectedPaymaster, std::string_view context = "{}")
    -> std::expected<SponsorRequest, Failure>;

/** @brief Owning service observation; no approval or cryptographic attestation. */
struct SponsorData final {
    core::Address paymaster;
    std::vector<std::uint8_t> data;
    std::optional<core::UInt256> verificationGasLimit;
    std::optional<core::UInt256> postOpGasLimit;
    bool isFinal;
};

/**
 * @brief Decode a correlated service result against the request's expected paymaster.
 * @note Stub requires postOp gas; final may omit gas limits. A stub's isFinal flag
 * is advisory, not approval. Rebuild, rehash and explicitly approve before signing.
 * Sponsor display metadata is ignored; no rendering or remote resource access.
 */
[[nodiscard]] auto decodeSponsor(const SponsorRequest& request, const rpc::codec::Success& result)
    -> std::expected<SponsorData, Failure>;

/*!
 * @brief Apply one correlated ERC-7677 stub or final response to a packed operation.
 * @param domain Explicit EntryPoint domain used to construct the service request.
 * @param input Exact unsigned operation originally sent to the service.
 * @param request Retained request returned by sponsorRequest.
 * @param result Successful, caller-correlated service response.
 * @param expectedContext Exact bounded JSON context supplied to sponsorRequest.
 * @return Owning encoded paymasterAndData bytes for the caller to retain.
 * @note Reconstructs and compares the complete request before decoding the
 *       response. Stub requires postOp gas; omitted final gas preserves the
 *       previously reviewed values. Bind the returned bytes to a PackedOperation
 *       only while this owning vector remains alive; then capture, budget-review,
 *       simulate and approve before signing. No I/O, service authentication,
 *       signing, authorization or dispatch.
 */
[[nodiscard]] auto applySponsorResponse(const Domain& domain,
    const operation::PackedOperation& input, const SponsorRequest& request,
    const rpc::codec::Success& result, std::string_view expectedContext = "{}")
    -> std::expected<std::vector<std::uint8_t>, Failure>;

/** @brief Caller-trusted local operation snapshot and its read-only lookup plan. */
struct LookupPlan final {
    ReadRequest request;
    Domain domain;
    core::Hash256 userOpHash;
    std::string expectedOperationJson;
    /** @brief Full local identity captured with the signed wire fields. */
    ReceiptIdentity identity;
    /** @brief ABI-encoded signed PackedUserOperation tuple, owned by this plan. */
    std::vector<std::uint8_t> encodedOperation;
};

/**
 * @brief Prepare a by-hash lookup and own the expected signed wire fields.
 * @note Caller independently computes and binds the hash to the signed operation.
 * Requires nonempty signature; no signing, dispatch or hash recomputation.
 */
[[nodiscard]] auto lookupRequest(const Domain& domain, const core::Hash256& hash,
    const operation::PackedOperation& input, std::span<const std::uint8_t> signature)
    -> std::expected<LookupPlan, Error>;

/** @brief Provider-reported block identity, not independent canonicality evidence. */
struct Inclusion final {
    core::Hash256 transactionHash;
    core::Hash256 blockHash;
    core::UInt256 blockNumber;
};

/** @brief Correlated observation; absent inclusion means provider-reported pending. */
struct LookupObservation final {
    core::Hash256 userOpHash;
    Domain domain;
    std::optional<Inclusion> inclusion;
};

/**
 * @brief Compare every returned split operation field with the local snapshot.
 * @note Strict profile: exact field set, case-insensitive hex digits, no legacy
 * aliases, extra authorization tuple or modified paymaster/account signature.
 * All three inclusion fields must be null or all nonnull. A null result means
 * unobserved, not dropped. Caller correlates transport response and chain.
 */
[[nodiscard]] auto decodeLookup(const LookupPlan& plan, const rpc::codec::Success& result)
    -> std::expected<std::optional<LookupObservation>, Failure>;

/** @brief Read-only recovery evidence for a locally retained signed operation. */
struct RecoveryObservation final {
    /** @brief Exact signed-wire lookup observation; absent means not observed. */
    std::optional<LookupObservation> lookup;
    /** @brief Identity-matched receipt; absent means not observed. */
    std::optional<Receipt> receipt;
};

/**
 * @brief Reconcile independently correlated by-hash and receipt responses.
 * @param plan Trusted local snapshot retained from lookupRequest or SignedOperation.
 * @param lookupResult Response to the plan's read-only lookup request.
 * @param receiptResult Response to receiptRequest for the same hash.
 * @return Owned observations, with absence preserved; rejects conflicting inclusion.
 * @note The caller authenticates the service, correlates both responses and chain,
 * and protects the persisted snapshot. Receipt identity is derived from that
 * snapshot, not from either response. Null is not proof of failure or non-delivery.
 * When both observations exist, they must agree on transaction and block identity;
 * pending lookup with an included receipt is a conflict. No finality proof,
 * durable storage, I/O, automatic resend, or authorization. May allocate.
 */
[[nodiscard]] auto reconcileRecovery(const LookupPlan& plan,
    const rpc::codec::Success& lookupResult, const rpc::codec::Success& receiptResult)
    -> std::expected<RecoveryObservation, Failure>;

/** @brief Explicit caller-observed block; no independent chain proof. */
struct BlockObservation final {
    core::UInt256 chainId;
    core::UInt256 number;
    core::Hash256 hash;
    [[nodiscard]] bool operator==(const BlockObservation&) const noexcept = default;
};

/** @brief Result of a block-pinned EntryPoint validation simulation. */
enum class SimulationOutcome {
    Unknown,
    Succeeded,
    Reverted
};

using PreparationFailure = std::variant<Error, operation::Error, crypto::Error>;

/** @brief Exact EntryPoint handleOps eth_call and its expected validation sentinel. */
struct SimulationPlan final {
    ReadRequest request;
    Domain domain;
    core::Hash256 userOpHash;
    BlockObservation block;
    core::Address simulationCaller;
    core::Address beneficiary;
    core::UInt256 gasLimit;
    std::array<std::uint8_t, 4> failedOpSelector;
};

/*!
 * @brief Prepare validation-only handleOps simulation at one canonical block.
 * @details Encodes the signed operation followed by a zero-sender sentinel.
 *          EntryPoint validates all operations before executing any; the
 *          sentinel must fail with FailedOp(1, "AA20 account not deployed").
 * @note This is an eth_call request, not a transaction. Caller must correlate
 *       the RPC response and preserve the same block. It does not enforce
 *       bundler trace/opcode/storage reputation rules.
 */
[[nodiscard]] auto entryPointSimulationRequest(const LookupPlan& signedOperation,
    const BlockObservation& block, const core::Address& simulationCaller,
    const core::Address& beneficiary, const core::UInt256& gasLimit,
    const crypto::KeccakProvider& keccak)
    -> std::expected<SimulationPlan, PreparationFailure>;

/**
 * @brief Accept only the expected second-operation AA20 sentinel as validation success.
 * @note A normal result, a first-operation failure, another revert, or malformed
 *       revert data never produces Succeeded. The RPC response must already be
 *       correlated with the request ID by rpc::codec.
 */
[[nodiscard]] auto decodeEntryPointSimulation(const SimulationPlan& plan,
    const rpc::codec::Reply& reply) -> std::expected<SimulationOutcome, Failure>;

/** @brief Caller-supplied EntryPointSimulations runtime artifact for one EntryPoint release. */
struct EntryPointSimulationArtifact final {
    Version version;
    core::Hash256 expectedRuntimeCodeHash;
    std::vector<std::uint8_t> runtimeCode;
};

class AggregatorUserOpSignature;

/** @brief Full execution simulation request using an eth_call state override. */
class ExecutionSimulationPlan final {
public:
    ReadRequest request;
    /** @brief Geth-compatible debug_traceCall using callTracer with logs and stateOverrides. */
    ReadRequest traceRequest;
    Domain domain;
    core::Hash256 userOpHash;
    ReceiptIdentity identity;
    BlockObservation block;
    core::Address simulationCaller;
    core::Address target;
    core::Hash256 simulationCodeHash;
    core::Hash256 userOperationEventTopic;
    core::UInt256 gasLimit;
    std::vector<std::uint8_t> targetCallData;
    /** @brief Exact signed PackedUserOperation tuple used by both simulations. */
    std::vector<std::uint8_t> encodedOperation;

    /** @brief Detect any mutation of the generated request or its bound execution identity. */
    [[nodiscard]] auto intact() const noexcept -> bool
    {
        return request.method == m_request.method && request.params == m_request.params &&
               traceRequest.method == m_traceRequest.method &&
               traceRequest.params == m_traceRequest.params && domain.chainId == m_domain.chainId &&
               domain.entryPoint == m_domain.entryPoint && domain.version == m_domain.version &&
               userOpHash == m_userOpHash && identity == m_identity && block == m_block &&
               simulationCaller == m_simulationCaller && target == m_target &&
               simulationCodeHash == m_simulationCodeHash &&
               userOperationEventTopic == m_userOperationEventTopic && gasLimit == m_gasLimit &&
               targetCallData == m_targetCallData && encodedOperation == m_encodedOperation;
    }

private:
    ExecutionSimulationPlan(
        ReadRequest callRequest,
        ReadRequest trace,
        Domain simulationDomain,
        core::Hash256 operationHash,
        ReceiptIdentity operationIdentity,
        BlockObservation observation,
        core::Address caller,
        core::Address targetAddress,
        core::Hash256 runtimeCodeHash,
        core::Hash256 eventTopic,
        core::UInt256 executionGasLimit,
        std::vector<std::uint8_t> targetData,
        std::vector<std::uint8_t> operation)
        : request{std::move(callRequest)}, traceRequest{std::move(trace)},
          domain{std::move(simulationDomain)}, userOpHash{std::move(operationHash)},
          identity{std::move(operationIdentity)}, block{std::move(observation)},
          simulationCaller{std::move(caller)}, target{std::move(targetAddress)},
          simulationCodeHash{std::move(runtimeCodeHash)},
          userOperationEventTopic{std::move(eventTopic)}, gasLimit{std::move(executionGasLimit)},
          targetCallData{std::move(targetData)}, encodedOperation{std::move(operation)},
          m_request{request}, m_traceRequest{traceRequest}, m_domain{domain},
          m_userOpHash{userOpHash}, m_identity{identity}, m_block{block},
          m_simulationCaller{simulationCaller}, m_target{target},
          m_simulationCodeHash{simulationCodeHash},
          m_userOperationEventTopic{userOperationEventTopic}, m_gasLimit{gasLimit},
          m_targetCallData{targetCallData}, m_encodedOperation{encodedOperation}
    {
    }

    ReadRequest m_request;
    ReadRequest m_traceRequest;
    Domain m_domain;
    core::Hash256 m_userOpHash;
    ReceiptIdentity m_identity;
    BlockObservation m_block;
    core::Address m_simulationCaller;
    core::Address m_target;
    core::Hash256 m_simulationCodeHash;
    core::Hash256 m_userOperationEventTopic;
    core::UInt256 m_gasLimit;
    std::vector<std::uint8_t> m_targetCallData;
    std::vector<std::uint8_t> m_encodedOperation;

    friend auto entryPointExecutionSimulationRequest(
        const LookupPlan& signedOperation,
        const BlockObservation& block,
        const core::Address& simulationCaller,
        const core::UInt256& gasLimit,
        const core::Address& target,
        std::span<const std::uint8_t> targetCallData,
        const EntryPointSimulationArtifact& artifact,
        const crypto::KeccakProvider& keccak)
        -> std::expected<ExecutionSimulationPlan, PreparationFailure>;
    friend auto aggregatorReplacementExecutionSimulationRequest(
        const ExecutionSimulationPlan& originalSimulation,
        const AggregatorUserOpSignature& signature,
        const EntryPointSimulationArtifact& artifact,
        const crypto::KeccakProvider& keccak)
        -> std::expected<ExecutionSimulationPlan, PreparationFailure>;
};

/** @brief Decoded ERC-4337 uint256 validationData word. */
struct ValidationData final {
    core::Address aggregator;
    std::uint64_t validAfter;
    std::uint64_t validUntil;
    bool signatureFailed;
    bool requiresAggregator;

    /** @brief Raw inclusive timestamp comparison, not a version-aware admission check.
     * @note Use validationDataWithinRange for EntryPoint semantics, including v0.8/v0.9.
     */
    [[nodiscard]] auto withinTimeRange(std::uint64_t timestamp) const noexcept -> bool
    {
        return timestamp >= validAfter && timestamp <= validUntil;
    }
};

/** @brief Decode aggregator, SIG_VALIDATION_FAILED and raw uint48 validity bounds. */
[[nodiscard]] auto decodeValidationData(const core::UInt256& value) noexcept -> ValidationData;

/**
 * @brief Apply the selected EntryPoint version's validity-range rules to the raw word.
 * @details v0.7 uses an inclusive lower time bound; v0.8/v0.9 use an
 *          exclusive lower bound. v0.9 selects block-number mode when both
 *          decoded bounds carry bit 47. The upper bound is inclusive.
 * @param version EntryPoint wire/behavior version.
 * @param value Raw account or paymaster validationData word.
 * @param blockTimestamp Timestamp of the evaluated block, in seconds.
 * @param blockNumber Full-width height of the evaluated block.
 * @return True only if the supported version admits the word's range.
 * @note A zero word is unrestricted. This checks the range only;
 *       it does not validate signatures or provenance.
 */
[[nodiscard]] auto validationDataWithinRange(Version version,
    const core::UInt256& value, std::uint64_t blockTimestamp,
    const core::UInt256& blockNumber) noexcept -> bool;

/** @brief Data returned by EntryPointSimulations.ExecutionResult. */
struct ExecutionSimulationResult final {
    core::UInt256 preOpGas;
    core::UInt256 paid;
    core::UInt256 accountValidationData;
    core::UInt256 paymasterValidationData;
    ValidationData accountValidation;
    ValidationData paymasterValidation;
    bool targetSuccess;
    std::vector<std::uint8_t> targetResult;
    bool targetRequested;
    /** @brief Local identity and canonical block retained from the simulation plan. */
    ReceiptIdentity identity;
    BlockObservation block;
};

/**
 * @brief Caller-trusted aggregator deployment identity at one canonical block.
 * @note runtimeCodeHash must be independently trusted and matched with
 *       aggregatorCodeReadRequest/decodeAggregatorCodeRead. Proxy implementation,
 *       upgrade authority and storage policy remain caller responsibilities.
 */
struct AggregatorObservation final {
    Domain domain;
    BlockObservation block;
    core::Address aggregator;
    core::Hash256 runtimeCodeHash;
};

/** @brief Block-hash-bound runtime-code request for an aggregator contract. */
struct AggregatorCodeReadPlan final {
    AggregatorObservation expected;
    ReadRequest request;
};

/** @brief Prepare an EIP-1898 eth_getCode read against the expected aggregator. */
[[nodiscard]] auto aggregatorCodeReadRequest(
    const Domain& domain,
    const BlockObservation& block,
    const core::Address& aggregator,
    const core::Hash256& expectedRuntimeCodeHash) -> std::expected<AggregatorCodeReadPlan, Error>;

/** @brief Match nonempty deployed code to the caller-trusted runtime Keccak hash. */
[[nodiscard]] auto decodeAggregatorCodeRead(
    const AggregatorCodeReadPlan& plan,
    const rpc::codec::Success& code,
    const crypto::KeccakProvider& keccak) -> std::expected<AggregatorObservation, CodeFailure>;

/** @brief Same-block read of an aggregator's EntryPoint deposit and stake. */
struct AggregatorStakeReadPlan final {
    AggregatorObservation expected;
    core::Address caller;
    ReadRequest request;
};

/**
 * @brief Strict IStakeManager.DepositInfo projection, bound to the aggregator.
 * @note Deposit and stake are distinct quantities in wei; unstakeDelaySec is
 *       measured in seconds and withdrawTime is a Unix timestamp.
 */
struct AggregatorStakeObservation final {
    AggregatorObservation aggregator;
    core::UInt256 deposit;
    bool staked;
    core::UInt256 stake;
    std::uint32_t unstakeDelaySec;
    std::uint64_t withdrawTime;
};

/**
 * @brief Prepare a block-hash-pinned EntryPoint.getDepositInfo(aggregator) read.
 * @note The caller selects the authenticated EntryPoint and aggregator.
 */
[[nodiscard]] auto aggregatorStakeReadRequest(
    const AggregatorObservation& aggregator, const core::Address& caller,
    const crypto::KeccakProvider& keccak)
    -> std::expected<AggregatorStakeReadPlan, Failure>;

/**
 * @brief Decode exactly five canonical ABI words for v0.7/v0.8/v0.9.
 * @note Reconstructs and checks the read request; RPC authenticity and
 *       deployment identity remain caller responsibilities.
 */
[[nodiscard]] auto decodeAggregatorStakeRead(
    const AggregatorStakeReadPlan& plan, const rpc::codec::Reply& reply,
    const crypto::KeccakProvider& keccak)
    -> std::expected<AggregatorStakeObservation, Failure>;

/**
 * @brief Check a caller-selected aggregator identity and minimum locked stake.
 * @param observation Same-block stake result from a trusted provider.
 * @param allowed Caller-approved aggregator deployment and block.
 * @param minimumStake Minimum positive locked stake in wei.
 * @param minimumDelaySec Minimum positive unstake delay in seconds.
 * @return Success, InvalidIdentity for mismatched identity, InvalidOperation
 *         for zero thresholds, or NotApproved for insufficient/unlocked stake.
 * @note This is not a reputation database, ERC-7562 trace check or state proof.
 */
[[nodiscard]] auto checkAggregatorStake(
    const AggregatorStakeObservation& observation, const AggregatorObservation& allowed,
    const core::UInt256& minimumStake, std::uint32_t minimumDelaySec)
    -> std::expected<void, Error>;

/** @brief Observed reputation state; missing or unsupported evidence is Unknown. */
enum class AggregatorReputation {
    Unknown,
    Ok,
    Throttled,
    Banned
};

/**
 * @brief Passive, caller-authenticated reputation observation for one aggregator.
 * @note The source is a caller-defined nonzero identity of its independently
 *       selected reputation authority, not an on-chain hash or authentication proof.
 *       The block binds the observation to the caller's current review snapshot;
 *       reputation itself is off-chain and is not proven by the block.
 */
struct AggregatorReputationObservation final {
    AggregatorObservation aggregator;
    core::Hash256 source;
    AggregatorReputation status{AggregatorReputation::Unknown};
};

/**
 * @brief Reject unknown, throttled or banned aggregator reputation observations.
 * @param observation Authenticated, current reputation report supplied by the caller.
 * @param allowed Independently selected aggregator deployment and review block.
 * @param trustedSource Nonzero independently selected reputation authority identity.
 * @return Success only for exact identity/source correlation and Ok status;
 *         InvalidIdentity for mismatched or invalid identities, NotApproved otherwise.
 * @note No network access, reputation calculation, mutation, proof of authenticity,
 *       operation authorization or admission side effect. A caller must establish
 *       report freshness/authenticity and separately enforce all other policies.
 */
[[nodiscard]] auto checkAggregatorReputation(
    const AggregatorReputationObservation& observation, const AggregatorObservation& allowed,
    const core::Hash256& trustedSource) noexcept -> std::expected<void, Error>;

/** @brief Per-operation IAggregator.validateUserOpSignature call plan. */
struct AggregatorUserOpSignaturePlan final {
    AggregatorObservation aggregator;
    ReceiptIdentity identity;
    std::vector<std::uint8_t> encodedOperation;
    core::Address caller;
    std::vector<std::uint8_t> calldata;
    ReadRequest request;
};

/** @brief Signature fragment returned by IAggregator for handleAggregatedOps. */
class AggregatorUserOpSignature final {
public:
    AggregatorObservation aggregator;
    ReceiptIdentity identity;
    std::vector<std::uint8_t> encodedOperation;
    std::vector<std::uint8_t> signature;

    /** @brief True while the aggregator response has not been altered. */
    [[nodiscard]] auto responseIntact() const noexcept -> bool
    {
        return m_receivedAggregator.domain.chainId == aggregator.domain.chainId &&
               m_receivedAggregator.domain.entryPoint == aggregator.domain.entryPoint &&
               m_receivedAggregator.domain.version == aggregator.domain.version &&
               m_receivedAggregator.block == aggregator.block &&
               m_receivedAggregator.aggregator == aggregator.aggregator &&
               m_receivedAggregator.runtimeCodeHash == aggregator.runtimeCodeHash &&
               m_receivedIdentity == identity && m_receivedOperation == encodedOperation &&
               m_receivedSignature == signature;
    }

    /** @brief True only after the account accepted the alternate signature unchanged. */
    [[nodiscard]] auto replacementValidated() const noexcept -> bool
    {
        return m_replacementValidated && responseIntact();
    }

private:
    AggregatorUserOpSignature(
        AggregatorObservation observed,
        ReceiptIdentity operationIdentity,
        std::vector<std::uint8_t> operation,
        std::vector<std::uint8_t> fragment,
        bool replacementValidated)
        : aggregator{std::move(observed)}, identity{std::move(operationIdentity)},
          encodedOperation{std::move(operation)}, signature{std::move(fragment)},
          m_receivedAggregator{aggregator}, m_receivedIdentity{identity},
          m_receivedOperation{encodedOperation}, m_receivedSignature{signature},
          m_replacementValidated{replacementValidated}
    {
    }

    AggregatorObservation m_receivedAggregator;
    ReceiptIdentity m_receivedIdentity;
    std::vector<std::uint8_t> m_receivedOperation;
    std::vector<std::uint8_t> m_receivedSignature;
    bool m_replacementValidated{};

    friend auto decodeAggregatorUserOpSignature(
        const AggregatorUserOpSignaturePlan& plan,
        const rpc::codec::Reply& reply) -> std::expected<AggregatorUserOpSignature, Failure>;
    friend auto decodeAggregatorReplacementExecutionSimulation(
        const ExecutionSimulationPlan& originalSimulation,
        const ExecutionSimulationResult& originalResult,
        const AggregatorUserOpSignature& signature,
        const ExecutionSimulationPlan& replacementSimulation,
        const rpc::codec::Reply& reply) -> std::expected<AggregatorUserOpSignature, Failure>;
};

/**
 * @brief Prepare validateUserOpSignature for the exact operation and simulation.
 * @note Requires the same-block ExecutionResult to name this aggregator, no
 *       signature-failure sentinel, and no paymaster aggregator. No dispatch.
 */
[[nodiscard]] auto aggregatorUserOpSignatureRequest(
    const ExecutionSimulationPlan& simulation,
    const ExecutionSimulationResult& result,
    const AggregatorObservation& aggregator,
    const core::Address& caller,
    const crypto::KeccakProvider& keccak)
    -> std::expected<AggregatorUserOpSignaturePlan, PreparationFailure>;

/** @brief Decode the bounded dynamic bytes returned by validateUserOpSignature. */
[[nodiscard]] auto decodeAggregatorUserOpSignature(
    const AggregatorUserOpSignaturePlan& plan,
    const rpc::codec::Reply& reply) -> std::expected<AggregatorUserOpSignature, Failure>;

/** @brief Repeat simulateHandleOp using the exact alternate signature fragment. */
[[nodiscard]] auto aggregatorReplacementExecutionSimulationRequest(
    const ExecutionSimulationPlan& originalSimulation,
    const AggregatorUserOpSignature& signature,
    const EntryPointSimulationArtifact& artifact,
    const crypto::KeccakProvider& keccak)
    -> std::expected<ExecutionSimulationPlan, PreparationFailure>;

/**
 * @brief Accept the alternate signature only when account/paymaster validationData is unchanged.
 * @note The returned signature is eligible for aggregateSignatures; this check is mandatory.
 */
[[nodiscard]] auto decodeAggregatorReplacementExecutionSimulation(
    const ExecutionSimulationPlan& originalSimulation,
    const ExecutionSimulationResult& originalResult,
    const AggregatorUserOpSignature& signature,
    const ExecutionSimulationPlan& replacementSimulation,
    const rpc::codec::Reply& reply) -> std::expected<AggregatorUserOpSignature, Failure>;

/** @brief Bounded group request for IAggregator.aggregateSignatures. */
struct AggregatorGroupPlan final {
    AggregatorObservation aggregator;
    core::Address caller;
    std::vector<AggregatorUserOpSignature> operations;
    std::vector<std::uint8_t> calldata;
    ReadRequest request;
};

/** @brief Aggregated signature returned for one same-aggregator operation group. */
struct AggregatorGroupSignature final {
    AggregatorObservation aggregator;
    std::vector<AggregatorUserOpSignature> operations;
    std::vector<std::uint8_t> signature;
};

/**
 * @brief Prepare aggregateSignatures for 1–32 distinct operations at one block.
 * @note All operations must retain the same chain, EntryPoint, version, block and
 *       aggregator. The 32-operation limit is an SDK resource bound, not protocol.
 */
[[nodiscard]] auto aggregatorAggregateSignaturesRequest(
    std::span<const AggregatorUserOpSignature> operations,
    const AggregatorObservation& aggregator,
    const core::Address& caller,
    const crypto::KeccakProvider& keccak) -> std::expected<AggregatorGroupPlan, PreparationFailure>;

/** @brief Decode the bounded dynamic bytes returned by aggregateSignatures. */
[[nodiscard]] auto decodeAggregatorAggregateSignatures(
    const AggregatorGroupPlan& plan,
    const rpc::codec::Reply& reply) -> std::expected<AggregatorGroupSignature, Failure>;

/** @brief Block-pinned validateSignatures call plan for one aggregated group. */
struct AggregatorValidationPlan final {
    AggregatorGroupSignature group;
    core::Address caller;
    std::vector<std::uint8_t> calldata;
    ReadRequest request;
};

/** @brief Value returned after a successful validateSignatures decode. */
class AggregatorValidationEvidence final {
public:
    [[nodiscard]] auto group() const noexcept -> const AggregatorGroupSignature&
    {
        return m_group;
    }

private:
    explicit AggregatorValidationEvidence(AggregatorGroupSignature group)
        : m_group{std::move(group)}
    {
    }

    AggregatorGroupSignature m_group;

    friend auto decodeAggregatorValidation(
        const AggregatorValidationPlan& plan,
        const rpc::codec::Reply& reply) -> std::expected<AggregatorValidationEvidence, Failure>;
};

/** @brief Prepare the read-only validateSignatures call for an aggregate group. */
[[nodiscard]] auto aggregatorValidateSignaturesRequest(
    const AggregatorGroupSignature& group,
    const core::Address& caller,
    const crypto::KeccakProvider& keccak)
    -> std::expected<AggregatorValidationPlan, PreparationFailure>;

/** @brief Accept only a successful no-return validateSignatures response. */
[[nodiscard]] auto decodeAggregatorValidation(
    const AggregatorValidationPlan& plan,
    const rpc::codec::Reply& reply) -> std::expected<AggregatorValidationEvidence, Failure>;

/**
 * @brief Encode handleAggregatedOps calldata from one or more validated groups.
 * @note Groups must share the same EntryPoint domain and block and have unique
 *       aggregators and operation hashes. This is calldata only: no signing,
 *       transaction submission, freshness check or execution guarantee.
 */
[[nodiscard]] auto handleAggregatedOpsCalldata(
    std::span<const AggregatorValidationEvidence> groups,
    const core::Address& beneficiary,
    const crypto::KeccakProvider& keccak)
    -> std::expected<std::vector<std::uint8_t>, PreparationFailure>;

/**
 * @brief Encode a mixed bundle with one additional zero-aggregator group.
 * @details Ordinary operations retain their original signatures and are appended
 *          after the address-ordered aggregate groups, in input order. Each
 *          simulation must have a correlated successful reply, with neither
 *          account nor paymaster requesting aggregation or reporting signature failure.
 * @note All operations share one EntryPoint domain and block. The caller must
 *       authenticate the RPC responses, verify validity windows and assess the
 *       execution order. No transaction submission or admission guarantee.
 */
[[nodiscard]] auto handleMixedAggregatedOpsCalldata(
    std::span<const AggregatorValidationEvidence> groups,
    std::span<const ExecutionSimulationPlan> ordinaryOperations,
    std::span<const rpc::codec::Reply> ordinaryReplies,
    const core::Address& beneficiary,
    const crypto::KeccakProvider& keccak)
    -> std::expected<std::vector<std::uint8_t>, Failure>;

/*!
 * @brief Build simulateHandleOp with a caller-verified release-matched runtime artifact.
 * @details Injects EntryPointSimulations runtime code at the EntryPoint address
 *          through the third eth_call state-override parameter. The signed user
 *          operation is executed in eth_call; state changes are discarded.
 * @note The caller supplies and authenticates the exact artifact hash/version.
 *       The RPC endpoint must support state overrides. The helper ignores
 *       signature errors and does not enforce bundler opcode/storage trace rules.
 */
[[nodiscard]] auto entryPointExecutionSimulationRequest(const LookupPlan& signedOperation,
    const BlockObservation& block, const core::Address& simulationCaller,
    const core::UInt256& gasLimit, const core::Address& target,
    std::span<const std::uint8_t> targetCallData,
    const EntryPointSimulationArtifact& artifact, const crypto::KeccakProvider& keccak)
    -> std::expected<ExecutionSimulationPlan, PreparationFailure>;

/**
 * @brief Decode EntryPointSimulations.ExecutionResult from a correlated eth_call reply.
 * @note targetSuccess/targetResult describe only the optional post-operation target call;
 *       they are not a standalone UserOperation execution-success proof.
 */
[[nodiscard]] auto decodeEntryPointExecutionSimulation(const ExecutionSimulationPlan& plan,
    const rpc::codec::Reply& reply) -> std::expected<ExecutionSimulationResult, Failure>;

/**
 * @brief Decode a simulation and require both validation words to be in range.
 * @param plan Immutable-snapshot simulation plan.
 * @param reply Correlated eth_call reply.
 * @param authenticatedBlock Caller-authenticated chain, height and hash.
 * @param blockTimestamp Caller-authenticated timestamp of that exact block.
 * @return Decoded result, a decode failure, BlockChanged for a different block,
 *         or InvalidValidityRange for either out-of-range validation word.
 * @note The supplied block must match the immutable simulation snapshot.
 *       This is a validity-range check, not signature, aggregator, state-proof
 *       or execution-success verification. The SDK does not authenticate RPCs.
 */
[[nodiscard]] auto decodeEntryPointExecutionSimulation(const ExecutionSimulationPlan& plan,
    const rpc::codec::Reply& reply, const BlockObservation& authenticatedBlock,
    std::uint64_t blockTimestamp) -> std::expected<ExecutionSimulationResult, Failure>;

/** @brief EntryPoint UserOperationEvent execution result recovered from callTracer logs. */
struct ExecutionTraceResult final {
    ReceiptIdentity identity;
    bool success;
    core::UInt256 actualGasCost;
    core::UInt256 actualGasUsed;
};

/**
 * @brief Decode exactly one matching UserOperationEvent from a Geth callTracer response.
 * @note Requires callTracer with withLog=true and stateOverrides support. This is
 *       endpoint-reported trace evidence, not a cryptographic state proof.
 */
[[nodiscard]] auto decodeEntryPointExecutionTrace(const ExecutionSimulationPlan& plan,
    const rpc::codec::Reply& reply) -> std::expected<ExecutionTraceResult, Failure>;

/**
 * @brief Immutable full unsigned wire snapshot and version-bound digest.
 * @note Even fields excluded from the v0.9 digest remain in the reviewed snapshot.
 * A change to any field requires a fresh capture, simulation and approval.
 */
class PreparedOperation final {
public:
    [[nodiscard]] static auto capture(const Domain& domain, const operation::PackedOperation& input,
        const std::optional<core::Address>& delegate, const crypto::KeccakProvider& provider)
        -> std::expected<PreparedOperation, PreparationFailure>;

    PreparedOperation(const PreparedOperation&) noexcept = default;
    auto operator=(const PreparedOperation&) -> PreparedOperation& = delete;

    [[nodiscard]] auto domain() const noexcept -> Domain;
    [[nodiscard]] auto digest() const noexcept -> core::Hash256;
    /** @brief Locally computed receipt identity, captured with the unsigned wire fields.
     * @note Passive identity only; does not imply signing or submission.
     */
    [[nodiscard]] auto receiptIdentity() const noexcept -> ReceiptIdentity;
    [[nodiscard]] auto delegate() const noexcept -> std::optional<core::Address>;
    [[nodiscard]] auto unsignedJson() const -> std::string;
    [[nodiscard]] bool sameCapture(const PreparedOperation& other) const noexcept;

private:
    struct State final {
        Domain domain;
        ReceiptIdentity identity;
        std::optional<core::Address> delegate;
        std::string json;
    };

    explicit PreparedOperation(std::shared_ptr<const State> state) noexcept;
    std::shared_ptr<const State> m_state;
};

/*!
 * @brief Explicit local economic limits for a selected sponsored account.
 * @details Quantities use gas units, wei per gas, and wei respectively.
 *          All three maxima must be nonzero. This is not a service policy,
 *          signing authority, paymaster deposit check or spending approval.
 */
struct SponsorBudget final {
    Domain domain;
    core::Address sender;
    core::Address paymaster;
    core::UInt256 maximumDeclaredGas;
    core::UInt256 maximumFeePerGas;
    core::UInt256 maximumDeclaredGasCost;
};

/*!
 * @brief Exact arithmetic review of the immutable sponsored wire snapshot.
 * @details Excludes token reimbursements, service charges and other costs
 *          outside the declared gas quantities.
 */
struct SponsorExposure final {
    core::UInt256 declaredGas;
    core::UInt256 feePerGas;
    core::UInt256 declaredGasCost;
};

/*!
 * @brief Compare the five declared gas limits and fee cap with local limits.
 * @param prepared Immutable captured operation; borrowed during the call.
 * @param budget Independently selected domain, account, sponsor and ceilings.
 * @return Exact declared gas sum and product, or typed rejection for identity,
 *         invalid limits, overflow or exceeded budget.
 * @note No service contact, authorization, signing, dispatch or total-cost
 *       guarantee. A successful review does not establish sponsorship.
 *       Parsing the owned snapshot may allocate.
 */
[[nodiscard]] auto reviewSponsorBudget(const PreparedOperation& prepared,
    const SponsorBudget& budget) -> std::expected<SponsorExposure, Failure>;

/*!
 * @brief Review a final ERC-7677 response against retained local snapshots.
 * @param requested Immutable sponsored operation sent for final service data.
 * @param candidate Immutable operation captured after replacing sponsor data.
 * @param request Retained final service request generated by sponsorRequest.
 * @param result Caller-correlated successful response from the trusted service.
 * @param expectedContext Exact independently selected JSON context bytes.
 * @param budget Independently selected local gas and fee ceilings.
 * @return Candidate exposure or typed rejection of inconsistent request,
 *         response, operation or budget.
 * @note This conservative profile permits changes only to paymasterData.
 *       Reported gas limits, when present, must equal the requested limits.
 *       A changed limit requires a fresh estimation and review cycle.
 *       Caller authenticates service and transport correlation. No proof of
 *       service policy, sponsorship, signature validity or authorization.
 *       May allocate; no network activity or signing.
 */
[[nodiscard]] auto reviewFinalSponsor(const PreparedOperation& requested,
    const PreparedOperation& candidate, const SponsorRequest& request,
    const rpc::codec::Success& result, std::string_view expectedContext,
    const SponsorBudget& budget) -> std::expected<SponsorExposure, Failure>;

enum class ApprovalDecision {
    Undecided,
    Approve,
    Reject
};

/** @brief Caller-attested successful simulation of this precise capture at one block. */
class SimulationEvidence final {
public:
    [[nodiscard]] static auto record(const PreparedOperation& prepared,
        const BlockObservation& block, SimulationOutcome outcome) noexcept
        -> std::expected<SimulationEvidence, Error>;

    /** @brief Create evidence only from a correlated, decoded EntryPoint simulation. */
    [[nodiscard]] static auto record(const PreparedOperation& prepared,
        const SimulationPlan& plan, const rpc::codec::Reply& reply)
        -> std::expected<SimulationEvidence, Failure>;

    [[nodiscard]] auto prepared() const noexcept -> PreparedOperation;
    [[nodiscard]] auto block() const noexcept -> BlockObservation;

private:
    SimulationEvidence(const PreparedOperation& prepared, const BlockObservation& block) noexcept;
    PreparedOperation m_prepared;
    BlockObservation m_block;
};

/** @brief Explicit local approval; caller authenticates simulation and decision. */
class ApprovedOperation final {
public:
    [[nodiscard]] static auto approve(const PreparedOperation& reviewed,
        const SimulationEvidence& evidence, const BlockObservation& current,
        ApprovalDecision decision) noexcept -> std::expected<ApprovedOperation, Error>;

    [[nodiscard]] auto prepared() const noexcept -> PreparedOperation;
    [[nodiscard]] auto block() const noexcept -> BlockObservation;
    [[nodiscard]] auto checkCurrent(const BlockObservation& current) const noexcept
        -> std::expected<void, Error>;

private:
    explicit ApprovedOperation(const SimulationEvidence& evidence) noexcept;
    SimulationEvidence m_evidence;
};

/** @brief External account-specific signer/verifier failures. */
enum class SignatureProviderError {
    Unavailable,
    Rejected,
    Failed,
    UnknownOutcome
};

/** @brief Account-specific opaque signature provider; no SDK key custody or retries. */
class AccountSigner {
public:
    virtual ~AccountSigner() = default;
    [[nodiscard]] virtual auto sign(const ApprovedOperation& approved)
        -> std::expected<std::vector<std::uint8_t>, SignatureProviderError> = 0;
};

/**
 * @brief Independent account-specific verification policy, not generic EOA recovery.
 * @note Verify the signature for the exact approved snapshot and observed block;
 * provider must authenticate its account implementation and applicable domain.
 */
class AccountVerifier {
public:
    virtual ~AccountVerifier() = default;
    [[nodiscard]] virtual auto verify(const ApprovedOperation& approved,
        std::span<const std::uint8_t> signature) const
        -> std::expected<void, SignatureProviderError> = 0;
};

/**
 * @brief Independently authenticated direct-owner account observation.
 * @note Caller must establish the deployed account's raw-digest ECDSA policy,
 * owner and EntryPoint at this exact block. No code or storage proof is implied.
 */
struct DirectOwnerObservation final {
    /** @brief Chain, EntryPoint and supported raw-digest version. */
    Domain domain;
    /** @brief Block at which account implementation and owner were authenticated. */
    BlockObservation block;
    /** @brief Deployed smart account address. */
    core::Address account;
    /** @brief Independently authenticated ECDSA owner address. */
    core::Address owner;
    /** @brief Runtime Keccak code hash observed at the same canonical block. */
    core::Hash256 runtimeCodeHash{core::Hash256::Bytes{}};
};

/**
 * @brief Same-block read plans for the restricted deployed direct-owner profile.
 * @note Expected identity is local, not inferred from remote results.
 * Caller must retain the plan unchanged and correlate all responses.
 */
struct DirectOwnerReadPlan final {
    DirectOwnerObservation expected;
    core::UInt256 nonce;
    ReadRequest owner;
    ReadRequest entryPoint;
    ReadRequest keyedNonce;
};

/**
 * @brief Prepare canonical block-hash-bound owner, EntryPoint and keyed nonce reads.
 * @note Only existing nondelegated v0.8/v0.9 accounts. The nonce key is the high
 * 192 bits of the captured nonce. No state overrides or network dispatch.
 * Caller authenticates chain, block and the account implementation separately.
 */
[[nodiscard]] auto directOwnerReadRequest(const PreparedOperation& prepared,
    const BlockObservation& block, const core::Address& expectedOwner)
    -> std::expected<DirectOwnerReadPlan, Failure>;

/**
 * @brief Match three correlated eth_call results against the local read plan.
 * @note Requires canonical single ABI words; any mismatch is rejected. These
 * observations do not establish code identity, execution success or approval.
 * Caller independently authenticates the deployed raw-digest ECDSA policy
 * and correlates chain, endpoint and each response to its corresponding request.
 */
[[nodiscard]] auto decodeDirectOwnerRead(const DirectOwnerReadPlan& plan,
    const rpc::codec::Success& owner, const rpc::codec::Success& entryPoint,
    const rpc::codec::Success& keyedNonce) -> std::expected<DirectOwnerObservation, Failure>;

/** @brief Expected runtime identity and block-pinned eth_getCode request. */
struct DirectOwnerCodeReadPlan final {
    DirectOwnerObservation expected;
    core::Hash256 expectedRuntimeCodeHash;
    ReadRequest request;
};

/**
 * @brief Prepare a canonical block-hash-bound runtime-code identity read.
 * @note The expected hash must come from an independently trusted deployment
 *       artifact. eth_getCode is an RPC observation, not a Merkle proof.
 */
[[nodiscard]] auto directOwnerCodeReadRequest(const DirectOwnerObservation& observation,
    const core::Hash256& expectedRuntimeCodeHash)
    -> std::expected<DirectOwnerCodeReadPlan, Failure>;

/**
 * @brief Verify the returned runtime bytes against the trusted Keccak code hash.
 * @note Rejects empty code and code larger than the EVM 24,576-byte limit.
 *       Caller authenticates the RPC endpoint and response correlation.
 */
[[nodiscard]] auto decodeDirectOwnerCodeRead(const DirectOwnerCodeReadPlan& plan,
    const rpc::codec::Success& code, const crypto::KeccakProvider& keccak)
    -> std::expected<DirectOwnerObservation, CodeFailure>;

/**
 * @brief Verify the explicit deployed, direct-owner raw-digest ECDSA profile.
 * @note Restricted to v0.8/v0.9, no factory initialization, delegation,
 * aggregation, contract-owner signature or personal-message prefix.
 * Providers are borrowed and must outlive this verifier; concurrency and
 * provider exceptions follow their contracts. No I/O, signing or state proof.
 */
class DirectOwnerVerifier final : public AccountVerifier {
public:
    /**
     * @brief Retain the caller-authenticated observation and provider references.
     * @param observation Owner and deployed account policy at the approved block.
     * @param recovery Trusted secp256k1 recovery provider.
     * @param keccak Trusted Ethereum Keccak provider.
     */
    DirectOwnerVerifier(DirectOwnerObservation observation,
        std::reference_wrapper<const crypto::RecoveryProvider> recovery,
        std::reference_wrapper<const crypto::KeccakProvider> keccak) noexcept;

    /**
     * @brief Match account, domain and block, then verify a canonical 65-byte signature.
     * @note Accept only r||s||v with v=27/28 and canonical low-S scalars.
     * Return Rejected for mismatched identity or signature, Unavailable or Failed
     * for provider failure. May allocate when inspecting the owned operation snapshot.
     */
    [[nodiscard]] auto verify(const ApprovedOperation& approved,
        std::span<const std::uint8_t> signature) const
        -> std::expected<void, SignatureProviderError> override;

private:
    DirectOwnerObservation m_observation;
    std::reference_wrapper<const crypto::RecoveryProvider> m_recovery;
    std::reference_wrapper<const crypto::KeccakProvider> m_keccak;
};

using SigningFailure = std::variant<Error, SignatureProviderError>;

/** @brief Explicit submission plan. Constructing it does not send or retry. */
struct SubmissionRequest final {
    std::string_view method;
    std::string params;
    core::Hash256 expectedHash;
};

/** @brief Exact signed operation after caller-selected account verification. */
class SignedOperation final {
public:
    /**
     * @brief Check approved block, call signer once, verify opaque signature once.
     * @note Provider exceptions may propagate; never retry uncertain signing outcomes.
     */
    [[nodiscard]] static auto request(const ApprovedOperation& approved,
        const BlockObservation& current, AccountSigner& signer, const AccountVerifier& verifier)
        -> std::expected<SignedOperation, SigningFailure>;

    /** @brief Produce the send plan only for the still-current approved observation. */
    [[nodiscard]] auto submission(const BlockObservation& current) const
        -> std::expected<SubmissionRequest, Error>;

    /** @brief Produce the exact locally signed by-hash recovery/observation plan. */
    [[nodiscard]] auto lookup() const -> LookupPlan;

    /**
     * @brief Return the immutable signed operation's passive receipt identity.
     * @return Owning chain, digest, EntryPoint, account, full nonce and sponsor values.
     * @note Use to reserve a durable journal record before external dispatch and
     * to correlate receipts after restart. This accessor performs no I/O,
     * grants no authorization and does not itself reserve or submit anything.
     */
    [[nodiscard]] auto receiptIdentity() const noexcept -> ReceiptIdentity;

private:
    SignedOperation(const ApprovedOperation& approved, std::string signedJson);
    ApprovedOperation m_approved;
    std::string m_signedJson;
};

/** @brief Accept only the locally computed hash from a correlated send response.
 * @note A matching returned hash is not admission, inclusion or execution proof.
 */
[[nodiscard]] auto decodeSubmission(const SubmissionRequest& request,
    const rpc::codec::Success& result) -> std::expected<core::Hash256, Failure>;

}
