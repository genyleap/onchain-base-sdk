module;

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <utility>
#include <variant>

module onchain.evm.contract.simple_account;

import onchain.core;
import onchain.encoding.abi;
import onchain.evm.contract;

namespace onchain::evm::contract::simple_account {

namespace {

namespace abi = encoding::abi;
using Selector = std::array<std::uint8_t, 4>;

constexpr core::Address zero{core::Address::Bytes{}};
constexpr Selector executeSelector{0xb6, 0x1d, 0x27, 0xf6};
constexpr Selector createSelector{0x5f, 0xbf, 0xb9, 0xcf};
constexpr Selector addressSelector{0x8c, 0xb8, 0x4e, 0x18};
constexpr std::size_t maxCallData = 128 * 1024;
constexpr std::size_t abiWord = 32;
// 4 selector bytes, three head words, one dynamic length word, word padding.
constexpr std::size_t maxInnerData = ((maxCallData - 4) / abiWord - 4) * abiWord;

auto prepare(Target target, const Selector& selector, std::span<const abi::Value> values)
    -> PreparedCall
{
    const auto parameters = abi::encode(values);
    if (!parameters) {
        return std::unexpected{Failure{parameters.error()}};
    }
    auto call = bindCall(target, selector, *parameters);
    if (!call) {
        return std::unexpected{Failure{call.error()}};
    }
    return std::move(*call);
}

auto validTarget(Target target, const core::Address& related) -> bool
{
    return target.chainId != core::UInt256{} && target.address != zero && related != zero;
}

}

auto execute(Target account, const core::Address& destination, const core::UInt256& value,
    std::span<const std::uint8_t> data) -> PreparedCall
{
    if (!validTarget(account, destination)) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    if (data.size() > maxInnerData) {
        return std::unexpected{Failure{Error::SizeLimit}};
    }
    const std::array values{abi::Value{destination}, abi::Value{value},
        abi::Value{abi::Bytes{data.begin(), data.end()}}};
    return prepare(account, executeSelector, values);
}

auto createAccount(Target factory, const core::Address& owner, const core::UInt256& salt)
    -> PreparedCall
{
    if (!validTarget(factory, owner)) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    const std::array values{abi::Value{owner}, abi::Value{salt}};
    return prepare(factory, createSelector, values);
}

auto getAddress(Target factory, const core::Address& owner, const core::UInt256& salt)
    -> PreparedCall
{
    if (!validTarget(factory, owner)) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    const std::array values{abi::Value{owner}, abi::Value{salt}};
    return prepare(factory, addressSelector, values);
}

auto decodeAddress(std::span<const std::uint8_t> result) -> std::expected<core::Address, Failure>
{
    constexpr std::array types{abi::Type::Address};
    const auto values = abi::decode(types, result);
    if (!values) {
        return std::unexpected{Failure{values.error()}};
    }
    const auto address = std::get<core::Address>(values->front());
    if (address == zero) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    return address;
}

}
