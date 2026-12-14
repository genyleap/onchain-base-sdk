module;

#include <algorithm>
#include <array>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <variant>

module onchain.identity.basenames.resolver;

import onchain.core;
import onchain.identity.basenames;
import onchain.encoding.abi;
import onchain.evm.contract;

namespace onchain::identity::basenames::resolver {

namespace {

namespace abi = encoding::abi;

namespace contract = evm::contract;

using Selector = std::array<std::uint8_t, 4>;

constexpr Selector resolverSelector{0x01, 0x78, 0xb8, 0xbf};

constexpr Selector addressSelector{0xf1, 0xcb, 0x7e, 0x06};

constexpr Selector nameSelector{0x69, 0x1f, 0x34, 0x31};

constexpr Selector registrarNameSelector{0x4e, 0xc3, 0xbd, 0x23};

auto prepare(contract::Target target, const Selector& selector, const core::Hash256& node)
    -> PreparedCall
{
    const auto coin = basenames::coinType(target.chainId);
    if (!coin) {
        return std::unexpected{Failure{Error::UnsupportedChain}};
    }
    if (target.address == core::Address{core::Address::Bytes{}}) {
        return std::unexpected{Failure{Error::ZeroDestination}};
    }
    const std::array<abi::Value, 2> values{node.bytes(), *coin};
    const auto parameters =
        abi::encode(std::span{values}.first(selector == addressSelector ? 2 : 1));
    if (!parameters) {
        return std::unexpected{Failure{parameters.error()}};
    }
    auto call = contract::bindCall(target, selector, *parameters);
    if (!call) {
        return std::unexpected{Failure{call.error()}};
    }
    return std::move(*call);
}

}

auto getResolver(contract::Target registry, const core::Hash256& node) -> PreparedCall
{
    return prepare(registry, resolverSelector, node);
}

auto getAddress(contract::Target resolver, const core::Hash256& node) -> PreparedCall
{
    return prepare(resolver, addressSelector, node);
}

auto getName(contract::Target resolver, const core::Hash256& node) -> PreparedCall
{
    return prepare(resolver, nameSelector, node);
}

auto getRegistrarName(contract::Target registrar, const core::Address& account) -> PreparedCall
{
    if (!basenames::coinType(registrar.chainId)) {
        return std::unexpected{Failure{Error::UnsupportedChain}};
    }
    if (registrar.address == core::Address{core::Address::Bytes{}}) {
        return std::unexpected{Failure{Error::ZeroDestination}};
    }
    if (account == core::Address{core::Address::Bytes{}}) {
        return std::unexpected{Failure{Error::ZeroAccount}};
    }
    const std::array<abi::Value, 1> values{account};
    const auto parameters = abi::encode(values);
    if (!parameters) {
        return std::unexpected{Failure{parameters.error()}};
    }
    auto call = contract::bindCall(registrar, registrarNameSelector, *parameters);
    if (!call) {
        return std::unexpected{Failure{call.error()}};
    }
    return std::move(*call);
}

auto decodeResolver(std::span<const std::uint8_t> bytes)
    -> std::expected<std::optional<core::Address>, Failure>
{
    const std::array schema{abi::Type::Address};
    const auto result = abi::decode(schema, bytes);
    if (!result) {
        return std::unexpected{Failure{result.error()}};
    }
    const auto address = std::get<core::Address>(result->front());
    if (address == core::Address{core::Address::Bytes{}}) {
        return std::optional<core::Address>{};
    }
    return std::optional{address};
}

auto decodeAddress(std::span<const std::uint8_t> bytes)
    -> std::expected<std::optional<core::Address>, Failure>
{
    if (bytes.size() > 96) {
        return std::unexpected{Failure{Error::SizeLimit}};
    }
    const std::array schema{abi::Type::DynamicBytes};
    const auto result = abi::decode(schema, bytes);
    if (!result) {
        return std::unexpected{Failure{result.error()}};
    }
    const auto& record = std::get<abi::Bytes>(result->front());
    if (record.empty()) {
        return std::optional<core::Address>{};
    }
    core::Address::Bytes address{};
    if (record.size() != address.size()) {
        return std::unexpected{Failure{Error::InvalidAddressRecord}};
    }
    std::ranges::copy(record, address.begin());
    if (address == core::Address::Bytes{}) {
        return std::unexpected{Failure{Error::InvalidAddressRecord}};
    }
    return std::optional{core::Address{address}};
}

auto decodeName(std::span<const std::uint8_t> bytes)
    -> std::expected<std::optional<std::string>, Failure>
{
    constexpr auto maximumEncodedSize = 64 + ((maximumNameRecordSize + 31) / 32) * 32;
    if (bytes.size() > maximumEncodedSize) {
        return std::unexpected{Failure{Error::SizeLimit}};
    }
    const std::array schema{abi::ScalarType{abi::ScalarKind::String, 0}};
    auto result = abi::decodeScalars(schema, bytes);
    if (!result) {
        return std::unexpected{Failure{result.error()}};
    }
    auto& record = std::get<std::string>(result->front());
    if (record.empty()) {
        return std::optional<std::string>{};
    }
    if (record.size() > maximumNameRecordSize) {
        return std::unexpected{Failure{Error::SizeLimit}};
    }
    return std::optional{std::move(record)};
}

}
