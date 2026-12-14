module;

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <memory>
#include <optional>
#include <string_view>
#include <variant>

export module onchain.base.stocks.rpc;

import onchain.core;
import onchain.base.stocks;
import onchain.base.finality;
import onchain.evm.events;
import onchain.evm.events.rpc;
import onchain.rpc.client;
import onchain.rpc.codec;
import onchain.transport;

export namespace onchain::base::stocks::rpc {

/** @brief Session protocol errors, distinct from service and transport errors. */
enum class Error {
    InvalidState,
    InvalidChainReply,
    ChainMismatch,
    ChangedBlock,
    InvalidWord
};

using Failure = std::variant<
    Error,
    SupplyReadFailure,
    evm::events::rpc::Failure,
    onchain::rpc::client::Failure,
    onchain::rpc::codec::RemoteError>;

using Observation = std::variant<SupplyChainObservation, SupplyComparison>;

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
 * @brief Acquire two ERC-20 supply values at an explicit Base block.
 * @note Five sequential read-only requests: chain, header, two canonical
 * block-hash calls and unchanged header recheck. Caller authenticates
 * deployment, provider, selected block and associated service response.
 * No independent finality or freshness proof. Own policy and decoded
 * comparison input; borrow client exclusively. Serialize advances and
 * callbacks, and drain accepted I/O after failure or destruction.
 * One deadline and cancellation; no retries, signing or transactions.
 */
class SupplyReadSession final {
public:
    [[nodiscard]] static auto create(
        onchain::rpc::client::Client& client,
        const SupplyReadPolicy& policy,
        const base::finality::BlockPosition& block,
        transport::Options options)
        -> std::expected<std::unique_ptr<SupplyReadSession>, SupplyReadFailure>;

    /** @brief Decode and scale the associated API response before any I/O. */
    [[nodiscard]] static auto createComparison(
        onchain::rpc::client::Client& client,
        std::uint16_t status,
        std::string_view body,
        const SupplyReadPolicy& policy,
        const base::finality::BlockPosition& block,
        transport::Options options)
        -> std::expected<std::unique_ptr<SupplyReadSession>, SupplyReadFailure>;

    SupplyReadSession(const SupplyReadSession&) = delete;
    auto operator=(const SupplyReadSession&) -> SupplyReadSession& = delete;

    [[nodiscard]] auto advance() -> std::expected<std::optional<Observation>, Failure>;
    [[nodiscard]] Phase phase() const noexcept;

private:
    struct Pending final {
        std::optional<onchain::rpc::client::Result> result;
    };

    struct Reported final {
        TotalSupply supply;
        core::UInt256 atomic;
    };

    using Result = std::expected<std::optional<Observation>, Failure>;

    SupplyReadSession(
        onchain::rpc::client::Client& client,
        SupplyReadPolicy policy,
        SupplyReadPlan plan,
        transport::Options options);

    [[nodiscard]] auto dispatch(std::string_view method, std::string_view params, Phase next)
        -> Result;
    [[nodiscard]] auto readHeader(Phase next) -> Result;
    [[nodiscard]] auto readCall() -> Result;
    [[nodiscard]] auto finish() -> Result;

    onchain::rpc::client::Client& m_client;
    SupplyReadPolicy m_policy;
    SupplyReadPlan m_plan;
    transport::Options m_options;
    std::optional<Reported> m_reported{};
    Phase m_phase{Phase::Ready};
    std::shared_ptr<Pending> m_pending{};
    std::optional<evm::events::BlockHeader> m_header{};
    std::array<core::Hash256::Bytes, 2> m_words{};
    std::size_t m_index{};
};

}
