module;

#include <array>
#include <cstdint>
#include <expected>
#include <span>
#include <string>
#include <utility>
#include <variant>

module onchain.evm.contract.erc20;

import onchain.core;
import onchain.encoding.abi;
import onchain.evm.contract;

namespace onchain::evm::contract::erc20 {

namespace {

namespace abi = encoding::abi;
using Selector = std::array<std::uint8_t, 4>;

constexpr Selector totalSupplySelector{0x18, 0x16, 0x0d, 0xdd};

constexpr Selector balanceOfSelector{0x70, 0xa0, 0x82, 0x31};

constexpr Selector allowanceSelector{0xdd, 0x62, 0xed, 0x3e};

constexpr Selector transferSelector{0xa9, 0x05, 0x9c, 0xbb};

constexpr Selector approveSelector{0x09, 0x5e, 0xa7, 0xb3};

constexpr Selector transferFromSelector{0x23, 0xb8, 0x72, 0xdd};

constexpr Selector nameSelector{0x06, 0xfd, 0xde, 0x03};

constexpr Selector symbolSelector{0x95, 0xd8, 0x9b, 0x41};

constexpr Selector decimalsSelector{0x31, 0x3c, 0xe5, 0x67};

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

}

auto totalSupply(Target token) -> PreparedCall
{
    return prepare(token, totalSupplySelector, {});
}

auto balanceOf(Target token, const core::Address& owner) -> PreparedCall
{
    const std::array values{abi::Value{owner}};
    return prepare(token, balanceOfSelector, values);
}

auto allowance(Target token, const core::Address& owner, const core::Address& spender)
    -> PreparedCall
{
    const std::array values{abi::Value{owner}, abi::Value{spender}};
    return prepare(token, allowanceSelector, values);
}

auto transfer(Target token, const core::Address& recipient, const core::UInt256& amount)
    -> PreparedCall
{
    const std::array values{abi::Value{recipient}, abi::Value{amount}};
    return prepare(token, transferSelector, values);
}

auto approve(Target token, const core::Address& spender, const core::UInt256& amount)
    -> PreparedCall
{
    const std::array values{abi::Value{spender}, abi::Value{amount}};
    return prepare(token, approveSelector, values);
}

auto transferFrom(
    Target token,
    const core::Address& owner,
    const core::Address& recipient,
    const core::UInt256& amount) -> PreparedCall
{
    const std::array values{abi::Value{owner}, abi::Value{recipient}, abi::Value{amount}};
    return prepare(token, transferFromSelector, values);
}

auto name(Target token) -> PreparedCall
{
    return prepare(token, nameSelector, {});
}

auto symbol(Target token) -> PreparedCall
{
    return prepare(token, symbolSelector, {});
}

auto decimals(Target token) -> PreparedCall
{
    return prepare(token, decimalsSelector, {});
}

auto decodeAmount(std::span<const std::uint8_t> bytes)
    -> std::expected<core::UInt256, abi::Error>
{
    const std::array schema{abi::Type::UInt256};
    auto result = abi::decode(schema, bytes);
    if (!result) {
        return std::unexpected{result.error()};
    }
    return std::get<core::UInt256>(result->front());
}

auto decodeSuccess(std::span<const std::uint8_t> bytes) -> std::expected<bool, abi::Error>
{
    const std::array schema{abi::Type::Bool};
    auto result = abi::decode(schema, bytes);
    if (!result) {
        return std::unexpected{result.error()};
    }
    return std::get<bool>(result->front());
}

auto decodeDecimals(std::span<const std::uint8_t> bytes)
    -> std::expected<std::uint8_t, abi::Error>
{
    const std::array schema{abi::ScalarType{abi::ScalarKind::Unsigned, 8}};
    const auto result = abi::decodeScalars(schema, bytes);
    if (!result) {
        return std::unexpected{result.error()};
    }
    return std::get<core::UInt256>(result->front()).bytes().back();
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
