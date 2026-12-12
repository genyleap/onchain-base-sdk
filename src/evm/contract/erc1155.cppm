module;

#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <string>
#include <variant>
#include <vector>

export module onchain.evm.contract.erc1155;

import onchain.core;
import onchain.encoding.abi;
import onchain.evm.contract;

export namespace onchain::evm::contract::erc1155 {

/** @brief Maximum elements accepted in one batch call or batch result. */
inline constexpr std::size_t maximumBatchItems{1024};

/** @brief Local batch validation failure. */
enum class Error {
    MismatchedBatch,
    SizeLimit
};

/** @brief Preserve local batch, generic call and ABI failures. */
using Failure = std::variant<Error, contract::Error, encoding::abi::Error>;

/** @brief Owning passive ERC-1155 call or typed failure; no authorization or I/O. */
using PreparedCall = std::expected<contract::Call, Failure>;

[[nodiscard]] auto balanceOf(Target token, const core::Address& owner, const core::UInt256& id)
    -> PreparedCall;
[[nodiscard]] auto balanceOfBatch(
    Target token,
    std::span<const core::Address> owners,
    std::span<const core::UInt256> ids) -> PreparedCall;
[[nodiscard]] auto isApprovedForAll(
    Target token,
    const core::Address& owner,
    const core::Address& operatorAddress) -> PreparedCall;
[[nodiscard]] auto setApprovalForAll(
    Target token,
    const core::Address& operatorAddress,
    bool approved) -> PreparedCall;
[[nodiscard]] auto safeTransferFrom(
    Target token,
    const core::Address& from,
    const core::Address& to,
    const core::UInt256& id,
    const core::UInt256& amount,
    std::span<const std::uint8_t> data = {}) -> PreparedCall;
[[nodiscard]] auto safeBatchTransferFrom(
    Target token,
    const core::Address& from,
    const core::Address& to,
    std::span<const core::UInt256> ids,
    std::span<const core::UInt256> amounts,
    std::span<const std::uint8_t> data = {}) -> PreparedCall;
[[nodiscard]] auto uri(Target token, const core::UInt256& id) -> PreparedCall;
[[nodiscard]] auto supportsInterface(Target token, std::span<const std::uint8_t, 4> interfaceId)
    -> PreparedCall;

[[nodiscard]] auto decodeAmount(std::span<const std::uint8_t> bytes)
    -> std::expected<core::UInt256, encoding::abi::Error>;
[[nodiscard]] auto decodeAmounts(std::span<const std::uint8_t> bytes)
    -> std::expected<std::vector<core::UInt256>, encoding::abi::Error>;
[[nodiscard]] auto decodeSuccess(std::span<const std::uint8_t> bytes)
    -> std::expected<bool, encoding::abi::Error>;
[[nodiscard]] auto decodeText(std::span<const std::uint8_t> bytes)
    -> std::expected<std::string, encoding::abi::Error>;

}
