module;

#include <array>
#include <chrono>
#include <expected>
#include <memory>
#include <optional>
#include <string_view>
#include <variant>

export module onchain.identity.siwe.account.rpc;

import onchain.core;
import onchain.identity.siwe.account;
import onchain.base.finality;
import onchain.evm.events;
import onchain.evm.events.rpc;
import onchain.rpc.client;
import onchain.rpc.codec;
import onchain.transport;

export namespace onchain::identity::siwe::account::rpc {

/** @brief Provider-attested empty-code snapshot, not an identity or eligibility proof. */
struct Evidence final {
    core::Address address;
    base::finality::Heads heads;
    std::chrono::sys_seconds blockTime;

    /** @brief Borrow-free view of the accepted exact empty-code value. */
    [[nodiscard]] auto observation() const noexcept -> account::Observation;
};

enum class Error {
    InvalidState,
    InvalidAccount,
    InvalidChainReply,
    ChainMismatch,
    InvalidTimestamp,
    InconsistentAncestry,
    InvalidCode,
    ChangedHead
};

using Failure = std::variant<
    Error,
    base::finality::Error,
    evm::events::rpc::Failure,
    onchain::rpc::client::Failure,
    onchain::rpc::codec::RemoteError>;

enum class Phase {
    Ready,
    ChainPending,
    FinalizedPending,
    SafePending,
    LatestPending,
    CodePending,
    RecheckPending,
    Complete,
    Failed
};

/**
 * @brief Acquire bounded current-head empty-code evidence from a caller-selected RPC client.
 * @note Six read-only requests, one absolute deadline/cancellation; no retries or
 * writes. Require exact chain, coherent head identities, adjacent parent links,
 * EIP-1898 code request and unchanged latest header/time at recheck. Sequential
 * reads are not an atomic snapshot; caller authenticates provider and ancestry.
 * Borrow client exclusively, serialize advances and callbacks, drain accepted I/O
 * after destruction. Evidence may be stale immediately. No signature verification,
 * nonce consumption or session issuance.
 */
class ReadSession final {
public:
    ReadSession(
        onchain::rpc::client::Client& client,
        core::UInt256 chain,
        core::Address address,
        transport::Options options) noexcept;
    ReadSession(const ReadSession&) = delete;
    auto operator=(const ReadSession&) -> ReadSession& = delete;

    [[nodiscard]] auto advance() -> std::expected<std::optional<Evidence>, Failure>;
    [[nodiscard]] auto phase() const noexcept -> Phase;

private:
    struct Pending final {
        std::optional<onchain::rpc::client::Result> result;
    };

    using Result = std::expected<std::optional<Evidence>, Failure>;
    [[nodiscard]] auto dispatch(std::string_view method, std::string_view params, Phase next)
        -> Result;

    onchain::rpc::client::Client& m_client;
    core::UInt256 m_chain;
    core::Address m_address;
    transport::Options m_options;
    Phase m_phase{Phase::Ready};
    std::shared_ptr<Pending> m_pending{};
    std::array<std::optional<evm::events::BlockHeader>, 3> m_heads{};
    std::chrono::sys_seconds m_time{};
};

}
