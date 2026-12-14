module;

#include <cstdint>
#include <expected>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <variant>

export module onchain.identity.verify.rpc;

import onchain.core;
import onchain.identity.verify;
import onchain.evm.contract;
import onchain.base.finality;
import onchain.evm.events;
import onchain.evm.events.rpc;
import onchain.rpc.client;
import onchain.rpc.codec;
import onchain.transport;

export namespace onchain::identity::verify::rpc {

enum class Error {
    InvalidState,
    InvalidChainReply,
    ChainMismatch,
    InvalidTimestamp,
    ChangedHead,
    InvalidResult,
    ClockRollback,
    InconsistentAncestry
};

using Failure = std::variant<
    Error,
    RegistryFailure,
    evm::events::rpc::Failure,
    onchain::rpc::client::Failure,
    onchain::rpc::codec::RemoteError>;

enum class Phase {
    Ready,
    ChainPending,
    HeadPending,
    CallPending,
    RecheckPending,
    Complete,
    Failed,
    FinalizedPending,
    SafePending
};

/** @brief Independently selected registry context, before acquiring provider heads. */
struct CurrentRegistryPolicy final {
    OnchainInspectionPolicy response;
    evm::contract::Target registry;
    core::Address consumer;
    core::Address wallet;
    std::uint64_t maximumBlockAgeSeconds;
};

/**
 * @brief Acquire a correlated registry observation at a caller-selected current head.
 * @note Four read-only requests with create, six with createCurrent.
 * Exact chain, latest header before and after
 * EIP-1898 eth_call, unchanged block timestamp and fresh caller time at completion.
 * Caller authenticates registry deployment, response association, clock, coherent
 * safe/finalized ancestry and RPC provider. No independent consensus proof.
 * Own response and policy; borrow client exclusively; serialize advance/callbacks
 * and drain accepted I/O after destruction. One deadline/cancellation, no retries.
 * No signing, credentials, dispatch of writes or authorization.
 */
class RegistryReadSession final {
public:
    /** @brief Validate and copy all inputs except client before any RPC. */
    [[nodiscard]] static auto create(
        onchain::rpc::client::Client& client,
        std::uint16_t status,
        std::string_view body,
        const RegistryPolicy& policy,
        const base::finality::Heads& heads,
        transport::Options options)
        -> std::expected<std::unique_ptr<RegistryReadSession>, RegistryFailure>;

    /**
     * @brief Acquire finalized, safe and latest heads before the registry call.
     * @note Validate independent context and response envelope before I/O;
     * verify the complete ABI profile, block freshness and coherent head
     * identities/adjacent parent links before sending the attestation.
     * Non-adjacent ancestry and provider authenticity remain caller-owned.
     * A changed latest header at the final recheck fails closed.
     */
    [[nodiscard]] static auto createCurrent(
        onchain::rpc::client::Client& client,
        std::uint16_t status,
        std::string_view body,
        const CurrentRegistryPolicy& policy,
        transport::Options options)
        -> std::expected<std::unique_ptr<RegistryReadSession>, RegistryFailure>;

    RegistryReadSession(const RegistryReadSession&) = delete;
    auto operator=(const RegistryReadSession&) -> RegistryReadSession& = delete;

    /** @brief Supply authoritative nondecreasing Unix seconds on every advance. */
    [[nodiscard]] auto advance(std::uint64_t nowUnixSeconds)
        -> std::expected<std::optional<RegistryObservation>, Failure>;

    [[nodiscard]] auto phase() const noexcept -> Phase;

private:
    struct Pending final {
        std::optional<onchain::rpc::client::Result> result;
    };

    using Result = std::expected<std::optional<RegistryObservation>, Failure>;

    RegistryReadSession(
        onchain::rpc::client::Client& client,
        std::uint16_t status,
        std::string body,
        RegistryPolicy policy,
        base::finality::Heads heads,
        std::optional<RegistryRead> read,
        transport::Options options) noexcept;

    [[nodiscard]] auto dispatch(std::string_view method, std::string_view params, Phase next)
        -> Result;

    onchain::rpc::client::Client& m_client;
    std::uint16_t m_status;
    std::string m_body;
    RegistryPolicy m_policy;
    base::finality::Heads m_heads;
    std::optional<RegistryRead> m_read;
    transport::Options m_options;
    Phase m_phase{Phase::Ready};
    std::shared_ptr<Pending> m_pending{};
    std::optional<evm::events::BlockHeader> m_finalized{};
    std::optional<evm::events::BlockHeader> m_safe{};
    std::optional<evm::events::BlockHeader> m_header{};
    std::optional<core::Hash256> m_word{};
};

}
