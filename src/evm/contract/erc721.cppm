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

[[nodiscard]] auto balanceOf(Target token, const core::Address& owner) -> PreparedCall;
[[nodiscard]] auto ownerOf(Target token, const core::UInt256& tokenId) -> PreparedCall;
[[nodiscard]] auto getApproved(Target token, const core::UInt256& tokenId) -> PreparedCall;
[[nodiscard]] auto isApprovedForAll(
    Target token,
    const core::Address& owner,
    const core::Address& operatorAddress) -> PreparedCall;

[[nodiscard]] auto transferFrom(
    Target token,
    const core::Address& owner,
    const core::Address& recipient,
    const core::UInt256& tokenId) -> PreparedCall;
[[nodiscard]] auto safeTransferFrom(
    Target token,
    const core::Address& owner,
    const core::Address& recipient,
    const core::UInt256& tokenId) -> PreparedCall;
[[nodiscard]] auto safeTransferFrom(
    Target token,
    const core::Address& owner,
    const core::Address& recipient,
    const core::UInt256& tokenId,
    std::span<const std::uint8_t> data) -> PreparedCall;
[[nodiscard]] auto approve(
    Target token,
    const core::Address& approved,
    const core::UInt256& tokenId) -> PreparedCall;
[[nodiscard]] auto setApprovalForAll(
    Target token,
    const core::Address& operatorAddress,
    bool approved) -> PreparedCall;

[[nodiscard]] auto name(Target token) -> PreparedCall;
[[nodiscard]] auto symbol(Target token) -> PreparedCall;
[[nodiscard]] auto tokenUri(Target token, const core::UInt256& tokenId) -> PreparedCall;
[[nodiscard]] auto supportsInterface(Target token, std::span<const std::uint8_t, 4> interfaceId)
    -> PreparedCall;

[[nodiscard]] auto decodeAmount(std::span<const std::uint8_t> bytes)
    -> std::expected<core::UInt256, encoding::abi::Error>;
[[nodiscard]] auto decodeAddress(std::span<const std::uint8_t> bytes)
    -> std::expected<core::Address, encoding::abi::Error>;
[[nodiscard]] auto decodeSuccess(std::span<const std::uint8_t> bytes)
    -> std::expected<bool, encoding::abi::Error>;
[[nodiscard]] auto decodeText(std::span<const std::uint8_t> bytes)
    -> std::expected<std::string, encoding::abi::Error>;

}
