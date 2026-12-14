module;

#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

export module onchain.evm.account.bundler;

import onchain.core;
import onchain.rpc.codec;
import onchain.encoding.json;

export namespace onchain::evm::account::bundler {

/** @brief Local request or response failure, distinct from remote RPC errors. */
enum class Error {
    InvalidIdentity,
    InvalidResult,
    IdentityMismatch,
    DuplicateEntryPoint,
    EntryPointLimit,
    InvalidQuantity,
    InvalidBundleStatus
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

}
