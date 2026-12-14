module;

#include <array>
#include <cstdint>
#include <expected>
#include <span>
#include <utility>
#include <variant>

module onchain.base.bridge;

import onchain.core;
import onchain.crypto;
import onchain.encoding.abi;
import onchain.evm.contract;

namespace onchain::base::bridge {

namespace {

namespace abi = encoding::abi;
namespace contract = evm::contract;
using Selector = std::array<std::uint8_t, 4>;

constexpr core::Address zeroAddress{core::Address::Bytes{}};
constexpr core::Hash256 zeroHash{core::Hash256::Bytes{}};
constexpr Selector ethSelector{0xe1, 0x10, 0x13, 0xdd};
constexpr Selector tokenSelector{0x54, 0x0a, 0xbf, 0x73};
constexpr Selector sentSelector{0x82, 0xe3, 0x70, 0x2d};
constexpr Selector finalizedSelector{0xa1, 0x42, 0x38, 0xe7};

auto number(std::uint32_t value) noexcept -> core::UInt256
{
    core::UInt256::Bytes bytes{};
    bytes[28] = static_cast<std::uint8_t>(value >> 24);
    bytes[29] = static_cast<std::uint8_t>(value >> 16);
    bytes[30] = static_cast<std::uint8_t>(value >> 8);
    bytes[31] = static_cast<std::uint8_t>(value);
    return core::UInt256{bytes};
}

constexpr std::uint32_t ethereum = 1;
constexpr std::uint32_t baseMainnet = 8453;
constexpr std::uint32_t sepolia = 11155111;
constexpr std::uint32_t baseSepolia = 84532;

auto paired(const Route& route) -> bool
{
    const auto local = route.local.chainId;
    const auto remote = route.remote.chainId;
    return (local == number(ethereum) && remote == number(baseMainnet)) ||
        (local == number(baseMainnet) && remote == number(ethereum)) ||
        (local == number(sepolia) && remote == number(baseSepolia)) ||
        (local == number(baseSepolia) && remote == number(sepolia));
}

auto validate(const Route& route, const core::Address& recipient,
    const core::UInt256& amount, std::uint32_t minimumGas,
    std::span<const std::uint8_t> extraData) -> std::expected<void, Failure>
{
    if (!paired(route)) {
        return std::unexpected{Failure{Error::UnsupportedRoute}};
    }
    if (route.local.address == zeroAddress || route.remote.address == zeroAddress ||
        recipient == zeroAddress || recipient == route.remote.address) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    if (amount == core::UInt256{} || minimumGas == 0) {
        return std::unexpected{Failure{Error::InvalidAmount}};
    }
    if (extraData.size() > maximumExtraData) {
        return std::unexpected{Failure{Error::SizeLimit}};
    }
    return {};
}

auto prepare(contract::Target target, const Selector& selector,
    std::span<const abi::Value> values) -> std::expected<contract::Call, Failure>
{
    const auto parameters = abi::encode(values);
    if (!parameters) {
        return std::unexpected{Failure{parameters.error()}};
    }
    auto call = contract::bindCall(target, selector, *parameters);
    if (!call) {
        return std::unexpected{Failure{call.error()}};
    }
    return std::move(*call);
}

auto flagCall(contract::Target target, const core::Hash256& hash,
    const Selector& selector, bool l2) -> std::expected<contract::Call, Failure>
{
    const bool supported = l2
        ? target.chainId == number(baseMainnet) || target.chainId == number(baseSepolia)
        : target.chainId == number(ethereum) || target.chainId == number(sepolia);
    if (!supported) {
        return std::unexpected{Failure{Error::UnsupportedRoute}};
    }
    if (target.address == zeroAddress || hash == zeroHash) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    const std::array values{abi::Value{hash.bytes()}};
    return prepare(target, selector, values);
}

}

auto bridgeETHTo(const Route& route, const core::Address& recipient,
    const core::UInt256& amount, std::uint32_t minimumGas,
    std::span<const std::uint8_t> extraData) -> std::expected<Transfer, Failure>
{
    const auto checked = validate(route, recipient, amount, minimumGas, extraData);
    if (!checked) {
        return std::unexpected{checked.error()};
    }
    const std::array values{abi::Value{recipient}, abi::Value{number(minimumGas)},
        abi::Value{abi::Bytes{extraData.begin(), extraData.end()}}};
    auto call = prepare(route.local, ethSelector, values);
    if (!call) {
        return std::unexpected{call.error()};
    }
    return Transfer{std::move(*call), route.remote, amount};
}

auto bridgeERC20To(const Route& route, const TokenPair& tokens,
    const core::Address& recipient, const core::UInt256& amount, std::uint32_t minimumGas,
    std::span<const std::uint8_t> extraData) -> std::expected<Transfer, Failure>
{
    const auto checked = validate(route, recipient, amount, minimumGas, extraData);
    if (!checked) {
        return std::unexpected{checked.error()};
    }
    if (tokens.local == zeroAddress || tokens.remote == zeroAddress) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    const std::array values{abi::Value{tokens.local}, abi::Value{tokens.remote},
        abi::Value{recipient}, abi::Value{amount}, abi::Value{number(minimumGas)},
        abi::Value{abi::Bytes{extraData.begin(), extraData.end()}}};
    auto call = prepare(route.local, tokenSelector, values);
    if (!call) {
        return std::unexpected{call.error()};
    }
    return Transfer{std::move(*call), route.remote, {}};
}

auto hashWithdrawal(const Withdrawal& withdrawal, const crypto::KeccakProvider& provider)
    -> std::expected<core::Hash256, Failure>
{
    if (withdrawal.data.size() > maximumWithdrawalData) {
        return std::unexpected{Failure{Error::SizeLimit}};
    }
    const std::array values{abi::Value{withdrawal.nonce}, abi::Value{withdrawal.sender},
        abi::Value{withdrawal.target}, abi::Value{withdrawal.value}, abi::Value{withdrawal.gasLimit},
        abi::Value{abi::Bytes{withdrawal.data.begin(), withdrawal.data.end()}}};
    const auto encoded = abi::encode(values);
    if (!encoded) {
        return std::unexpected{Failure{encoded.error()}};
    }
    const auto hash = provider.digest(std::as_bytes(std::span{*encoded}));
    if (!hash) {
        return std::unexpected{Failure{hash.error()}};
    }
    return *hash;
}

auto sentMessages(contract::Target passer, const core::Hash256& hash)
    -> std::expected<contract::Call, Failure>
{
    return flagCall(passer, hash, sentSelector, true);
}

auto finalizedWithdrawals(contract::Target portal, const core::Hash256& hash)
    -> std::expected<contract::Call, Failure>
{
    return flagCall(portal, hash, finalizedSelector, false);
}

auto decodeFlag(std::span<const std::uint8_t> result) -> std::expected<bool, abi::Error>
{
    constexpr std::array types{abi::Type::Bool};
    const auto decoded = abi::decode(types, result);
    if (!decoded) {
        return std::unexpected{decoded.error()};
    }
    return std::get<bool>(decoded->front());
}

}
