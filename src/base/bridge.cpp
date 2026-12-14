module;

#include <array>
#include <cstdint>
#include <expected>
#include <span>
#include <utility>
#include <variant>
#include <vector>

module onchain.base.bridge;

import onchain.core;
import onchain.crypto;
import onchain.encoding.abi;
import onchain.encoding.abi.aggregate;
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

namespace {

namespace aggregate = abi::aggregate;

auto portalRouteValid(const PortalRoute& route) -> bool
{
    return paired({route.passer, route.portal}) &&
        (route.passer.chainId == number(baseMainnet) || route.passer.chainId == number(baseSepolia)) &&
        route.passer.address != zeroAddress && route.portal.address != zeroAddress;
}

auto checkIdentity(const PortalRoute& route, const Withdrawal& withdrawal,
    const core::Hash256& expected, const crypto::KeccakProvider& provider)
    -> std::expected<void, Failure>
{
    if (!portalRouteValid(route)) {
        return std::unexpected{Failure{Error::UnsupportedRoute}};
    }
    if (expected == zeroHash || withdrawal.target == route.portal.address) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    const auto hash = hashWithdrawal(withdrawal, provider);
    if (!hash) {
        return std::unexpected{hash.error()};
    }
    if (*hash != expected) {
        return std::unexpected{Failure{Error::HashMismatch}};
    }
    return {};
}

auto scalar(abi::ScalarKind kind, std::uint16_t width = 0) -> aggregate::Schema
{
    return {.kind = aggregate::Kind::Scalar, .scalar = {kind, width}};
}

auto tuple(std::vector<aggregate::Schema> children) -> aggregate::Schema
{
    return {.kind = aggregate::Kind::Tuple, .children = std::move(children)};
}

auto withdrawalSchema() -> aggregate::Schema
{
    return tuple({scalar(abi::ScalarKind::Unsigned, 256), scalar(abi::ScalarKind::Address),
        scalar(abi::ScalarKind::Address), scalar(abi::ScalarKind::Unsigned, 256),
        scalar(abi::ScalarKind::Unsigned, 256), scalar(abi::ScalarKind::DynamicBytes)});
}

auto withdrawalNode(const Withdrawal& withdrawal) -> aggregate::Node
{
    return {aggregate::Node::Children{
        {abi::ScalarValue{withdrawal.nonce}}, {abi::ScalarValue{withdrawal.sender}},
        {abi::ScalarValue{withdrawal.target}}, {abi::ScalarValue{withdrawal.value}},
        {abi::ScalarValue{withdrawal.gasLimit}},
        {abi::ScalarValue{abi::Bytes{withdrawal.data.begin(), withdrawal.data.end()}}}}};
}

auto hashNode(const core::Hash256& hash) -> aggregate::Node
{
    const auto bytes = hash.bytes();
    return {abi::ScalarValue{abi::Bytes{bytes.begin(), bytes.end()}}};
}

auto aggregateCall(contract::Target target, const Selector& selector,
    const aggregate::Schema& schema, const aggregate::Node& node)
    -> std::expected<contract::Call, Failure>
{
    const auto encoded = aggregate::encode(schema, node);
    if (!encoded) {
        return std::unexpected{Failure{encoded.error()}};
    }
    auto call = contract::bindCall(target, selector, *encoded);
    if (!call) {
        return std::unexpected{Failure{call.error()}};
    }
    return std::move(*call);
}

}

auto hashOutputRootV0(const OutputRootProof& proof, const crypto::KeccakProvider& provider)
    -> std::expected<core::Hash256, Failure>
{
    if (proof.version != zeroHash) {
        return std::unexpected{Failure{Error::UnsupportedOutputVersion}};
    }
    const std::array values{abi::Value{proof.version.bytes()}, abi::Value{proof.stateRoot.bytes()},
        abi::Value{proof.messagePasserStorageRoot.bytes()}, abi::Value{proof.latestBlockHash.bytes()}};
    const auto encoded = abi::encode(values);
    if (!encoded) {
        return std::unexpected{Failure{encoded.error()}};
    }
    const auto digest = provider.digest(std::as_bytes(std::span{*encoded}));
    if (!digest) {
        return std::unexpected{Failure{digest.error()}};
    }
    return *digest;
}

auto proveWithdrawalV180(const PortalRoute& route, const Withdrawal& withdrawal,
    const core::Hash256& expectedWithdrawalHash, const core::UInt256& disputeGameIndex,
    const OutputRootProof& outputRoot, const core::Hash256& expectedOutputRoot,
    std::span<const std::vector<std::uint8_t>> proofNodes,
    const crypto::KeccakProvider& provider) -> std::expected<contract::Call, Failure>
{
    if (proofNodes.empty()) {
        return std::unexpected{Failure{Error::EmptyProof}};
    }
    if (proofNodes.size() > maximumProofNodes) {
        return std::unexpected{Failure{Error::SizeLimit}};
    }
    std::size_t remaining = maximumProofBytes;
    for (const auto& node : proofNodes) {
        if (node.empty()) {
            return std::unexpected{Failure{Error::EmptyProof}};
        }
        if (node.size() > remaining) {
            return std::unexpected{Failure{Error::SizeLimit}};
        }
        remaining -= node.size();
    }
    const auto checked = checkIdentity(route, withdrawal, expectedWithdrawalHash, provider);
    if (!checked) {
        return std::unexpected{checked.error()};
    }
    const auto root = hashOutputRootV0(outputRoot, provider);
    if (!root) {
        return std::unexpected{root.error()};
    }
    if (expectedOutputRoot == zeroHash || *root != expectedOutputRoot) {
        return std::unexpected{Failure{Error::HashMismatch}};
    }
    const auto word = scalar(abi::ScalarKind::FixedBytes, 32);
    const auto schema = tuple({withdrawalSchema(), scalar(abi::ScalarKind::Unsigned, 256),
        tuple({word, word, word, word}),
        {.kind = aggregate::Kind::DynamicArray, .children = {scalar(abi::ScalarKind::DynamicBytes)}}});
    aggregate::Node::Children nodes;
    nodes.reserve(proofNodes.size());
    for (const auto& node : proofNodes) {
        nodes.push_back({abi::ScalarValue{abi::Bytes{node.begin(), node.end()}}});
    }
    const aggregate::Node value{aggregate::Node::Children{withdrawalNode(withdrawal),
        {abi::ScalarValue{disputeGameIndex}},
        {aggregate::Node::Children{hashNode(outputRoot.version), hashNode(outputRoot.stateRoot),
            hashNode(outputRoot.messagePasserStorageRoot), hashNode(outputRoot.latestBlockHash)}},
        {std::move(nodes)}}};
    return aggregateCall(route.portal, {0x48, 0x70, 0x49, 0x6f}, schema, value);
}

auto finalizeWithdrawalV180(const PortalRoute& route, const Withdrawal& withdrawal,
    const core::Hash256& expectedWithdrawalHash, const core::Address& proofSubmitter,
    const crypto::KeccakProvider& provider) -> std::expected<contract::Call, Failure>
{
    if (proofSubmitter == zeroAddress) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    const auto checked = checkIdentity(route, withdrawal, expectedWithdrawalHash, provider);
    if (!checked) {
        return std::unexpected{checked.error()};
    }
    const auto schema = tuple({withdrawalSchema(), scalar(abi::ScalarKind::Address)});
    const aggregate::Node value{aggregate::Node::Children{
        withdrawalNode(withdrawal), {abi::ScalarValue{proofSubmitter}}}};
    return aggregateCall(route.portal, {0x43, 0xca, 0x1c, 0x50}, schema, value);
}

auto checkWithdrawalV180(const PortalRoute& route, const core::Hash256& hash,
    const core::Address& proofSubmitter) -> std::expected<contract::Call, Failure>
{
    if (!portalRouteValid(route)) {
        return std::unexpected{Failure{Error::UnsupportedRoute}};
    }
    if (hash == zeroHash || proofSubmitter == zeroAddress) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    const std::array values{abi::Value{hash.bytes()}, abi::Value{proofSubmitter}};
    return prepare(route.portal, {0x71, 0xc1, 0x56, 0x6e}, values);
}

}
