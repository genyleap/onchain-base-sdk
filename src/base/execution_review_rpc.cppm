module;

#include <cstdint>
#include <expected>
#include <memory>
#include <optional>
#include <span>
#include <string_view>
#include <variant>

export module onchain.base.execution_review.rpc;

import onchain.core;
import onchain.base.execution_review;
import onchain.base.gas_price_oracle;
import onchain.base.gas_price_oracle.rpc;
import onchain.evm.transaction.signing;
import onchain.evm.transaction.rpc;
import onchain.rpc.client;
import onchain.rpc.codec;
import onchain.transport;

export namespace onchain::base::execution_review::rpc {

namespace signing = evm::transaction::signing;
namespace oracle = gas_price_oracle;
namespace txrpc = evm::transaction::rpc;

/** @brief Provider-attested account state and fee context at one block. */
struct AccountObservation final {
    signing::BlockObservation block;
    core::Address sender;
    std::uint64_t nonce;
    core::UInt256 balanceWei;
    std::uint64_t timestampSeconds;
    core::UInt256 baseFeePerGas;
};

enum class Error {
    InvalidState,
    InvalidIdentity,
    InvalidReply,
    NoncanonicalBlock,
    EvidenceMismatch,
    FeeBudgetExceeded
};

using ReadFailure = std::variant<Error, onchain::rpc::client::Failure, onchain::rpc::codec::RemoteError,
    onchain::rpc::codec::Error>;

enum class Phase {
    Ready,
    ChainPending,
    BalancePending,
    NoncePending,
    HeaderPending,
    Complete,
    Failed
};

/** @brief Read-only account query with chain check, canonical hash-pinned
 * balance/nonce reads and final height/hash/header projection.
 * @note Caller serializes advances and callbacks and keeps Client/transport
 * alive; drain accepted I/O even after destruction. No retries or latest
 * fallback. Provider observations are not independent proofs.
 */
class AccountReadSession final {
public:
    [[nodiscard]] static auto create(onchain::rpc::client::Client& client, signing::BlockObservation block,
        core::Address sender,
        transport::Options options) -> std::expected<std::unique_ptr<AccountReadSession>, Error>;

    AccountReadSession(const AccountReadSession&) = delete;
    auto operator=(const AccountReadSession&) -> AccountReadSession& = delete;

    [[nodiscard]] auto advance() -> std::expected<std::optional<AccountObservation>, ReadFailure>;
    [[nodiscard]] auto phase() const noexcept -> Phase;

private:
    struct Pending final {
        std::optional<onchain::rpc::client::Result> result;
    };

    AccountReadSession(onchain::rpc::client::Client& client, signing::BlockObservation block,
        core::Address sender, transport::Options options) noexcept;

    [[nodiscard]] auto dispatch(std::string_view method, std::string_view params,
        Phase next) -> std::expected<std::optional<AccountObservation>, ReadFailure>;

    onchain::rpc::client::Client& m_client;
    signing::BlockObservation m_block;
    core::Address m_sender;
    transport::Options m_options;
    Phase m_phase{Phase::Ready};
    std::shared_ptr<Pending> m_pending{};
    core::UInt256 m_balance{};
    std::uint64_t m_nonce{};
};

/** @brief Explicit externally authenticated gas estimate and gross token effects.
 * @note eth_call does not establish these effects or an estimated gas amount.
 * Caller inspects simulation output, qualifies token semantics and attests
 * the estimate and effects for the exact transaction and block.
 */
struct SupplementalEvidence final {
    signing::SimulationEvidence simulation;
    std::uint64_t estimatedGas;
    std::span<const AssetEffect> effects;
};

using CaptureFailure = std::variant<Error, execution_review::Failure, oracle::Failure>;

/** @brief Correlate existing read-only simulation/oracle results and account
 * state into an immutable economic review. No approval or transaction dispatch.
 * @note Requires the exact L1Fee(preimage) and OperatorFee(estimatedGas)
 * observations from the same block and explicit Isthmus oracle API profile.
 * Computes the effective price at the observed base fee, not a future quote.
 * Caller authenticates provenance and completeness of all evidence, including
 * actual call semantics and effects; no independent consensus or trace proof.
 */
[[nodiscard]] auto capture(const Terms& terms, const txrpc::SimulationResult& simulated,
    const AccountObservation& account, const oracle::rpc::Observation& l1,
    const oracle::rpc::Observation& operatorFee, const SupplementalEvidence& supplemental,
    std::uint64_t now) -> std::expected<Review, CaptureFailure>;

}
