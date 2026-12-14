module;

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <utility>
#include <variant>
#include <vector>

module onchain.evm.contract.defi;

import onchain.core;
import onchain.encoding.abi;
import onchain.encoding.abi.aggregate;
import onchain.evm.contract;

namespace onchain::evm::contract::defi {

namespace {

namespace abi = encoding::abi;
namespace aggregate = abi::aggregate;
using Selector = std::array<std::uint8_t, 4>;

constexpr core::Address zeroAddress{core::Address::Bytes{}};

auto number(std::uint64_t value) noexcept -> core::UInt256
{
    core::UInt256::Bytes bytes{};
    for (std::size_t i = bytes.size(); i > bytes.size() - 8;) {
        --i;
        bytes[i] = static_cast<std::uint8_t>(value & 0xffu);
        value >>= 8u;
    }
    return core::UInt256{bytes};
}

auto finiteAmount(const core::UInt256& amount) noexcept -> bool
{
    return amount != core::UInt256{} &&
        !std::ranges::all_of(amount.bytes(), [](auto byte) { return byte == 0xffu; });
}

auto validIdentity(Target target, const core::Address& other) noexcept -> bool
{
    return target.chainId != core::UInt256{} && target.address != zeroAddress &&
        other != zeroAddress;
}

auto validPair(const core::Address& a, const core::Address& b) noexcept -> bool
{
    return a != zeroAddress && b != zeroAddress && a != b;
}

auto validPath(std::span<const core::Address> path) -> bool
{
    if (path.size() < 2 || path.size() > uniswap_v2::maximumPathTokens) {
        return false;
    }
    for (std::size_t i = 0; i < path.size(); ++i) {
        const auto prior = path.first(i);
        if (path[i] == zeroAddress || std::ranges::find(prior, path[i]) != prior.end()) {
            return false;
        }
    }
    return true;
}

auto validLimit(const LiquidityLimit& limit) -> bool
{
    return finiteAmount(limit.desired) && finiteAmount(limit.minimum) &&
        limit.desired.checkedSubtract(limit.minimum).has_value();
}

auto bind(Target target, const Selector& selector, std::expected<abi::Bytes, abi::Error> encoded)
    -> PreparedCall
{
    if (!encoded) {
        return std::unexpected{Failure{encoded.error()}};
    }
    auto call = contract::bindCall(target, selector, *encoded);
    if (!call) {
        return std::unexpected{Failure{call.error()}};
    }
    return std::move(*call);
}

auto flat(Target target, const Selector& selector, std::span<const abi::Value> values)
    -> PreparedCall
{
    return bind(target, selector, abi::encode(values));
}

auto scalar(abi::ScalarKind kind, std::uint16_t width = 0) -> aggregate::Schema
{
    return {.kind = aggregate::Kind::Scalar, .scalar = {kind, width}};
}

auto array(aggregate::Schema element) -> aggregate::Schema
{
    return {.kind = aggregate::Kind::DynamicArray, .children = {std::move(element)}};
}

auto tuple(std::vector<aggregate::Schema> children) -> aggregate::Schema
{
    return {.kind = aggregate::Kind::Tuple, .children = std::move(children)};
}

auto pathNode(std::span<const core::Address> path) -> aggregate::Node
{
    aggregate::Node::Children nodes;
    nodes.reserve(path.size());
    for (const auto& token : path) {
        nodes.push_back({abi::ScalarValue{token}});
    }
    return {std::move(nodes)};
}

auto validateLending(Target pool, const core::Address& asset, const core::UInt256& amount,
    const core::Address& account) -> std::expected<void, Failure>
{
    if (!validIdentity(pool, account) || asset == zeroAddress) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    if (!finiteAmount(amount)) {
        return std::unexpected{Failure{Error::InvalidAmount}};
    }
    return {};
}

}

namespace uniswap_v2 {

auto getAmountsOut(Target router, const core::UInt256& amountIn,
    std::span<const core::Address> path) -> PreparedCall
{
    if (!validIdentity(router, router.address)) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    if (!finiteAmount(amountIn)) {
        return std::unexpected{Failure{Error::InvalidAmount}};
    }
    if (!validPath(path)) {
        return std::unexpected{Failure{Error::InvalidPath}};
    }
    const auto schema = tuple({scalar(abi::ScalarKind::Unsigned, 256),
        array(scalar(abi::ScalarKind::Address))});
    const aggregate::Node value{aggregate::Node::Children{
        {abi::ScalarValue{amountIn}}, pathNode(path)}};
    return bind(router, {0xd0, 0x6c, 0xa6, 0x1f}, aggregate::encode(schema, value));
}

auto decodeAmountsOut(std::span<const std::uint8_t> result,
    const core::UInt256& expectedInput, std::size_t expectedPathTokens)
    -> std::expected<std::vector<core::UInt256>, Failure>
{
    if (!finiteAmount(expectedInput) || expectedPathTokens < 2 ||
        expectedPathTokens > maximumPathTokens || result.size() != (2 + expectedPathTokens) * 32) {
        return std::unexpected{Failure{Error::InvalidResult}};
    }
    const auto schema = tuple({array(scalar(abi::ScalarKind::Unsigned, 256))});
    const auto value = aggregate::decode(schema, result);
    if (!value) {
        return std::unexpected{Failure{value.error()}};
    }
    const auto& nodes = std::get<aggregate::Node::Children>(
        std::get<aggregate::Node::Children>(value->data).front().data);
    if (nodes.size() != expectedPathTokens) {
        return std::unexpected{Failure{Error::InvalidResult}};
    }
    std::vector<core::UInt256> amounts;
    amounts.reserve(nodes.size());
    for (const auto& node : nodes) {
        const auto amount = std::get<core::UInt256>(std::get<abi::ScalarValue>(node.data));
        if (!finiteAmount(amount)) {
            return std::unexpected{Failure{Error::InvalidResult}};
        }
        amounts.push_back(amount);
    }
    if (amounts.front() != expectedInput) {
        return std::unexpected{Failure{Error::InvalidResult}};
    }
    return amounts;
}

auto swapExactTokensForTokens(Target router, const core::UInt256& amountIn,
    const core::UInt256& minimumOut, std::span<const core::Address> path,
    const core::Address& recipient, Deadline deadline) -> PreparedCall
{
    if (!validIdentity(router, recipient)) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    if (!finiteAmount(amountIn) || !finiteAmount(minimumOut)) {
        return std::unexpected{Failure{Error::InvalidAmount}};
    }
    if (!validPath(path)) {
        return std::unexpected{Failure{Error::InvalidPath}};
    }
    if (deadline.expiresSeconds <= deadline.observedSeconds) {
        return std::unexpected{Failure{Error::Expired}};
    }
    const auto uint = scalar(abi::ScalarKind::Unsigned, 256);
    const auto schema = tuple({uint, uint, array(scalar(abi::ScalarKind::Address)),
        scalar(abi::ScalarKind::Address), uint});
    const aggregate::Node value{aggregate::Node::Children{{abi::ScalarValue{amountIn}},
        {abi::ScalarValue{minimumOut}}, pathNode(path), {abi::ScalarValue{recipient}},
        {abi::ScalarValue{number(deadline.expiresSeconds)}}}};
    return bind(router, {0x38, 0xed, 0x17, 0x39}, aggregate::encode(schema, value));
}

auto addLiquidity(Target router, const core::Address& tokenA, const core::Address& tokenB,
    const LiquidityLimit& a, const LiquidityLimit& b, const core::Address& recipient,
    Deadline deadline) -> PreparedCall
{
    if (!validIdentity(router, recipient) || !validPair(tokenA, tokenB)) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    if (!validLimit(a) || !validLimit(b)) {
        return std::unexpected{Failure{Error::InvalidAmount}};
    }
    if (deadline.expiresSeconds <= deadline.observedSeconds) {
        return std::unexpected{Failure{Error::Expired}};
    }
    const std::array values{abi::Value{tokenA}, abi::Value{tokenB},
        abi::Value{a.desired}, abi::Value{b.desired}, abi::Value{a.minimum},
        abi::Value{b.minimum}, abi::Value{recipient}, abi::Value{number(deadline.expiresSeconds)}};
    return flat(router, {0xe8, 0xe3, 0x37, 0x00}, values);
}

auto removeLiquidity(Target router, const core::Address& tokenA, const core::Address& tokenB,
    const core::UInt256& liquidity, const core::UInt256& minimumA, const core::UInt256& minimumB,
    const core::Address& recipient, Deadline deadline) -> PreparedCall
{
    if (!validIdentity(router, recipient) || !validPair(tokenA, tokenB)) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    if (!finiteAmount(liquidity) || !finiteAmount(minimumA) || !finiteAmount(minimumB)) {
        return std::unexpected{Failure{Error::InvalidAmount}};
    }
    if (deadline.expiresSeconds <= deadline.observedSeconds) {
        return std::unexpected{Failure{Error::Expired}};
    }
    const std::array values{abi::Value{tokenA}, abi::Value{tokenB},
        abi::Value{liquidity}, abi::Value{minimumA}, abi::Value{minimumB},
        abi::Value{recipient}, abi::Value{number(deadline.expiresSeconds)}};
    return flat(router, {0xba, 0xa2, 0xab, 0xde}, values);
}

}

namespace aave_v3 {

auto supply(Target pool, const core::Address& asset, const core::UInt256& amount,
    const core::Address& beneficiary, std::uint16_t referralCode) -> PreparedCall
{
    const auto checked = validateLending(pool, asset, amount, beneficiary);
    if (!checked) {
        return std::unexpected{checked.error()};
    }
    const std::array values{abi::Value{asset}, abi::Value{amount},
        abi::Value{beneficiary}, abi::Value{number(referralCode)}};
    return flat(pool, {0x61, 0x7b, 0xa0, 0x37}, values);
}

auto withdraw(Target pool, const core::Address& asset, const core::UInt256& amount,
    const core::Address& recipient) -> PreparedCall
{
    const auto checked = validateLending(pool, asset, amount, recipient);
    if (!checked) {
        return std::unexpected{checked.error()};
    }
    const std::array values{abi::Value{asset}, abi::Value{amount}, abi::Value{recipient}};
    return flat(pool, {0x69, 0x32, 0x8d, 0xec}, values);
}

auto borrowVariable(Target pool, const core::Address& asset, const core::UInt256& amount,
    const core::Address& beneficiary, std::uint16_t referralCode) -> PreparedCall
{
    const auto checked = validateLending(pool, asset, amount, beneficiary);
    if (!checked) {
        return std::unexpected{checked.error()};
    }
    const std::array values{abi::Value{asset}, abi::Value{amount}, abi::Value{number(2)},
        abi::Value{number(referralCode)}, abi::Value{beneficiary}};
    return flat(pool, {0xa4, 0x15, 0xbc, 0xad}, values);
}

auto repayVariable(Target pool, const core::Address& asset, const core::UInt256& amount,
    const core::Address& beneficiary) -> PreparedCall
{
    const auto checked = validateLending(pool, asset, amount, beneficiary);
    if (!checked) {
        return std::unexpected{checked.error()};
    }
    const std::array values{abi::Value{asset}, abi::Value{amount}, abi::Value{number(2)},
        abi::Value{beneficiary}};
    return flat(pool, {0x57, 0x3a, 0xde, 0x81}, values);
}

auto getUserAccountData(Target pool, const core::Address& user) -> PreparedCall
{
    if (!validIdentity(pool, user)) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    const std::array values{abi::Value{user}};
    return flat(pool, {0xbf, 0x92, 0x85, 0x7c}, values);
}

auto decodeAccountData(std::span<const std::uint8_t> result)
    -> std::expected<AccountData, Failure>
{
    constexpr std::array types{abi::Type::UInt256, abi::Type::UInt256, abi::Type::UInt256,
        abi::Type::UInt256, abi::Type::UInt256, abi::Type::UInt256};
    const auto values = abi::decode(types, result);
    if (!values) {
        return std::unexpected{Failure{values.error()}};
    }
    const auto threshold = std::get<core::UInt256>((*values)[3]);
    const auto ltv = std::get<core::UInt256>((*values)[4]);
    if (!number(10000).checkedSubtract(threshold) || !threshold.checkedSubtract(ltv)) {
        return std::unexpected{Failure{Error::InvalidResult}};
    }
    return AccountData{std::get<core::UInt256>((*values)[0]),
        std::get<core::UInt256>((*values)[1]), std::get<core::UInt256>((*values)[2]),
        threshold, ltv, std::get<core::UInt256>((*values)[5])};
}

}

}
