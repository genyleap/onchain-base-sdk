module;

#include <cstdint>
#include <expected>
#include <span>
#include <string>
#include <variant>

export module onchain.evm.contract.erc721;

import onchain.core;
import onchain.encoding.abi;
import onchain.evm.contract;

export namespace onchain::evm::contract::erc721 {

/** @brief Preserve generic call assembly and ABI schema failures. */
using Failure = std::variant<contract::Error, encoding::abi::Error>;

/** @brief Owning passive ERC-721 call or typed failure; no authorization or I/O. */
using PreparedCall = std::expected<contract::Call, Failure>;

[[nodiscard]] PreparedCall balanceOf(Target token, const core::Address& owner);
[[nodiscard]] PreparedCall ownerOf(Target token, const core::UInt256& tokenId);
[[nodiscard]] PreparedCall getApproved(Target token, const core::UInt256& tokenId);
[[nodiscard]] PreparedCall isApprovedForAll(
    Target token, const core::Address& owner, const core::Address& operatorAddress);

[[nodiscard]] auto transferFrom(Target token, const core::Address& owner, const core::Address& recipient,
    const core::UInt256& tokenId) -> PreparedCall;
[[nodiscard]] auto safeTransferFrom(Target token, const core::Address& owner, const core::Address& recipient,
    const core::UInt256& tokenId) -> PreparedCall;
[[nodiscard]] auto safeTransferFrom(Target token, const core::Address& owner, const core::Address& recipient,
    const core::UInt256& tokenId, std::span<const std::uint8_t> data) -> PreparedCall;
[[nodiscard]] PreparedCall approve(Target token, const core::Address& approved, const core::UInt256& tokenId);
[[nodiscard]] PreparedCall setApprovalForAll(
    Target token, const core::Address& operatorAddress, bool approved);

[[nodiscard]] PreparedCall name(Target token);
[[nodiscard]] PreparedCall symbol(Target token);
[[nodiscard]] PreparedCall tokenUri(Target token, const core::UInt256& tokenId);
[[nodiscard]] PreparedCall supportsInterface(Target token, std::span<const std::uint8_t, 4> interfaceId);

[[nodiscard]] std::expected<core::UInt256, encoding::abi::Error> decodeAmount(
    std::span<const std::uint8_t> bytes);
[[nodiscard]] std::expected<core::Address, encoding::abi::Error> decodeAddress(
    std::span<const std::uint8_t> bytes);
[[nodiscard]] std::expected<bool, encoding::abi::Error> decodeSuccess(std::span<const std::uint8_t> bytes);
[[nodiscard]] std::expected<std::string, encoding::abi::Error> decodeText(std::span<const std::uint8_t> bytes);
}
