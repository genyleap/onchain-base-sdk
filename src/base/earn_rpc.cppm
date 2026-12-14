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
    InvalidWord
};

using Failure = std::variant<
    Error,
    VaultReadFailure,
    evm::events::rpc::Failure,
    onchain::rpc::client::Failure,
    onchain::rpc::codec::RemoteError>;

using Observation = std::variant<VaultChainObservation, VaultComparison>;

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
 * One absolute deadline and cancellation, no retries, writes or wallet actions.
 */
class VaultReadSession final {
public:
    [[nodiscard]] static auto create(
        onchain::rpc::client::Client& client,
        const VaultPolicy& policy,
        const base::finality::BlockPosition& block,
        transport::Options options)
        -> std::expected<std::unique_ptr<VaultReadSession>, VaultReadFailure>;

    /** @brief Validate the associated API response before any I/O, then compare at completion. */
    [[nodiscard]] static auto createComparison(
        onchain::rpc::client::Client& client,
        std::uint16_t status,
        std::string_view body,
        const VaultPolicy& policy,
        const base::finality::BlockPosition& block,
        transport::Options options)
        -> std::expected<std::unique_ptr<VaultReadSession>, VaultReadFailure>;

    VaultReadSession(const VaultReadSession&) = delete;
    auto operator=(const VaultReadSession&) -> VaultReadSession& = delete;

    [[nodiscard]] auto advance() -> std::expected<std::optional<Observation>, Failure>;
    [[nodiscard]] auto phase() const noexcept -> Phase;

private:
    struct Pending final {
        std::optional<onchain::rpc::client::Result> result;
    };

    using Result = std::expected<std::optional<Observation>, Failure>;

    VaultReadSession(
        onchain::rpc::client::Client& client,
        const VaultPolicy& policy,
        VaultReadPlan plan,
        transport::Options options);

    [[nodiscard]] auto dispatch(std::string_view method, std::string_view params, Phase next)
        -> Result;
    [[nodiscard]] auto readHeader(Phase next) -> Result;
    [[nodiscard]] auto readCall() -> Result;
    [[nodiscard]] auto finish() -> Result;

    onchain::rpc::client::Client& m_client;
    std::string m_id;
    VaultPolicy m_policy;
    VaultReadPlan m_plan;
    transport::Options m_options;
    std::optional<std::string> m_body{};
    std::uint16_t m_status{};
    Phase m_phase{Phase::Ready};
    std::shared_ptr<Pending> m_pending{};
    std::optional<evm::events::BlockHeader> m_header{};
    std::array<core::Hash256::Bytes, 6> m_words{};
    std::size_t m_index{};
};

}
