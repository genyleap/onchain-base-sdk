module;

#include <array>
#include <cstddef>
#include <expected>
#include <memory>
#include <optional>
#include <string_view>
#include <variant>

export module onchain.base.finality.rpc;

import onchain.core;
import onchain.evm.events;
import onchain.evm.events.rpc;
import onchain.base.finality;
import onchain.rpc.client;
import onchain.rpc.codec;
import onchain.transport;

export namespace onchain::base::finality::rpc {

enum class Error {
    InvalidState,
    InvalidChainReply,
    ChainMismatch,
    InconsistentAncestry,
    ChangedHead,
    ChangedCandidate
};

using Failure = std::variant<Error, finality::Error, evm::events::rpc::Failure,
    onchain::rpc::client::Failure, onchain::rpc::codec::RemoteError>;

struct Observation final {
    Heads heads;
    BlockPosition candidate;
    std::optional<BlockPosition> canonicalAtHeight;
    Status status;
};

enum class Phase {
    Ready,
    ChainPending,
    FinalizedPending,
    SafePending,
    UnsafePending,
    CandidatePending,
    RecheckPending,
    CandidateRecheckPending,
    Complete,
    Failed
};

/** @brief Bounded provider-attested finality read, not an atomic consensus snapshot.
 * @note Read finalized/safe/latest in that order, optionally read candidate height,
 * then recheck each captured head and any historical candidate by height. Adjacent parent links are checked;
 * non-adjacent ancestry and provider truth remain caller trust assumptions.
 * At most nine read-only requests, one per advance, no fallback or retries.
 * Borrow Client exclusively; serialize callbacks/advance and drain accepted I/O
 * even after destruction. Use a single absolute deadline and cancellation token.
 */
class ReadSession final {
public:
    ReadSession(onchain::rpc::client::Client& client, BlockPosition candidate,
                transport::Options options) noexcept;

    ReadSession(const ReadSession&) = delete;
    auto operator=(const ReadSession&) -> ReadSession& = delete;

    [[nodiscard]] auto advance() -> std::expected<std::optional<Observation>, Failure>;
    [[nodiscard]] auto phase() const noexcept -> Phase;

private:
    struct Pending final {
        std::optional<onchain::rpc::client::Result> result;
    };

    using Result = std::expected<std::optional<Observation>, Failure>;
    [[nodiscard]] auto dispatch(std::string_view method, std::string_view params, Phase next)
        -> Result;
    [[nodiscard]] auto recheck() -> Result;
    [[nodiscard]] auto finish() -> Result;

    onchain::rpc::client::Client& m_client;
    BlockPosition m_candidate;
    transport::Options m_options;
    Phase m_phase{Phase::Ready};
    std::shared_ptr<Pending> m_pending{};
    std::array<std::optional<evm::events::BlockHeader>, 3> m_heads{};
    std::optional<evm::events::BlockHeader> m_canonical{};
    std::size_t m_recheck{};
};

}
