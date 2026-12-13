module;

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <string_view>
#include <variant>
#include <vector>

export module onchain.payment.x402.settlement;

import onchain.core;
import onchain.encoding.json;
import onchain.evm.events;
import onchain.base.finality;
import onchain.payment.x402.json;
import onchain.payment.x402.verification;

export namespace onchain::payment::x402::settlement {

inline constexpr std::size_t maximumObservations{128};

/** @brief Caller-attested decoded ERC-20 Transfer event. */
struct Transfer final {
    core::Address from;
    core::Address to;
    core::UInt256 amount;
};

/** @brief Caller-attested decoded EIP-3009 AuthorizationUsed event. */
struct AuthorizationUsed final {
    core::Address authorizer;
    core::Hash256 nonce;
};

/** @brief One decoded, mined, non-removed event from the receipt. */
struct Event final {
    evm::events::LogPosition position;
    core::Address emitter;
    std::variant<Transfer, AuthorizationUsed> value;
};

/** @brief Borrowed coherent receipt observation, not inclusion proof.
 * @note Caller authenticates the complete receipt, block time, successful
 * execution status, non-removed logs and ABI decoding. Include all Transfer
 * and AuthorizationUsed events from the selected token in receipt order.
 * The span and its storage must remain valid throughout reconciliation.
 */
struct Receipt final {
    evm::events::BlockPosition block;
    core::Hash256 transaction;
    std::uint64_t blockUnixSeconds;
    bool succeeded;
    std::span<const Event> events;
};

/** @brief Owning decoded receipt; passive observations, not inclusion proof.
 * @note Views borrow this object's event storage; invalidated by mutation,
 * move or destruction. Caller authenticates the correlated RPC results.
 */
struct ReceiptObservation final {
    evm::events::BlockPosition block;
    core::Hash256 transaction;
    std::uint64_t blockUnixSeconds;
    bool succeeded;
    std::vector<Event> events;

    [[nodiscard]] auto view() const & noexcept -> Receipt;
    auto view() const && -> Receipt = delete;
};

enum class DecodeError {
    InvalidExpectation,
    InvalidReceipt,
    InvalidBlock,
    IdentityMismatch,
    LogLimit,
    InvalidLog,
    InvalidEvent
};

using DecodeFailure = std::variant<DecodeError, encoding::json::Error>;

/** @brief Decode complete, already correlated receipt and block result JSON.
 * @note Only Base chain identities; expected transaction and token must be
 * nonzero. Null receipt yields absence without interpreting block JSON.
 * Require matching independent block hash/number and canonical timestamp.
 * Bound all receipt logs to maximumObservations, validate identities and
 * order, reject removed logs, and project the selected token's Transfer and
 * AuthorizationUsed topics using canonical ABI words. Other logs are ignored
 * after structural validation. No RPC request, network or finality proof.
 * Inputs are borrowed only during the call; output owns events. Allocation
 * failure may propagate. Caller authenticates chain, token and completeness.
 */
[[nodiscard]] auto decodeReceipt(
    std::string_view receiptJson, std::string_view blockJson,
    const core::UInt256& chainId, const core::Hash256& expectedTransaction,
    const core::Address& token)
    -> std::expected<std::optional<ReceiptObservation>, DecodeFailure>;

enum class EvidenceStatus {
    Unobserved,
    Reverted,
    Incomplete,
    Matched
};

/** @brief Independent claims with owning chain, transaction and observed block identities.
 * @note Transaction is absent only if absent from the report; block is absent
 * when no receipt was observed. A noncanonical block identity is retained.
 * Not a settlement or retry authorization.
 */
struct Result final {
    json::SettlementStatus reported{json::SettlementStatus::ReportedFailure};
    EvidenceStatus evidence{EvidenceStatus::Unobserved};
    base::finality::Status finality{base::finality::Status::Unknown};
    core::UInt256 chainId{};
    std::optional<core::Hash256> transaction{};
    std::optional<evm::events::BlockPosition> block{};
};

enum class Error {
    ReportMismatch,
    ReceiptMismatch,
    InvalidReceipt,
    EventLimit,
    InvalidEvent,
    AmbiguousEvents,
    TransferMismatch,
    AuthorizationMismatch
};

using Failure = std::variant<Error, base::finality::Error>;

/** @brief Reconcile a historical verified intent against independent evidence.
 * @note Does not recheck current approval: settlement may be observed after
 * expiration or nonce consumption. Success requires exactly one matching
 * transfer and one matching AuthorizationUsed from the selected token, in
 * a successful receipt within the authorization window after the reviewed
 * block. Additional selected-token events of either type are ambiguous.
 * Finality is classified separately from event matching. Caller authenticates
 * receipt, token semantics and coherent heads/canonical identity; no raw
 * log decoding, chain query, consensus proof, delivery or retry authority.
 * Borrows inputs synchronously; returns value-only data. May allocate when
 * copying the immutable review.
 */
[[nodiscard]] auto reconcile(
    const verification::VerifiedAuthorization& verified,
    const json::SettlementReport& report, const std::optional<Receipt>& receipt,
    const base::finality::Heads& heads,
    const std::optional<evm::events::BlockPosition>& canonicalAtHeight = std::nullopt)
    -> std::expected<Result, Failure>;

}
