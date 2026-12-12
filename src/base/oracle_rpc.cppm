module;

#include <cstdint>
#include <expected>
#include <memory>
#include <optional>
#include <span>
#include <string_view>
#include <variant>

export module onchain.base.gas_price_oracle.rpc;

import onchain.core;
import onchain.evm.contract;
import onchain.base.gas_price_oracle;
import onchain.rpc.client;
import onchain.rpc.codec;
import onchain.transport;

export namespace onchain::base::gas_price_oracle::rpc {

struct L1Fee final {
    std::span<const std::uint8_t> unsignedTransaction;
};
struct L1UpperBound final {
    core::UInt256 unsignedSize;
};
struct OperatorFee final {
    core::UInt256 gas;
};
using Query = std::variant<L1Fee, L1UpperBound, OperatorFee>;

/** @brief Caller-selected exact block identity; verified against provider at completion. */
struct Block final {
    core::UInt256 number;
    core::Hash256 hash;
};

struct Observation final {
    evm::contract::Call call;
    Profile profile;
    Block block;
    core::UInt256 fee;
};

enum class Error {
    InvalidState,
    InvalidChainReply,
    ChainMismatch,
    InvalidFeeReply,
    InvalidHeader,
    NoncanonicalBlock
};

using ReadFailure = std::variant<
    Error, gas_price_oracle::Failure, onchain::rpc::client::Failure,
    onchain::rpc::codec::RemoteError, onchain::rpc::codec::Error>;

enum class Phase {
    Ready,
    ChainPending,
    CallPending,
    HeaderPending,
    Complete,
    Failed
};

/** @brief One read-only oracle query with chain check, EIP-1898 call and height recheck.
 * @note Borrow Client exclusively; serialize callbacks and advances, drain accepted
 * I/O even after destruction. The caller supplies chain, capability profile and
 * block identity. The result attests only a provider observation, not independent
 * finality or authenticity. No fallback, retry, signing, submission or partial result.
 */
class ReadSession final {
public:
    [[nodiscard]] static auto create(
        onchain::rpc::client::Client& client, const core::UInt256& chain,
        Profile profile, Block block, const Query& query, transport::Options options)
        -> std::expected<std::unique_ptr<ReadSession>, gas_price_oracle::Failure>;

    ReadSession(const ReadSession&) = delete;
    auto operator=(const ReadSession&) -> ReadSession& = delete;

    [[nodiscard]] auto advance() -> std::expected<std::optional<Observation>, ReadFailure>;
    [[nodiscard]] auto phase() const noexcept -> Phase;

private:
    struct Pending final {
        std::optional<onchain::rpc::client::Result> result;
    };

    ReadSession(onchain::rpc::client::Client& client, evm::contract::Call call,
                Profile profile, Block block, transport::Options options) noexcept;

    [[nodiscard]] auto dispatch(std::string_view method, std::string_view params, Phase next)
        -> std::expected<std::optional<Observation>, ReadFailure>;

    onchain::rpc::client::Client& m_client;
    evm::contract::Call m_call;
    Profile m_profile;
    Block m_block;
    transport::Options m_options;
    Phase m_phase{Phase::Ready};
    std::shared_ptr<Pending> m_pending{};
    core::UInt256 m_fee{};
};

}
