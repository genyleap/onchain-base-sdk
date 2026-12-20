module;

#include <cstdint>
#include <expected>
#include <span>
#include <string>
#include <variant>

export module onchain.evm.contract.erc20;

import onchain.core;
import onchain.encoding.abi;
import onchain.evm.contract;

export namespace onchain::evm::contract::erc20 {

/** @brief Preserve ABI validation and target/call assembly failures. */
using Failure = std::variant<contract::Error, encoding::abi::Error>;

/** @brief Owning passive ERC-20 call or typed failure; no authorization or I/O. */
using PreparedCall = std::expected<contract::Call, Failure>;

/** @brief Prepare totalSupply() for an explicit token target. */
[[nodiscard]] PreparedCall totalSupply(Target token);

/** @brief Prepare balanceOf(address) with exact account identity. */
[[nodiscard]] PreparedCall balanceOf(Target token, const core::Address& owner);

/** @brief Prepare allowance(address,address), in owner/spender order. */
[[nodiscard]] PreparedCall allowance(Target token, const core::Address& owner, const core::Address& spender);

/** @brief Prepare transfer(address,uint256); amount is raw token units, not display units. */
[[nodiscard]] PreparedCall transfer(Target token, const core::Address& recipient, const core::UInt256& amount);

/**
 * @brief Prepare approve(address,uint256) with an exact allowance.
 * @note Does not read current allowance, decide authorization, mitigate allowance
 * races or submit. Caller must explicitly evaluate and approve the intended change.
 */
[[nodiscard]] PreparedCall approve(Target token, const core::Address& spender, const core::UInt256& amount);

/** @brief Prepare transferFrom(address,address,uint256) in owner/recipient/amount order. */
[[nodiscard]] auto transferFrom(Target token, const core::Address& owner, const core::Address& recipient,
    const core::UInt256& amount) -> PreparedCall;

/** @brief Prepare optional name() metadata query; no metadata fallback. */
[[nodiscard]] PreparedCall name(Target token);

/** @brief Prepare optional symbol() metadata query; no metadata fallback. */
[[nodiscard]] PreparedCall symbol(Target token);

/** @brief Prepare optional decimals() metadata query; no default precision. */
[[nodiscard]] PreparedCall decimals(Target token);

/** @brief Decode one canonical uint256 result for supply, balance or allowance. */
[[nodiscard]] std::expected<core::UInt256, encoding::abi::Error> decodeAmount(
    std::span<const std::uint8_t> bytes);

/**
 * @brief Decode one canonical bool from a standard ERC-20 write simulation.
 * @note False is a valid negative result, not success; empty/noncanonical returns
 * are rejected. A true simulated result is not a mined receipt or approval.
 */
[[nodiscard]] std::expected<bool, encoding::abi::Error> decodeSuccess(std::span<const std::uint8_t> bytes);

/** @brief Decode one canonical uint8 decimals result; rejects out-of-range data. */
[[nodiscard]] std::expected<std::uint8_t, encoding::abi::Error> decodeDecimals(
    std::span<const std::uint8_t> bytes);

/** @brief Decode one canonical ABI string (valid UTF-8) from name or symbol. */
[[nodiscard]] std::expected<std::string, encoding::abi::Error> decodeText(std::span<const std::uint8_t> bytes);
}
