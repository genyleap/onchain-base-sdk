module;

#include <cstdint>
#include <expected>
#include <span>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

export module onchain.evm.account.bundler;

import onchain.core;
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
    InvalidSponsorData
};

/** @brief Bounded JSON or typed projection failure. */
using Failure = std::variant<Error, encoding::json::Error>;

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

}
