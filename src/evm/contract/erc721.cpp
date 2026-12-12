module;

#include <array>
#include <cstdint>
#include <expected>
#include <span>
#include <string>
#include <variant>

module onchain.evm.contract.erc721;

import onchain.core;
import onchain.encoding.abi;
import onchain.evm.contract;

namespace onchain::evm::contract::erc721 {

namespace {

namespace abi = encoding::abi;
using Selector = std::array<std::uint8_t, 4>;

constexpr Selector balanceOfSelector{0x70, 0xa0, 0x82, 0x31};
constexpr Selector ownerOfSelector{0x63, 0x52, 0x21, 0x1e};
constexpr Selector getApprovedSelector{0x08, 0x18, 0x12, 0xfc};
constexpr Selector isApprovedForAllSelector{0xe9, 0x85, 0xe9, 0xc5};
constexpr Selector transferFromSelector{0x23, 0xb8, 0x72, 0xdd};
constexpr Selector safeTransferFromSelector{0x42, 0x84, 0x2e, 0x0e};
constexpr Selector safeTransferFromDataSelector{0xb8, 0x8d, 0x4f, 0xde};
constexpr Selector approveSelector{0x09, 0x5e, 0xa7, 0xb3};
constexpr Selector setApprovalForAllSelector{0xa2, 0x2c, 0xb4, 0x65};
constexpr Selector nameSelector{0x06, 0xfd, 0xde, 0x03};
constexpr Selector symbolSelector{0x95, 0xd8, 0x9b, 0x41};
constexpr Selector tokenUriSelector{0xc8, 0x7b, 0x56, 0xdd};
constexpr Selector supportsInterfaceSelector{0x01, 0xff, 0xc9, 0xa7};

auto prepare(Target token, const Selector& selector, std::span<const abi::Value> values)
    -> PreparedCall
{
    const auto parameters = abi::encode(values);
    if (!parameters) {
        return std::unexpected{Failure{parameters.error()}};
    }
    auto call = bindCall(token, selector, *parameters);
    if (!call) {
        return std::unexpected{Failure{call.error()}};
    }
    return std::move(*call);
}

auto decodeScalar(std::span<const std::uint8_t> bytes, abi::Type type)
    -> std::expected<abi::Value, abi::Error>
{
    const std::array schema{type};
    auto result = abi::decode(schema, bytes);
    if (!result) {
        return std::unexpected{result.error()};
    }
    return std::move(result->front());
}

}

auto balanceOf(Target token, const core::Address& owner) -> PreparedCall
{
    const std::array values{abi::Value{owner}};
    return prepare(token, balanceOfSelector, values);
}

auto ownerOf(Target token, const core::UInt256& tokenId) -> PreparedCall
{
    const std::array values{abi::Value{tokenId}};
    return prepare(token, ownerOfSelector, values);
}

auto getApproved(Target token, const core::UInt256& tokenId) -> PreparedCall
{
    const std::array values{abi::Value{tokenId}};
    return prepare(token, getApprovedSelector, values);
}

auto isApprovedForAll(
    Target token,
    const core::Address& owner,
    const core::Address& operatorAddress) -> PreparedCall
{
    const std::array values{abi::Value{owner}, abi::Value{operatorAddress}};
    return prepare(token, isApprovedForAllSelector, values);
}

auto transferFrom(
    Target token,
    const core::Address& owner,
    const core::Address& recipient,
    const core::UInt256& tokenId) -> PreparedCall
{
    const std::array values{abi::Value{owner}, abi::Value{recipient}, abi::Value{tokenId}};
    return prepare(token, transferFromSelector, values);
}

auto safeTransferFrom(
    Target token,
    const core::Address& owner,
    const core::Address& recipient,
    const core::UInt256& tokenId) -> PreparedCall
{
    const std::array values{abi::Value{owner}, abi::Value{recipient}, abi::Value{tokenId}};
    return prepare(token, safeTransferFromSelector, values);
}

auto safeTransferFrom(
    Target token,
    const core::Address& owner,
    const core::Address& recipient,
    const core::UInt256& tokenId,
    std::span<const std::uint8_t> data) -> PreparedCall
{
    if (data.size() > abi::maximumEncodedSize) {
        return std::unexpected{Failure{abi::Error::SizeLimit}};
    }
    const std::array values{
        abi::Value{owner},
        abi::Value{recipient},
        abi::Value{tokenId},
        abi::Value{abi::Bytes(data.begin(), data.end())}};
    return prepare(token, safeTransferFromDataSelector, values);
}

auto approve(Target token, const core::Address& approved, const core::UInt256& tokenId)
    -> PreparedCall
{
    const std::array values{abi::Value{approved}, abi::Value{tokenId}};
    return prepare(token, approveSelector, values);
}

auto setApprovalForAll(Target token, const core::Address& operatorAddress, bool approved)
    -> PreparedCall
{
    const std::array values{abi::Value{operatorAddress}, abi::Value{approved}};
    return prepare(token, setApprovalForAllSelector, values);
}

auto name(Target token) -> PreparedCall
{
    return prepare(token, nameSelector, {});
}

auto symbol(Target token) -> PreparedCall
{
    return prepare(token, symbolSelector, {});
}

auto tokenUri(Target token, const core::UInt256& tokenId) -> PreparedCall
{
    const std::array values{abi::Value{tokenId}};
    return prepare(token, tokenUriSelector, values);
}

auto supportsInterface(Target token, std::span<const std::uint8_t, 4> interfaceId) -> PreparedCall
{
    const std::array schema{abi::ScalarType{abi::ScalarKind::FixedBytes, 4}};
    const abi::ScalarValues values{abi::Bytes{interfaceId.begin(), interfaceId.end()}};
    const auto parameters = abi::encodeScalars(schema, values);
    if (!parameters) {
        return std::unexpected{Failure{parameters.error()}};
    }
    auto call = bindCall(token, supportsInterfaceSelector, *parameters);
    if (!call) {
        return std::unexpected{Failure{call.error()}};
    }
    return std::move(*call);
}

auto decodeAmount(std::span<const std::uint8_t> bytes) -> std::expected<core::UInt256, abi::Error>
{
    auto result = decodeScalar(bytes, abi::Type::UInt256);
    if (!result) {
        return std::unexpected{result.error()};
    }
    return std::get<core::UInt256>(*result);
}

auto decodeAddress(std::span<const std::uint8_t> bytes) -> std::expected<core::Address, abi::Error>
{
    auto result = decodeScalar(bytes, abi::Type::Address);
    if (!result) {
        return std::unexpected{result.error()};
    }
    return std::get<core::Address>(*result);
}

auto decodeSuccess(std::span<const std::uint8_t> bytes) -> std::expected<bool, abi::Error>
{
    auto result = decodeScalar(bytes, abi::Type::Bool);
    if (!result) {
        return std::unexpected{result.error()};
    }
    return std::get<bool>(*result);
}

auto decodeText(std::span<const std::uint8_t> bytes) -> std::expected<std::string, abi::Error>
{
    const std::array schema{abi::ScalarType{abi::ScalarKind::String, 0}};
    auto result = abi::decodeScalars(schema, bytes);
    if (!result) {
        return std::unexpected{result.error()};
    }
    return std::get<std::string>(std::move(result->front()));
}

}
