module;

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <variant>

export module onchain.base.earn.rpc;

import onchain.core;
import onchain.base.earn;
import onchain.base.finality;
import onchain.evm.contract;
import onchain.evm.events;
import onchain.evm.events.rpc;
import onchain.rpc.client;
import onchain.rpc.codec;
import onchain.transport;

export namespace onchain::base::earn::rpc {

enum class Error {
    InvalidState,
    InvalidChainReply,
    ChainMismatch,
    ChangedBlock,
    InvalidWord,
    InconsistentPosition
};

using Failure = std::variant<Error, VaultReadFailure, evm::events::rpc::Failure,
    onchain::rpc::client::Failure, onchain::rpc::codec::RemoteError>;

/** @brief Gross share conversion at the same observed block as the vault data. */
struct PositionChainObservation final {
    VaultChainObservation vault;
    core::Address wallet;
    core::UInt256 shares;
    core::UInt256 convertedAssets;
};

/** @brief Reported position alongside independent chain values, not net proceeds. */
struct PositionComparison final {
    PositionObservation reported;
    PositionChainObservation chain;
    ValueComparison shares;
    ValueComparison grossAssets;
};

using Observation = std::variant<VaultChainObservation, VaultComparison, PositionChainObservation,
    PositionComparison, QueueChainObservation, QueueComparison>;

enum class Phase {
    Ready,
    ChainPending,
    HeaderPending,
    CallPending,
    RecheckPending,
    Complete,
    Failed
};

/**
 * @brief Read six Morpho vault values at an explicitly selected Base block.
 * @note At most nine sequential read-only requests: chain, header by height,
 * six canonical block-hash calls, unchanged header recheck. Caller authenticates
 * deployment, provider and chosen block; no independent finality proof or
 * freshness guarantee. Comparison with an HTTP response is not simultaneous.
 * Own policy and optional API response. Borrow client exclusively; serialize
 * advances/callbacks and drain accepted I/O even after failure or destruction.
 * Position mode adds balanceOf(wallet) and convertToAssets(balance), for at most
 * eleven reads. Queue mode instead uses seven Upshift EVM-2 configuration
 * calls (ten requests total) and never reads a wallet position.
 * The wallet is an independently selected public address, not a
 * signer or authenticated account. Gross conversion is not net redemption.
 * One absolute deadline and cancellation, no retries, writes or wallet actions.
 */
class VaultReadSession final {
public:
    [[nodiscard]] static std::expected<std::unique_ptr<VaultReadSession>, VaultReadFailure> create(
        onchain::rpc::client::Client& client, const VaultPolicy& policy,
        const base::finality::BlockPosition& block, transport::Options options);

    /** @brief Validate the associated API response before any I/O, then compare at completion. */
    [[nodiscard]] static std::expected<std::unique_ptr<VaultReadSession>, VaultReadFailure> createComparison(
        onchain::rpc::client::Client& client, std::uint16_t status, std::string_view body,
        const VaultPolicy& policy, const base::finality::BlockPosition& block, transport::Options options);

    /** @brief Acquire same-block vault data and the selected wallet's gross position. */
    [[nodiscard]] static std::expected<std::unique_ptr<VaultReadSession>, VaultReadFailure> createPosition(
        onchain::rpc::client::Client& client, const core::Address& wallet, const VaultPolicy& policy,
        const base::finality::BlockPosition& block, transport::Options options);

    /** @brief Validate and own a reported position, then compare gross amounts. */
    [[nodiscard]] static std::expected<std::unique_ptr<VaultReadSession>, VaultReadFailure> createPositionComparison(
        onchain::rpc::client::Client& client, std::uint16_t status, std::string_view body,
        const core::Address& wallet, const VaultPolicy& policy, const base::finality::BlockPosition& block,
        transport::Options options);

    /** @brief Acquire seven queue configuration values at a selected block. */
    [[nodiscard]] static std::expected<std::unique_ptr<VaultReadSession>, VaultReadFailure> createQueue(
        onchain::rpc::client::Client& client, const VaultPolicy& policy,
        const base::finality::BlockPosition& block, transport::Options options);

    /** @brief Validate and own the associated Get Vault response before I/O. */
    [[nodiscard]] static std::expected<std::unique_ptr<VaultReadSession>, VaultReadFailure> createQueueComparison(
        onchain::rpc::client::Client& client, std::uint16_t status, std::string_view body,
        const VaultPolicy& policy, const base::finality::BlockPosition& block, transport::Options options);

    VaultReadSession(const VaultReadSession&) = delete;
    VaultReadSession& operator=(const VaultReadSession&) = delete;

    [[nodiscard]] std::expected<std::optional<Observation>, Failure> advance();
    [[nodiscard]] Phase phase() const noexcept;

private:
    struct Pending final {
        std::optional<onchain::rpc::client::Result> result;
    };

    using Result = std::expected<std::optional<Observation>, Failure>;

    using Plan = std::variant<VaultReadPlan, QueueReadPlan>;

    VaultReadSession(onchain::rpc::client::Client& client, const VaultPolicy& policy, Plan plan,
        transport::Options options);

    [[nodiscard]] Result dispatch(std::string_view method, std::string_view params, Phase next);
    [[nodiscard]] const base::finality::BlockPosition& selectedBlock() const noexcept;
    [[nodiscard]] std::size_t readCount() const noexcept;
    [[nodiscard]] Result finishQueue(const QueueReadPlan& plan);
    [[nodiscard]] Result readHeader(Phase next);
    [[nodiscard]] Result readCall();
    [[nodiscard]] Result finish();
    [[nodiscard]] Result readPosition();

    onchain::rpc::client::Client& m_client;
    std::string m_id;
    VaultPolicy m_policy;
    Plan m_plan;
    transport::Options m_options;
    std::optional<std::string> m_body{};
    std::uint16_t m_status{};
    Phase m_phase{Phase::Ready};
    std::shared_ptr<Pending> m_pending{};
    std::optional<evm::events::BlockHeader> m_header{};
    std::array<core::Hash256::Bytes, 7> m_words{};
    std::size_t m_index{};
    std::optional<core::Address> m_wallet{};
    std::optional<PositionObservation> m_reportedPosition{};
    std::optional<evm::contract::Call> m_positionCall{};
    std::optional<core::UInt256> m_shares{};
    std::optional<core::UInt256> m_convertedAssets{};
};

}
