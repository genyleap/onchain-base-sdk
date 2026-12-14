module;

#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <variant>

export module onchain.base.bridge;

import onchain.core;
import onchain.crypto;
import onchain.encoding.abi;
import onchain.evm.contract;

export namespace onchain::base::bridge {

enum class Error {
    UnsupportedRoute,
    InvalidIdentity,
    InvalidAmount,
    SizeLimit
};

using Failure = std::variant<Error, evm::contract::Error, encoding::abi::Error, crypto::Error>;

/** @brief Independently authenticated bridge deployments in local/remote order. */
struct Route final {
    evm::contract::Target local;
    evm::contract::Target remote;
};

struct TokenPair final {
    core::Address local;
    core::Address remote;
};

/** @brief Owning passive call with exact native transaction value, not approval. */
struct Transfer final {
    evm::contract::Call call;
    evm::contract::Target remoteBridge;
    core::UInt256 value;
};

inline constexpr std::size_t maximumExtraData{16 * 1024};
inline constexpr std::size_t maximumWithdrawalData{128 * 1024};

/** @brief Prepare ETH bridge call in either direction; amount is wei.
 * @note Caller authenticates deployments, recipient and relay gas. No dispatch,
 * fee estimate or delivery guarantee. Zero amount/gas rejected by local policy.
 */
[[nodiscard]] auto bridgeETHTo(const Route& route, const core::Address& recipient,
    const core::UInt256& amount, std::uint32_t minimumGas,
    std::span<const std::uint8_t> extraData) -> std::expected<Transfer, Failure>;

/** @brief Prepare ERC20 bridge call with zero native value and exact raw units.
 * @note Caller verifies token pairing, allowances/burn semantics and supported
 * token behavior. No automatic approval. Rebasing/fee-on-transfer out of scope.
 */
[[nodiscard]] auto bridgeERC20To(const Route& route, const TokenPair& tokens,
    const core::Address& recipient, const core::UInt256& amount, std::uint32_t minimumGas,
    std::span<const std::uint8_t> extraData) -> std::expected<Transfer, Failure>;

/** @brief Exact OP withdrawal fields, borrowed data for synchronous hashing. */
struct Withdrawal final {
    core::UInt256 nonce;
    core::Address sender;
    core::Address target;
    core::UInt256 value;
    core::UInt256 gasLimit;
    std::span<const std::uint8_t> data;
};

/** @brief Protocol withdrawal hash; does not itself bind chain or prove inclusion. */
[[nodiscard]] auto hashWithdrawal(const Withdrawal& withdrawal, const crypto::KeccakProvider& provider)
    -> std::expected<core::Hash256, Failure>;

/** @brief Read sentMessages on independently authenticated Base message passer. */
[[nodiscard]] auto sentMessages(evm::contract::Target passer, const core::Hash256& hash)
    -> std::expected<evm::contract::Call, Failure>;

/** @brief Read finalizedWithdrawals on independently authenticated Ethereum portal.
 * @note True is a portal observation, not proof of successful target execution.
 */
[[nodiscard]] auto finalizedWithdrawals(evm::contract::Target portal, const core::Hash256& hash)
    -> std::expected<evm::contract::Call, Failure>;

[[nodiscard]] auto decodeFlag(std::span<const std::uint8_t> result)
    -> std::expected<bool, encoding::abi::Error>;

}
