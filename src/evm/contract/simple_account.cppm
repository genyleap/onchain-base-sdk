module;

#include <cstdint>
#include <expected>
#include <span>
#include <variant>

export module onchain.evm.contract.simple_account;

import onchain.core;
import onchain.encoding.abi;
import onchain.evm.contract;

export namespace onchain::evm::contract::simple_account {

/** @brief Explicit bounded call preparation failure. */
enum class Error {
    InvalidIdentity,
    SizeLimit
};

using Failure = std::variant<Error, contract::Error, encoding::abi::Error>;
using PreparedCall = std::expected<contract::Call, Failure>;

/** @brief Prepare the reference v0.8/v0.9 account execute(address,uint256,bytes).
 * @note Account and destination identity/ABI must be independently authenticated.
 * Amount is exact native base units; data limited to 128 KiB minus ABI overhead.
 * No signing, approval, balance check or dispatch.
 */
[[nodiscard]] auto execute(Target account, const core::Address& destination, const core::UInt256& value,
    std::span<const std::uint8_t> data) -> PreparedCall;

/** @brief Prepare reference factory createAccount(address,uint256), not deployment. */
[[nodiscard]] auto createAccount(
    Target factory, const core::Address& owner, const core::UInt256& salt) -> PreparedCall;

/** @brief Prepare reference factory getAddress(address,uint256), a read plan. */
[[nodiscard]] auto getAddress(
    Target factory, const core::Address& owner, const core::UInt256& salt) -> PreparedCall;

/** @brief Decode one canonical nonzero address from a correlated factory response. */
[[nodiscard]] auto decodeAddress(
    std::span<const std::uint8_t> result) -> std::expected<core::Address, Failure>;

}
