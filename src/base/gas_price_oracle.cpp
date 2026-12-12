module;

#include <array>
#include <cstdint>
#include <expected>
#include <span>
#include <utility>
#include <variant>

module onchain.base.gas_price_oracle;

import onchain.core;
import onchain.encoding.abi;
import onchain.evm.contract;

namespace onchain::base::gas_price_oracle {

namespace {

namespace abi = encoding::abi;
namespace contract = evm::contract;
using Selector = std::array<std::uint8_t, 4>;

constexpr Selector l1FeeSelector{0x49, 0x94, 0x8e, 0x0e};
constexpr Selector l1UpperBoundSelector{0xf1, 0xc7, 0xa5, 0x8b};
constexpr Selector operatorFeeSelector{0x27, 0x5a, 0xed, 0xd2};

auto target(const core::UInt256& chainId, Profile profile)
    -> std::expected<contract::Target, Failure>
{
    const auto mainnet = core::UInt256::fromQuantity("0x2105");
    const auto sepolia = core::UInt256::fromQuantity("0x14a34");
    if (chainId != *mainnet && chainId != *sepolia) {
        return std::unexpected{Failure{Error::UnsupportedChain}};
    }
    switch (profile) {
    case Profile::Bedrock:
    case Profile::Fjord:
    case Profile::Isthmus:
        break;
    default:
        return std::unexpected{Failure{Error::UnsupportedProfile}};
    }
    core::Address::Bytes address{};
    address.front() = 0x42;
    address.back() = 0x0f;
    return contract::Target{chainId, core::Address{address}};
}

auto prepare(
    const contract::Target& destination, const Selector& selector, const abi::Value& value)
    -> PreparedCall
{
    const auto parameters = abi::encode(std::span{&value, 1});
    if (!parameters) {
        return std::unexpected{Failure{parameters.error()}};
    }
    auto call = contract::bindCall(destination, selector, *parameters);
    if (!call) {
        return std::unexpected{Failure{call.error()}};
    }
    return std::move(*call);
}

}

auto getL1Fee(
    const core::UInt256& chainId,
    Profile profile,
    std::span<const std::uint8_t> unsignedTransaction) -> PreparedCall
{
    const auto destination = target(chainId, profile);
    if (!destination) {
        return std::unexpected{destination.error()};
    }
    if (unsignedTransaction.empty()) {
        return std::unexpected{Failure{Error::EmptyTransaction}};
    }
    if (unsignedTransaction.size() > maximumUnsignedSize) {
        return std::unexpected{Failure{Error::SizeLimit}};
    }
    return prepare(*destination, l1FeeSelector,
                   abi::Bytes{unsignedTransaction.begin(), unsignedTransaction.end()});
}

auto getL1FeeUpperBound(
    const core::UInt256& chainId, Profile profile, const core::UInt256& unsignedSize)
    -> PreparedCall
{
    const auto destination = target(chainId, profile);
    if (!destination) {
        return std::unexpected{destination.error()};
    }
    if (profile == Profile::Bedrock) {
        return std::unexpected{Failure{Error::MethodUnavailable}};
    }
    return prepare(*destination, l1UpperBoundSelector, unsignedSize);
}

auto getOperatorFee(
    const core::UInt256& chainId, Profile profile, const core::UInt256& gas) -> PreparedCall
{
    const auto destination = target(chainId, profile);
    if (!destination) {
        return std::unexpected{destination.error()};
    }
    if (profile != Profile::Isthmus) {
        return std::unexpected{Failure{Error::MethodUnavailable}};
    }
    return prepare(*destination, operatorFeeSelector, gas);
}

auto decodeFee(std::span<const std::uint8_t> bytes)
    -> std::expected<core::UInt256, abi::Error>
{
    const std::array schema{abi::Type::UInt256};
    const auto result = abi::decode(schema, bytes);
    if (!result) {
        return std::unexpected{result.error()};
    }
    return std::get<core::UInt256>(result->front());
}

}
