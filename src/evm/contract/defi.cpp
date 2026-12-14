module;

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <span>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

module onchain.evm.contract.defi;

import onchain.core;
import onchain.crypto;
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

auto fits(const core::UInt256& value, std::size_t bytes) noexcept -> bool
{
    const auto word = value.bytes();
    return std::ranges::all_of(std::span{word}.first(word.size() - bytes),
        [](auto byte) { return byte == 0; });
}

auto signedTick(std::int32_t tick) noexcept -> abi::SignedWord
{
    abi::SignedWord word{};
    word.bytes.fill(tick < 0 ? 0xff : 0);
    const auto bits = static_cast<std::uint32_t>(tick);
    for (std::size_t i = 0; i < 4; ++i) {
        word.bytes[31 - i] = static_cast<std::uint8_t>(bits >> (8 * i));
    }
    return word;
}

auto expired(Deadline deadline) noexcept -> bool
{
    return deadline.expiresSeconds <= deadline.observedSeconds;
}

auto typed(Target target, const Selector& selector,
    std::span<const abi::ScalarType> types, std::span<const abi::ScalarValue> values)
    -> PreparedCall
{
    return bind(target, selector, abi::encodeScalars(types, values));
}

constexpr abi::ScalarType u256{abi::ScalarKind::Unsigned, 256};
constexpr abi::ScalarType u128{abi::ScalarKind::Unsigned, 128};
constexpr abi::ScalarType u160{abi::ScalarKind::Unsigned, 160};
constexpr abi::ScalarType u24{abi::ScalarKind::Unsigned, 24};
constexpr abi::ScalarType i24{abi::ScalarKind::Signed, 24};
constexpr abi::ScalarType addr{abi::ScalarKind::Address, 0};


auto read24(std::span<const std::uint8_t, 3> bytes) noexcept -> std::uint32_t
{
    return (static_cast<std::uint32_t>(bytes[0]) << 16u) |
        (static_cast<std::uint32_t>(bytes[1]) << 8u) | bytes[2];
}

auto signed24(std::span<const std::uint8_t, 3> bytes) noexcept -> std::int32_t
{
    const auto value = static_cast<std::int32_t>(read24(bytes));
    return value >= 0x800000 ? value - 0x1000000 : value;
}



auto explicitRecipient(const core::Address& recipient) noexcept -> bool
{
    const auto bytes = recipient.bytes();
    return recipient != zeroAddress &&
        !(std::ranges::all_of(std::span{bytes}.first(19), [](auto byte) { return byte == 0; }) &&
            (bytes.back() == 1 || bytes.back() == 2));
}



auto positionRead(Target manager, const core::UInt256& tokenId, const Selector& selector)
    -> PreparedCall
{
    if (!validIdentity(manager, manager.address) || !finiteAmount(tokenId)) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    const std::array values{abi::Value{tokenId}};
    return flat(manager, selector, values);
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

namespace uniswap_v3 {

namespace {

auto validDirection(Direction direction) noexcept -> bool
{
    return direction == Direction::ExactInput || direction == Direction::ExactOutput;
}

auto validFee(std::uint32_t fee) noexcept -> bool
{
    return fee > 0 && fee < 1000000;
}

auto validRange(const PositionRange& range) noexcept -> bool
{
    return validPair(range.token0, range.token1) &&
        std::ranges::lexicographical_compare(range.token0.bytes(), range.token1.bytes()) &&
        validFee(range.fee) && range.tickSpacing > 0 && range.tickSpacing <= 16383 &&
        range.tickLower >= -887272 && range.tickUpper <= 887272 &&
        range.tickLower < range.tickUpper &&
        range.tickLower % range.tickSpacing == 0 && range.tickUpper % range.tickSpacing == 0;
}


}

auto packPath(std::span<const core::Address> tokens, std::span<const std::uint32_t> fees,
    Direction direction) -> std::expected<std::vector<std::uint8_t>, Error>
{
    if (!validDirection(direction) || !validPath(tokens) ||
        fees.size() != tokens.size() - 1 ||
        !std::ranges::all_of(fees, validFee)) {
        return std::unexpected{Error::InvalidPath};
    }
    std::vector<std::uint8_t> bytes;
    bytes.reserve(20 + 23 * fees.size());
    const bool reverse = direction == Direction::ExactOutput;
    for (std::size_t i = 0; i < tokens.size(); ++i) {
        const auto token = tokens[reverse ? tokens.size() - 1 - i : i].bytes();
        bytes.insert(bytes.end(), token.begin(), token.end());
        if (i < fees.size()) {
            const auto fee = fees[reverse ? fees.size() - 1 - i : i];
            bytes.push_back(static_cast<std::uint8_t>(fee >> 16));
            bytes.push_back(static_cast<std::uint8_t>(fee >> 8));
            bytes.push_back(static_cast<std::uint8_t>(fee));
        }
    }
    return bytes;
}

auto swap(Target router, std::span<const core::Address> tokens,
    std::span<const std::uint32_t> fees, Direction direction,
    const core::UInt256& amount, const core::UInt256& limit,
    const core::Address& recipient, Deadline deadline) -> PreparedCall
{
    if (!validIdentity(router, recipient)) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    if (!finiteAmount(amount) || !finiteAmount(limit)) {
        return std::unexpected{Failure{Error::InvalidAmount}};
    }
    if (expired(deadline)) {
        return std::unexpected{Failure{Error::Expired}};
    }
    auto path = packPath(tokens, fees, direction);
    if (!path) {
        return std::unexpected{Failure{path.error()}};
    }
    const auto uint = scalar(abi::ScalarKind::Unsigned, 256);
    const auto schema = tuple({tuple({scalar(abi::ScalarKind::DynamicBytes),
        scalar(abi::ScalarKind::Address), uint, uint, uint})});
    const aggregate::Node value{aggregate::Node::Children{
        {aggregate::Node::Children{{abi::ScalarValue{std::move(*path)}},
            {abi::ScalarValue{recipient}}, {abi::ScalarValue{number(deadline.expiresSeconds)}},
            {abi::ScalarValue{amount}}, {abi::ScalarValue{limit}}}}}};
    const auto selector = direction == Direction::ExactInput
        ? Selector{0xc0, 0x4b, 0x8d, 0x59} : Selector{0xf2, 0x8c, 0x04, 0x98};
    return bind(router, selector, aggregate::encode(schema, value));
}

auto quote(Target quoter, std::span<const core::Address> tokens,
    std::span<const std::uint32_t> fees, Direction direction,
    const core::UInt256& amount) -> PreparedCall
{
    if (!validIdentity(quoter, quoter.address)) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    if (!finiteAmount(amount)) {
        return std::unexpected{Failure{Error::InvalidAmount}};
    }
    auto path = packPath(tokens, fees, direction);
    if (!path) {
        return std::unexpected{Failure{path.error()}};
    }
    const std::array values{abi::Value{std::move(*path)}, abi::Value{amount}};
    const auto selector = direction == Direction::ExactInput
        ? Selector{0xcd, 0xca, 0x17, 0x53} : Selector{0x2f, 0x80, 0xbb, 0x1d};
    return flat(quoter, selector, values);
}

auto decodeQuote(std::span<const std::uint8_t> result, std::size_t expectedHops)
    -> std::expected<Quote, Failure>
{
    if (expectedHops == 0 || expectedHops > maximumHops ||
        result.size() != (6 + 2 * expectedHops) * 32) {
        return std::unexpected{Failure{Error::InvalidResult}};
    }
    const auto uint = scalar(abi::ScalarKind::Unsigned, 256);
    const auto schema = tuple({uint, array(scalar(abi::ScalarKind::Unsigned, 160)),
        array(scalar(abi::ScalarKind::Unsigned, 32)), uint});
    const auto decoded = aggregate::decode(schema, result);
    if (!decoded) {
        return std::unexpected{Failure{decoded.error()}};
    }
    const auto& fields = std::get<aggregate::Node::Children>(decoded->data);
    const auto read = [](const aggregate::Node& node) {
        return std::get<core::UInt256>(std::get<abi::ScalarValue>(node.data));
    };
    const auto& prices = std::get<aggregate::Node::Children>(fields[1].data);
    const auto& ticks = std::get<aggregate::Node::Children>(fields[2].data);
    if (prices.size() != expectedHops || ticks.size() != expectedHops ||
        !finiteAmount(read(fields[0]))) {
        return std::unexpected{Failure{Error::InvalidResult}};
    }
    Quote quoteResult{read(fields[0]), {}, {}, read(fields[3])};
    for (std::size_t i = 0; i < expectedHops; ++i) {
        const auto price = read(prices[i]);
        if (price == core::UInt256{}) {
            return std::unexpected{Failure{Error::InvalidResult}};
        }
        quoteResult.sqrtPricesX96.push_back(price);
        const auto bytes = read(ticks[i]).bytes();
        std::uint32_t count{};
        for (std::size_t j = 28; j < bytes.size(); ++j) {
            count = (count << 8u) | bytes[j];
        }
        quoteResult.initializedTicksCrossed.push_back(count);
    }
    return quoteResult;
}

auto swapSingle(Target router, const core::Address& tokenIn, const core::Address& tokenOut,
    std::uint32_t fee, Direction direction, const core::UInt256& amount,
    const core::UInt256& limit, const core::UInt256& sqrtPriceLimitX96,
    const core::Address& recipient, Deadline deadline) -> PreparedCall
{
    if (!validIdentity(router, recipient) || !validPair(tokenIn, tokenOut)) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    if (!validFee(fee) || !validDirection(direction)) {
        return std::unexpected{Failure{Error::InvalidPath}};
    }
    if (!finiteAmount(amount) || !finiteAmount(limit) ||
        !fits(sqrtPriceLimitX96, 20) ||
        (direction == Direction::ExactInput && sqrtPriceLimitX96 == core::UInt256{}) ||
        (direction == Direction::ExactOutput && sqrtPriceLimitX96 != core::UInt256{})) {
        return std::unexpected{Failure{Error::InvalidAmount}};
    }
    if (expired(deadline)) {
        return std::unexpected{Failure{Error::Expired}};
    }
    constexpr std::array types{addr, addr, u24, addr, u256, u256, u256, u160};
    const std::array values{abi::ScalarValue{tokenIn}, abi::ScalarValue{tokenOut},
        abi::ScalarValue{number(fee)}, abi::ScalarValue{recipient},
        abi::ScalarValue{number(deadline.expiresSeconds)}, abi::ScalarValue{amount},
        abi::ScalarValue{limit}, abi::ScalarValue{sqrtPriceLimitX96}};
    const auto selector = direction == Direction::ExactInput
        ? Selector{0x41, 0x4b, 0xf3, 0x89} : Selector{0xdb, 0x3e, 0x21, 0x98};
    return typed(router, selector, types, values);
}

namespace {

auto router02Wrap(Target router, PreparedCall inner, Deadline deadline) -> PreparedCall
{
    if (!inner) {
        return std::unexpected{inner.error()};
    }
    const auto bytes = scalar(abi::ScalarKind::DynamicBytes);
    const auto schema = tuple({scalar(abi::ScalarKind::Unsigned, 256), array(bytes)});
    const aggregate::Node value{aggregate::Node::Children{
        {abi::ScalarValue{number(deadline.expiresSeconds)}},
        {aggregate::Node::Children{{abi::ScalarValue{std::move(inner->calldata)}}}}}};
    return bind(router, {0x5a, 0xe4, 0x01, 0xdc}, aggregate::encode(schema, value));
}

}

auto swapRouter02(Target router, std::span<const core::Address> tokens,
    std::span<const std::uint32_t> fees, Direction direction,
    const core::UInt256& amount, const core::UInt256& limit,
    const core::Address& recipient, Deadline deadline) -> PreparedCall
{
    if (!validIdentity(router, recipient) || !explicitRecipient(recipient) ||
        recipient == router.address) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    if (!finiteAmount(amount) || !finiteAmount(limit) || amount.bytes()[0] >= 0x80u) {
        return std::unexpected{Failure{Error::InvalidAmount}};
    }
    if (expired(deadline)) {
        return std::unexpected{Failure{Error::Expired}};
    }
    auto path = packPath(tokens, fees, direction);
    if (!path) {
        return std::unexpected{Failure{path.error()}};
    }
    const auto uint = scalar(abi::ScalarKind::Unsigned, 256);
    const auto schema = tuple({tuple({scalar(abi::ScalarKind::DynamicBytes),
        scalar(abi::ScalarKind::Address), uint, uint})});
    const aggregate::Node value{aggregate::Node::Children{
        {aggregate::Node::Children{{abi::ScalarValue{std::move(*path)}},
            {abi::ScalarValue{recipient}}, {abi::ScalarValue{amount}},
            {abi::ScalarValue{limit}}}}}};
    const auto selector = direction == Direction::ExactInput
        ? Selector{0xb8, 0x58, 0x18, 0x3f} : Selector{0x09, 0xb8, 0x13, 0x46};
    return router02Wrap(router, bind(router, selector, aggregate::encode(schema, value)), deadline);
}

auto swapSingleRouter02(Target router, const core::Address& tokenIn,
    const core::Address& tokenOut, std::uint32_t fee, Direction direction,
    const core::UInt256& amount, const core::UInt256& limit,
    const core::UInt256& sqrtPriceLimitX96, const core::Address& recipient,
    Deadline deadline) -> PreparedCall
{
    if (!validIdentity(router, recipient) || !explicitRecipient(recipient) ||
        recipient == router.address || !validPair(tokenIn, tokenOut)) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    if (!validFee(fee) || !validDirection(direction)) {
        return std::unexpected{Failure{Error::InvalidPath}};
    }
    if (!finiteAmount(amount) || !finiteAmount(limit) || amount.bytes()[0] >= 0x80u ||
        !fits(sqrtPriceLimitX96, 20) ||
        (direction == Direction::ExactInput && sqrtPriceLimitX96 == core::UInt256{}) ||
        (direction == Direction::ExactOutput && sqrtPriceLimitX96 != core::UInt256{})) {
        return std::unexpected{Failure{Error::InvalidAmount}};
    }
    if (expired(deadline)) {
        return std::unexpected{Failure{Error::Expired}};
    }
    constexpr std::array types{addr, addr, u24, addr, u256, u256, u160};
    const std::array values{abi::ScalarValue{tokenIn}, abi::ScalarValue{tokenOut},
        abi::ScalarValue{number(fee)}, abi::ScalarValue{recipient},
        abi::ScalarValue{amount}, abi::ScalarValue{limit}, abi::ScalarValue{sqrtPriceLimitX96}};
    const auto selector = direction == Direction::ExactInput
        ? Selector{0x04, 0xe4, 0x5a, 0xaf} : Selector{0x50, 0x23, 0xb4, 0xdf};
    return router02Wrap(router, typed(router, selector, types, values), deadline);
}

auto decodeRouter02Result(std::span<const std::uint8_t> result, Direction direction,
    const core::UInt256& limit) -> std::expected<core::UInt256, Failure>
{
    if (!validDirection(direction) || !finiteAmount(limit) || result.size() != 160) {
        return std::unexpected{Failure{Error::InvalidResult}};
    }
    const auto schema = tuple({array(scalar(abi::ScalarKind::DynamicBytes))});
    const auto decoded = aggregate::decode(schema, result);
    if (!decoded) {
        return std::unexpected{Failure{decoded.error()}};
    }
    const auto& nodes = std::get<aggregate::Node::Children>(
        std::get<aggregate::Node::Children>(decoded->data).front().data);
    if (nodes.size() != 1) {
        return std::unexpected{Failure{Error::InvalidResult}};
    }
    const auto& bytes = std::get<abi::Bytes>(std::get<abi::ScalarValue>(nodes.front().data));
    const auto values = abi::decodeScalars(std::array{u256}, bytes);
    if (!values) {
        return std::unexpected{Failure{values.error()}};
    }
    const auto amount = std::get<core::UInt256>(values->front());
    if (!finiteAmount(amount) || (direction == Direction::ExactInput
        ? !amount.checkedSubtract(limit) : !limit.checkedSubtract(amount))) {
        return std::unexpected{Failure{Error::InvalidResult}};
    }
    return amount;
}

auto positions(Target manager, const core::UInt256& tokenId) -> PreparedCall
{
    return positionRead(manager, tokenId, {0x99, 0xfb, 0xab, 0x88});
}

auto decodePosition(std::span<const std::uint8_t> result, std::int32_t tickSpacing)
    -> std::expected<Position, Failure>
{
    constexpr std::array types{abi::ScalarType{abi::ScalarKind::Unsigned, 96},
        addr, addr, addr, u24, i24, i24, u128, u256, u256, u128, u128};
    const auto values = abi::decodeScalars(types, result);
    if (!values) {
        return std::unexpected{Failure{values.error()}};
    }
    const auto& fields = *values;
    const auto fee = std::get<core::UInt256>(fields[4]).bytes();
    const auto lower = std::get<abi::SignedWord>(fields[5]).bytes;
    const auto upper = std::get<abi::SignedWord>(fields[6]).bytes;
    const PositionRange range{std::get<core::Address>(fields[2]), std::get<core::Address>(fields[3]),
        read24(std::span{fee}.last<3>()), signed24(std::span{lower}.last<3>()),
        signed24(std::span{upper}.last<3>()), tickSpacing};
    if (!validRange(range)) {
        return std::unexpected{Failure{Error::InvalidResult}};
    }
    return Position{std::get<core::UInt256>(fields[0]), std::get<core::Address>(fields[1]),
        range.token0, range.token1, range.fee, range.tickLower, range.tickUpper,
        std::get<core::UInt256>(fields[7]), std::get<core::UInt256>(fields[8]),
        std::get<core::UInt256>(fields[9]), std::get<core::UInt256>(fields[10]),
        std::get<core::UInt256>(fields[11])};
}

auto mint(Target manager, const PositionRange& range, const LiquidityLimit& a,
    const LiquidityLimit& b, const core::Address& recipient, Deadline deadline) -> PreparedCall
{
    if (!validIdentity(manager, recipient) || !validRange(range)) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    if (!validLimit(a) || !validLimit(b)) {
        return std::unexpected{Failure{Error::InvalidAmount}};
    }
    if (expired(deadline)) {
        return std::unexpected{Failure{Error::Expired}};
    }
    constexpr std::array types{addr, addr, u24, i24, i24, u256, u256, u256, u256, addr, u256};
    const std::array values{abi::ScalarValue{range.token0}, abi::ScalarValue{range.token1},
        abi::ScalarValue{number(range.fee)}, abi::ScalarValue{signedTick(range.tickLower)},
        abi::ScalarValue{signedTick(range.tickUpper)}, abi::ScalarValue{a.desired},
        abi::ScalarValue{b.desired}, abi::ScalarValue{a.minimum}, abi::ScalarValue{b.minimum},
        abi::ScalarValue{recipient}, abi::ScalarValue{number(deadline.expiresSeconds)}};
    return typed(manager, {0x88, 0x31, 0x64, 0x56}, types, values);
}

auto increaseLiquidity(Target manager, const core::UInt256& tokenId,
    const LiquidityLimit& a, const LiquidityLimit& b, Deadline deadline) -> PreparedCall
{
    if (!validIdentity(manager, manager.address) || !finiteAmount(tokenId)) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    if (!validLimit(a) || !validLimit(b)) {
        return std::unexpected{Failure{Error::InvalidAmount}};
    }
    if (expired(deadline)) {
        return std::unexpected{Failure{Error::Expired}};
    }
    const std::array values{abi::Value{tokenId}, abi::Value{a.desired}, abi::Value{b.desired},
        abi::Value{a.minimum}, abi::Value{b.minimum}, abi::Value{number(deadline.expiresSeconds)}};
    return flat(manager, {0x21, 0x9f, 0x5d, 0x17}, values);
}

auto decreaseLiquidity(Target manager, const core::UInt256& tokenId,
    const core::UInt256& liquidity, const core::UInt256& minimum0,
    const core::UInt256& minimum1, Deadline deadline) -> PreparedCall
{
    if (!validIdentity(manager, manager.address) || !finiteAmount(tokenId)) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    if (!finiteAmount(liquidity) || !fits(liquidity, 16) ||
        !finiteAmount(minimum0) || !finiteAmount(minimum1)) {
        return std::unexpected{Failure{Error::InvalidAmount}};
    }
    if (expired(deadline)) {
        return std::unexpected{Failure{Error::Expired}};
    }
    constexpr std::array types{u256, u128, u256, u256, u256};
    const std::array values{abi::ScalarValue{tokenId}, abi::ScalarValue{liquidity},
        abi::ScalarValue{minimum0}, abi::ScalarValue{minimum1},
        abi::ScalarValue{number(deadline.expiresSeconds)}};
    return typed(manager, {0x0c, 0x49, 0xcc, 0xbe}, types, values);
}

auto collect(Target manager, const core::UInt256& tokenId, const core::Address& recipient,
    const core::UInt256& maximum0, const core::UInt256& maximum1) -> PreparedCall
{
    if (!validIdentity(manager, recipient) || !finiteAmount(tokenId)) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    if (!fits(maximum0, 16) || !fits(maximum1, 16) ||
        (maximum0 == core::UInt256{} && maximum1 == core::UInt256{})) {
        return std::unexpected{Failure{Error::InvalidAmount}};
    }
    constexpr std::array types{u256, addr, u128, u128};
    const std::array values{abi::ScalarValue{tokenId}, abi::ScalarValue{recipient},
        abi::ScalarValue{maximum0}, abi::ScalarValue{maximum1}};
    return typed(manager, {0xfc, 0x6f, 0x78, 0x65}, types, values);
}

}

namespace uniswap_v4 {

namespace {

auto poolShape(const PoolKey& pool) noexcept -> bool
{
    return pool.currency1 != zeroAddress && pool.currency0 != pool.currency1 &&
        std::ranges::lexicographical_compare(pool.currency0.bytes(), pool.currency1.bytes()) &&
        pool.tickSpacing > 0 && pool.tickSpacing <= 32767;
}

auto validPool(const PoolKey& pool) noexcept -> bool
{
    return poolShape(pool) && pool.fee < 1000000 && pool.hooks == zeroAddress;
}

auto boundedDelta(const core::UInt256& amount) noexcept -> bool
{
    // Pool balance deltas and liquidity changes must fit a positive int128.
    return finiteAmount(amount) && fits(amount, 16) && amount.bytes()[16] < 0x80u;
}

auto keySchema() -> aggregate::Schema
{
    return tuple({scalar(abi::ScalarKind::Address), scalar(abi::ScalarKind::Address),
        scalar(abi::ScalarKind::Unsigned, 24), scalar(abi::ScalarKind::Signed, 24),
        scalar(abi::ScalarKind::Address)});
}

auto keyNode(const PoolKey& pool) -> aggregate::Node
{
    return {aggregate::Node::Children{{abi::ScalarValue{pool.currency0}},
        {abi::ScalarValue{pool.currency1}}, {abi::ScalarValue{number(pool.fee)}},
        {abi::ScalarValue{signedTick(pool.tickSpacing)}}, {abi::ScalarValue{pool.hooks}}}};
}

auto actionPlan(std::span<const std::uint8_t> actions,
    std::span<const abi::Bytes> parameters) -> std::expected<abi::Bytes, abi::Error>
{
    const auto bytes = scalar(abi::ScalarKind::DynamicBytes);
    const auto schema = tuple({bytes, array(bytes)});
    aggregate::Node::Children nodes;
    nodes.reserve(parameters.size());
    for (const auto& parameter : parameters) {
        nodes.push_back({abi::ScalarValue{parameter}});
    }
    const aggregate::Node value{aggregate::Node::Children{
        {abi::ScalarValue{abi::Bytes{actions.begin(), actions.end()}}}, {std::move(nodes)}}};
    return aggregate::encode(schema, value);
}

auto settleSwap(Target router, const core::Address& input, const core::Address& output,
    const core::UInt256& amount, const core::UInt256& limit, Deadline deadline,
    bool exactOutput, std::uint8_t action, const abi::Bytes& swap, bool nativeFunding = false) -> PreparedCall
{
    if ((input == zeroAddress) != nativeFunding) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    const std::array debt{abi::Value{input}, abi::Value{exactOutput ? limit : amount}};
    const std::array credit{abi::Value{output}, abi::Value{exactOutput ? amount : limit}};
    const auto settle = abi::encode(debt);
    const auto take = abi::encode(credit);
    if (!settle) {
        return std::unexpected{Failure{settle.error()}};
    }
    if (!take) {
        return std::unexpected{Failure{take.error()}};
    }

    // Exactly one swap, SETTLE_ALL, TAKE_ALL. The caller pays and receives.
    const std::array<std::uint8_t, 3> actions{
        action, 0x0c, 0x0f};
    const std::array params{swap, *settle, *take};
    auto payload = actionPlan(actions, params);
    if (!payload) {
        return std::unexpected{Failure{payload.error()}};
    }
    const auto bytes = scalar(abi::ScalarKind::DynamicBytes);
    const auto executeSchema = tuple({bytes, array(bytes), scalar(abi::ScalarKind::Unsigned, 256)});
    abi::Bytes commands{0x10};
    aggregate::Node::Children inputs{{abi::ScalarValue{std::move(*payload)}}};
    if (nativeFunding) {
        // Fixed recipient alias MSG_SENDER (address(1)); never caller-supplied.
        const auto caller = core::Address::fromHex("0x0000000000000000000000000000000000000001").value();
        const std::array refund{abi::Value{zeroAddress}, abi::Value{caller}, abi::Value{core::UInt256{}}};
        auto encoded = abi::encode(refund);
        if (!encoded) {
            return std::unexpected{Failure{encoded.error()}};
        }
        commands.push_back(0x04);
        inputs.push_back({abi::ScalarValue{std::move(*encoded)}});
    }
    const aggregate::Node execute{aggregate::Node::Children{
        {abi::ScalarValue{std::move(commands)}}, {std::move(inputs)},
        {abi::ScalarValue{number(deadline.expiresSeconds)}}}};
    return bind(router, {0x35, 0x93, 0x56, 0x4c}, aggregate::encode(executeSchema, execute));
}

auto swapPlan(Target router, const PoolKey& pool, bool zeroForOne,
    const core::UInt256& amount, const core::UInt256& limit,
    const core::UInt256& minimumHopPriceX36, Deadline deadline, bool exactOutput,
    bool nativeFunding = false, bool reviewedHook = false) -> PreparedCall
{
    if (!validIdentity(router, router.address) ||
        !(reviewedHook ? beforeSwapHookPool(pool) : validPool(pool))) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    if (!boundedDelta(amount) || !boundedDelta(limit)) {
        return std::unexpected{Failure{Error::InvalidAmount}};
    }
    if (expired(deadline)) {
        return std::unexpected{Failure{Error::Expired}};
    }

    const auto schema = tuple({tuple({keySchema(), scalar(abi::ScalarKind::Bool),
        scalar(abi::ScalarKind::Unsigned, 128), scalar(abi::ScalarKind::Unsigned, 128),
        scalar(abi::ScalarKind::Unsigned, 256), scalar(abi::ScalarKind::DynamicBytes)})});
    const aggregate::Node node{aggregate::Node::Children{
        {aggregate::Node::Children{keyNode(pool), {abi::ScalarValue{zeroForOne}},
            {abi::ScalarValue{amount}}, {abi::ScalarValue{limit}},
            {abi::ScalarValue{minimumHopPriceX36}}, {abi::ScalarValue{abi::Bytes{}}}}}}};
    const auto swap = aggregate::encode(schema, node);
    if (!swap) {
        return std::unexpected{Failure{swap.error()}};
    }
    const auto input = zeroForOne ? pool.currency0 : pool.currency1;
    const auto output = zeroForOne ? pool.currency1 : pool.currency0;
    return settleSwap(router, input, output, amount, limit, deadline, exactOutput,
        static_cast<std::uint8_t>(exactOutput ? 0x08 : 0x06), *swap, nativeFunding);
}

auto positionPlan(Target manager, std::span<const std::uint8_t> actions,
    std::span<const abi::Bytes> params, Deadline deadline, bool nativeFunding = false) -> PreparedCall
{
    abi::Bytes selectedActions{actions.begin(), actions.end()};
    std::vector<abi::Bytes> selectedParams{params.begin(), params.end()};
    if (nativeFunding) {
        const auto caller = core::Address::fromHex("0x0000000000000000000000000000000000000001").value();
        const std::array values{abi::Value{zeroAddress}, abi::Value{caller}};
        auto encoded = abi::encode(values);
        if (!encoded) {
            return std::unexpected{Failure{encoded.error()}};
        }
        selectedActions.push_back(0x14);
        selectedParams.push_back(std::move(*encoded));
    }
    auto payload = actionPlan(selectedActions, selectedParams);
    if (!payload) {
        return std::unexpected{Failure{payload.error()}};
    }
    const std::array values{abi::Value{std::move(*payload)},
        abi::Value{number(deadline.expiresSeconds)}};
    return flat(manager, {0xdd, 0x46, 0x50, 0x8f}, values);
}

}

auto poolId(const PoolKey& pool, const crypto::KeccakProvider& provider)
    -> std::expected<core::Hash256, PoolFailure>
{
    if (!validPool(pool) && !beforeSwapHookPool(pool) && !liquidityHookPool(pool)) {
        return std::unexpected{PoolFailure{Error::InvalidIdentity}};
    }
    const auto encoded = aggregate::encode(keySchema(), keyNode(pool));
    if (!encoded) {
        return std::unexpected{PoolFailure{encoded.error()}};
    }
    const auto hash = provider.digest(std::as_bytes(std::span{*encoded}));
    if (!hash) {
        return std::unexpected{PoolFailure{hash.error()}};
    }
    return *hash;
}

auto beforeSwapHookPool(const PoolKey& pool) noexcept -> bool
{
    const auto bytes = pool.hooks.bytes();
    const auto permissions = ((static_cast<std::uint32_t>(bytes[18]) << 8u) |
        bytes[19]) & 0x3fffu;
    return poolShape(pool) && pool.hooks != zeroAddress && permissions == 0x80u &&
        (pool.fee < 1000000 || pool.fee == dynamicFeeFlag);
}

auto liquidityHookPool(const PoolKey& pool) noexcept -> bool
{
    const auto bytes = pool.hooks.bytes();
    const auto permissions = ((static_cast<std::uint32_t>(bytes[18]) << 8u) |
        bytes[19]) & 0x3fffu;
    return poolShape(pool) && pool.currency0 != zeroAddress && pool.fee < 1000000 &&
        permissions == 0x0a00u;
}

auto getSlot0(Target stateView, const core::Hash256& pool) -> PreparedCall
{
    if (!validIdentity(stateView, stateView.address) || pool == core::Hash256{core::Hash256::Bytes{}}) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    const std::array values{abi::Value{pool.bytes()}};
    return flat(stateView, {0xc8, 0x15, 0x64, 0x1c}, values);
}

namespace {

auto validSlot(const Slot0& slot) noexcept -> bool
{
    return slot.sqrtPriceX96 != core::UInt256{} && fits(slot.sqrtPriceX96, 20) &&
        slot.tick >= -887272 && slot.tick <= 887272 &&
        slot.protocolFee <= 0xffffffu && (slot.protocolFee & 0xfffu) <= 1000 &&
        (slot.protocolFee >> 12u) <= 1000 && slot.lpFee <= 1000000;
}

constexpr core::Hash256 emptyHash{core::Hash256::Bytes{}};

auto hookTargetEqual(const Target& a, const Target& b) noexcept -> bool
{
    return a.chainId == b.chainId && a.address == b.address;
}

auto hookObservationEqual(const HookObservation& a, const HookObservation& b) noexcept -> bool
{
    return hookTargetEqual(a.router, b.router) && hookTargetEqual(a.manager, b.manager) &&
        a.poolId == b.poolId && a.hookCodeHash == b.hookCodeHash &&
        a.blockHash == b.blockHash && a.blockNumber == b.blockNumber &&
        a.blockUnixSeconds == b.blockUnixSeconds &&
        a.slot.sqrtPriceX96 == b.slot.sqrtPriceX96 && a.slot.tick == b.slot.tick &&
        a.slot.protocolFee == b.slot.protocolFee && a.slot.lpFee == b.slot.lpFee;
}

auto checkHookTerms(const HookSwapTerms& terms, const HookObservation& observed,
    std::uint64_t now, bool allowHookless = false) -> std::expected<void, HookFailure>
{
    const auto input = terms.zeroForOne ? terms.pool.currency0 : terms.pool.currency1;
    const bool hookless = allowHookless && validPool(terms.pool);
    if ((!hookless && !beforeSwapHookPool(terms.pool)) || input == zeroAddress ||
        !validIdentity(terms.router, terms.caller) || !validIdentity(terms.manager, terms.manager.address) ||
        terms.router.chainId != terms.manager.chainId || terms.router.address == terms.manager.address ||
        terms.router.address == terms.pool.hooks || terms.manager.address == terms.pool.hooks ||
        terms.caller == terms.pool.hooks ||
        !hookTargetEqual(terms.router, observed.router) ||
        !hookTargetEqual(terms.manager, observed.manager) || observed.poolId == emptyHash ||
        observed.blockHash == emptyHash || (hookless != (terms.expectedHookCodeHash == emptyHash)) ||
        terms.expectedHookCodeHash != observed.hookCodeHash || !validSlot(observed.slot)) {
        return std::unexpected{HookFailure{HookError::InvalidObservation}};
    }
    if (!boundedDelta(terms.amount) || !boundedDelta(terms.limit) ||
        !finiteAmount(terms.minimumHopPriceX36) ||
        (terms.direction != uniswap_v3::Direction::ExactInput &&
            terms.direction != uniswap_v3::Direction::ExactOutput)) {
        return std::unexpected{HookFailure{Failure{Error::InvalidAmount}}};
    }
    if (now < observed.blockUnixSeconds || now - observed.blockUnixSeconds > 120 ||
        terms.expiresSeconds <= now || terms.expiresSeconds - observed.blockUnixSeconds > 120) {
        return std::unexpected{HookFailure{Failure{Error::Expired}}};
    }
    if (terms.maximumObservedLpFee >= 1000000 ||
        observed.slot.lpFee > terms.maximumObservedLpFee ||
        (terms.pool.fee != dynamicFeeFlag && terms.pool.fee != observed.slot.lpFee)) {
        return std::unexpected{HookFailure{HookError::FeeBound}};
    }
    return {};
}

}

auto decodeSlot0(std::span<const std::uint8_t> result) -> std::expected<Slot0, Failure>
{
    constexpr std::array types{u160, i24, u24, u24};
    const auto values = abi::decodeScalars(types, result);
    if (!values) {
        return std::unexpected{Failure{values.error()}};
    }
    const auto tick = std::get<abi::SignedWord>((*values)[1]).bytes;
    const auto protocol = std::get<core::UInt256>((*values)[2]).bytes();
    const auto lp = std::get<core::UInt256>((*values)[3]).bytes();
    const Slot0 slot{std::get<core::UInt256>((*values)[0]),
        signed24(std::span{tick}.last<3>()), read24(std::span{protocol}.last<3>()),
        read24(std::span{lp}.last<3>())};
    if (!validSlot(slot)) {
        return std::unexpected{Failure{Error::InvalidResult}};
    }
    return slot;
}

HookSwapReview::HookSwapReview(HookSwapTerms terms, HookObservation observed, std::uint64_t now) noexcept
    : m_terms{terms}, m_observed{observed}, m_reviewedAt{now}
{
}

auto HookSwapReview::capture(const HookSwapTerms& terms, const HookObservation& observed,
    std::uint64_t now, const crypto::KeccakProvider& provider)
    -> std::expected<HookSwapReview, HookFailure>
{
    const auto intent = terms;
    const auto observation = observed;
    const auto checked = checkHookTerms(intent, observation, now);
    if (!checked) {
        return std::unexpected{checked.error()};
    }
    const auto id = poolId(intent.pool, provider);
    if (!id) {
        return std::unexpected{HookFailure{id.error()}};
    }
    if (*id != observation.poolId) {
        return std::unexpected{HookFailure{HookError::InvalidObservation}};
    }
    return HookSwapReview{intent, observation, now};
}

auto HookSwapReview::terms() const noexcept -> HookSwapTerms { return m_terms; }
auto HookSwapReview::observation() const noexcept -> HookObservation { return m_observed; }

auto HookSwapReview::prepare(const HookObservation& current, std::uint64_t now,
    HookDecision decision) const -> std::expected<contract::Call, HookFailure>
{
    if (decision != HookDecision::Approve) {
        return std::unexpected{HookFailure{HookError::NotApproved}};
    }
    if (!hookObservationEqual(m_observed, current) || now < m_reviewedAt) {
        return std::unexpected{HookFailure{HookError::ObservationChanged}};
    }
    const auto checked = checkHookTerms(m_terms, current, now);
    if (!checked) {
        return std::unexpected{checked.error()};
    }
    auto call = swapPlan(m_terms.router, m_terms.pool, m_terms.zeroForOne,
        m_terms.amount, m_terms.limit, m_terms.minimumHopPriceX36,
        {now, m_terms.expiresSeconds}, m_terms.direction == uniswap_v3::Direction::ExactOutput,
        false, true);
    if (!call) {
        return std::unexpected{HookFailure{call.error()}};
    }
    return std::move(*call);
}

auto swapExactInput(Target router, const PoolKey& pool, bool zeroForOne,
    const core::UInt256& amountIn, const core::UInt256& minimumOut,
    const core::UInt256& minimumHopPriceX36, Deadline deadline) -> PreparedCall
{
    return swapPlan(router, pool, zeroForOne, amountIn, minimumOut,
        minimumHopPriceX36, deadline, false);
}

auto swapExactOutput(Target router, const PoolKey& pool, bool zeroForOne,
    const core::UInt256& amountOut, const core::UInt256& maximumIn,
    const core::UInt256& minimumHopPriceX36, Deadline deadline) -> PreparedCall
{
    return swapPlan(router, pool, zeroForOne, amountOut, maximumIn,
        minimumHopPriceX36, deadline, true);
}

namespace {

struct RoutePath final {
    core::Address output;
    aggregate::Node path;
};

auto routePath(std::span<const PoolKey> pools, const core::Address& input,
    uniswap_v3::Direction direction, bool reviewedHooks = false) -> std::expected<RoutePath, Error>
{
    if (pools.empty() || pools.size() > maximumHops ||
        (direction != uniswap_v3::Direction::ExactInput &&
            direction != uniswap_v3::Direction::ExactOutput)) {
        return std::unexpected{Error::InvalidPath};
    }
    const bool exactOutput = direction == uniswap_v3::Direction::ExactOutput;
    std::array currencies{zeroAddress, zeroAddress, zeroAddress, zeroAddress, zeroAddress};
    static_assert(currencies.size() == maximumHops + 1);
    currencies[0] = input;
    aggregate::Node::Children nodes;
    nodes.reserve(pools.size());
    for (std::size_t i = 0; i < pools.size(); ++i) {
        const auto& pool = pools[i];
        const auto current = currencies[i];
        if ((!validPool(pool) && !(reviewedHooks && beforeSwapHookPool(pool))) ||
            (current != pool.currency0 && current != pool.currency1)) {
            return std::unexpected{Error::InvalidPath};
        }
        const auto next = current == pool.currency0 ? pool.currency1 : pool.currency0;
        const auto prior = std::span{currencies}.first(i + 1);
        if (std::ranges::find(prior, next) != prior.end()) {
            return std::unexpected{Error::InvalidPath};
        }
        currencies[i + 1] = next;
        nodes.push_back({aggregate::Node::Children{
            {abi::ScalarValue{exactOutput ? current : next}},
            {abi::ScalarValue{number(pool.fee)}},
            {abi::ScalarValue{signedTick(pool.tickSpacing)}},
            {abi::ScalarValue{pool.hooks}},
            {abi::ScalarValue{abi::Bytes{}}}}});
    }
    return RoutePath{currencies[pools.size()], {std::move(nodes)}};
}

auto pathSchema() -> aggregate::Schema
{
    return array(tuple({scalar(abi::ScalarKind::Address),
        scalar(abi::ScalarKind::Unsigned, 24), scalar(abi::ScalarKind::Signed, 24),
        scalar(abi::ScalarKind::Address), scalar(abi::ScalarKind::DynamicBytes)}));
}


}

namespace {

auto swapPathPlan(Target router, std::span<const PoolKey> pools, const core::Address& currencyIn,
    uniswap_v3::Direction direction, const core::UInt256& amount, const core::UInt256& limit,
    std::span<const core::UInt256> minimumHopPricesX36, Deadline deadline, bool nativeFunding,
    bool reviewedHooks = false) -> PreparedCall
{
    if (!validIdentity(router, router.address)) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    if (!boundedDelta(amount) || !boundedDelta(limit)) {
        return std::unexpected{Failure{Error::InvalidAmount}};
    }
    if (expired(deadline)) {
        return std::unexpected{Failure{Error::Expired}};
    }
    if (pools.size() < 2 || (!minimumHopPricesX36.empty() &&
        minimumHopPricesX36.size() != pools.size())) {
        return std::unexpected{Failure{Error::InvalidPath}};
    }
    auto route = routePath(pools, currencyIn, direction, reviewedHooks);
    if (!route) {
        return std::unexpected{Failure{route.error()}};
    }
    const bool exactOutput = direction == uniswap_v3::Direction::ExactOutput;
    aggregate::Node::Children prices;
    prices.reserve(minimumHopPricesX36.size());
    for (const auto& price : minimumHopPricesX36) {
        prices.push_back({abi::ScalarValue{price}});
    }
    const auto schema = tuple({tuple({scalar(abi::ScalarKind::Address), pathSchema(),
        array(scalar(abi::ScalarKind::Unsigned, 256)), scalar(abi::ScalarKind::Unsigned, 128),
        scalar(abi::ScalarKind::Unsigned, 128)})});
    const aggregate::Node value{aggregate::Node::Children{
        {aggregate::Node::Children{{abi::ScalarValue{exactOutput ? route->output : currencyIn}},
            std::move(route->path), {std::move(prices)}, {abi::ScalarValue{amount}},
            {abi::ScalarValue{limit}}}}}};
    const auto swap = aggregate::encode(schema, value);
    if (!swap) {
        return std::unexpected{Failure{swap.error()}};
    }
    return settleSwap(router, currencyIn, route->output, amount, limit, deadline,
        exactOutput, static_cast<std::uint8_t>(exactOutput ? 0x09 : 0x07), *swap, nativeFunding);
}

auto nativeResult(PreparedCall call, uniswap_v3::Direction direction,
    const core::UInt256& amount, const core::UInt256& limit)
    -> std::expected<NativeCall, Failure>
{
    if (!call) {
        return std::unexpected{call.error()};
    }
    return NativeCall{std::move(*call),
        direction == uniswap_v3::Direction::ExactOutput ? limit : amount};
}

}

namespace {

auto checkHookPath(const HookPathTerms& terms, std::span<const HookObservation> observed,
    std::uint64_t now) -> std::expected<void, HookFailure>
{
    if (terms.hops.size() < 2 || terms.hops.size() > maximumHops ||
        observed.size() != terms.hops.size() || terms.currencyIn == zeroAddress) {
        return std::unexpected{HookFailure{Failure{Error::InvalidPath}}};
    }
    const auto& block = observed.front();
    std::array currencies{zeroAddress, zeroAddress, zeroAddress, zeroAddress, zeroAddress};
    static_assert(currencies.size() == maximumHops + 1);
    currencies[0] = terms.currencyIn;
    bool hasHook = false;
    for (std::size_t i = 0; i < terms.hops.size(); ++i) {
        const auto& hop = terms.hops[i];
        const auto& observation = observed[i];
        const auto input = currencies[i];
        if (hop.pool.currency0 == zeroAddress ||
            (input != hop.pool.currency0 && input != hop.pool.currency1) ||
            observation.blockHash != block.blockHash ||
            observation.blockNumber != block.blockNumber ||
            observation.blockUnixSeconds != block.blockUnixSeconds) {
            return std::unexpected{HookFailure{HookError::InvalidObservation}};
        }
        const bool zeroForOne = input == hop.pool.currency0;
        const auto next = zeroForOne ? hop.pool.currency1 : hop.pool.currency0;
        const auto prior = std::span{currencies}.first(i + 1);
        if (std::ranges::find(prior, next) != prior.end()) {
            return std::unexpected{HookFailure{Failure{Error::InvalidPath}}};
        }
        currencies[i + 1] = next;
        for (const auto& previous : std::span{terms.hops}.first(i)) {
            if (previous.pool.hooks == hop.pool.hooks &&
                previous.expectedHookCodeHash != hop.expectedHookCodeHash) {
                return std::unexpected{HookFailure{HookError::InvalidObservation}};
            }
        }
        const HookSwapTerms single{terms.router, terms.manager, hop.pool, terms.caller,
            hop.expectedHookCodeHash, zeroForOne, terms.direction, terms.amount, terms.limit,
            hop.minimumHopPriceX36, hop.maximumObservedLpFee, terms.expiresSeconds};
        const auto checked = checkHookTerms(single, observation, now, true);
        if (!checked) {
            return std::unexpected{checked.error()};
        }
        hasHook = hasHook || beforeSwapHookPool(hop.pool);
    }
    if (!hasHook) {
        return std::unexpected{HookFailure{Failure{Error::InvalidPath}}};
    }
    return {};
}

}

HookPathReview::HookPathReview(HookPathTerms terms, std::vector<HookObservation> observed,
    std::uint64_t reviewedAt) noexcept
    : m_terms{std::move(terms)}, m_observed{std::move(observed)}, m_reviewedAt{reviewedAt}
{
}

auto HookPathReview::capture(const HookPathTerms& terms,
    std::span<const HookObservation> observed, std::uint64_t now,
    const crypto::KeccakProvider& provider) -> std::expected<HookPathReview, HookFailure>
{
    if (terms.hops.size() < 2 || terms.hops.size() > maximumHops ||
        observed.size() != terms.hops.size()) {
        return std::unexpected{HookFailure{Failure{Error::InvalidPath}}};
    }
    auto intent = terms;
    std::vector<HookObservation> observations{observed.begin(), observed.end()};
    const auto checked = checkHookPath(intent, observations, now);
    if (!checked) {
        return std::unexpected{checked.error()};
    }
    for (std::size_t i = 0; i < intent.hops.size(); ++i) {
        const auto id = poolId(intent.hops[i].pool, provider);
        if (!id) {
            return std::unexpected{HookFailure{id.error()}};
        }
        if (*id != observations[i].poolId) {
            return std::unexpected{HookFailure{HookError::InvalidObservation}};
        }
    }
    return HookPathReview{std::move(intent), std::move(observations), now};
}

auto HookPathReview::terms() const -> HookPathTerms { return m_terms; }
auto HookPathReview::observations() const -> std::vector<HookObservation> { return m_observed; }

auto HookPathReview::prepare(std::span<const HookObservation> current,
    std::uint64_t now, HookDecision decision) const -> std::expected<HookPathCall, HookFailure>
{
    if (decision != HookDecision::Approve) {
        return std::unexpected{HookFailure{HookError::NotApproved}};
    }
    if (now < m_reviewedAt || !std::ranges::equal(m_observed, current, hookObservationEqual)) {
        return std::unexpected{HookFailure{HookError::ObservationChanged}};
    }
    const auto checked = checkHookPath(m_terms, current, now);
    if (!checked) {
        return std::unexpected{checked.error()};
    }
    std::vector<PoolKey> pools;
    std::vector<core::UInt256> prices;
    pools.reserve(m_terms.hops.size());
    prices.reserve(m_terms.hops.size());
    for (const auto& hop : m_terms.hops) {
        pools.push_back(hop.pool);
        prices.push_back(hop.minimumHopPriceX36);
    }
    auto call = swapPathPlan(m_terms.router, pools, m_terms.currencyIn, m_terms.direction,
        m_terms.amount, m_terms.limit, prices, {now, m_terms.expiresSeconds}, false, true);
    if (!call) {
        return std::unexpected{HookFailure{call.error()}};
    }
    return HookPathCall{std::move(*call), m_terms.caller};
}

auto swapPath(Target router, std::span<const PoolKey> pools, const core::Address& currencyIn,
    uniswap_v3::Direction direction, const core::UInt256& amount, const core::UInt256& limit,
    std::span<const core::UInt256> minimumHopPricesX36, Deadline deadline) -> PreparedCall
{
    return swapPathPlan(router, pools, currencyIn, direction, amount, limit,
        minimumHopPricesX36, deadline, false);
}

auto swapNativeInput(Target router, const PoolKey& pool, uniswap_v3::Direction direction,
    const core::UInt256& amount, const core::UInt256& limit,
    const core::UInt256& minimumHopPriceX36, Deadline deadline, NativeRefund refund)
    -> std::expected<NativeCall, Failure>
{
    if (refund != NativeRefund::EntireContractBalanceToCaller || pool.currency0 != zeroAddress ||
        (direction != uniswap_v3::Direction::ExactInput &&
            direction != uniswap_v3::Direction::ExactOutput)) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    return nativeResult(swapPlan(router, pool, true, amount, limit, minimumHopPriceX36,
        deadline, direction == uniswap_v3::Direction::ExactOutput, true), direction, amount, limit);
}

auto swapNativeInputPath(Target router, std::span<const PoolKey> pools,
    uniswap_v3::Direction direction, const core::UInt256& amount, const core::UInt256& limit,
    std::span<const core::UInt256> minimumHopPricesX36, Deadline deadline, NativeRefund refund)
    -> std::expected<NativeCall, Failure>
{
    if (refund != NativeRefund::EntireContractBalanceToCaller) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    return nativeResult(swapPathPlan(router, pools, zeroAddress, direction, amount, limit,
        minimumHopPricesX36, deadline, true), direction, amount, limit);
}

auto quotePath(Target quoter, std::span<const PoolKey> pools, const core::Address& currencyIn,
    uniswap_v3::Direction direction, const core::UInt256& amount) -> PreparedCall
{
    if (!validIdentity(quoter, quoter.address)) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    if (!boundedDelta(amount)) {
        return std::unexpected{Failure{Error::InvalidAmount}};
    }
    auto route = routePath(pools, currencyIn, direction);
    if (!route) {
        return std::unexpected{Failure{route.error()}};
    }
    const bool exactOutput = direction == uniswap_v3::Direction::ExactOutput;
    const auto schema = tuple({tuple({scalar(abi::ScalarKind::Address), pathSchema(),
        scalar(abi::ScalarKind::Unsigned, 128)})});
    const aggregate::Node value{aggregate::Node::Children{
        {aggregate::Node::Children{{abi::ScalarValue{exactOutput ? route->output : currencyIn}},
            std::move(route->path), {abi::ScalarValue{amount}}}}}};
    const auto selector = exactOutput ? Selector{0x14, 0x7d, 0x2a, 0xf9}
        : Selector{0xca, 0x25, 0x3d, 0xc9};
    return bind(quoter, selector, aggregate::encode(schema, value));
}

auto decodeQuote(std::span<const std::uint8_t> result) -> std::expected<Quote, Failure>
{
    constexpr std::array types{u256, u256};
    const auto values = abi::decodeScalars(types, result);
    if (!values) {
        return std::unexpected{Failure{values.error()}};
    }
    const auto amount = std::get<core::UInt256>((*values)[0]);
    if (!boundedDelta(amount)) {
        return std::unexpected{Failure{Error::InvalidResult}};
    }
    return Quote{amount, std::get<core::UInt256>((*values)[1])};
}

auto getPoolAndPositionInfo(Target manager, const core::UInt256& tokenId) -> PreparedCall
{
    return positionRead(manager, tokenId, {0x7b, 0xa0, 0x3a, 0xad});
}

auto getPositionLiquidity(Target manager, const core::UInt256& tokenId) -> PreparedCall
{
    return positionRead(manager, tokenId, {0x1e, 0xfe, 0xed, 0x33});
}

auto decodePositionInfo(std::span<const std::uint8_t> result, const crypto::KeccakProvider& provider)
    -> std::expected<PositionInfo, PoolFailure>
{
    constexpr std::array types{addr, addr, u24, i24, addr, u256};
    const auto values = abi::decodeScalars(types, result);
    if (!values) {
        return std::unexpected{PoolFailure{values.error()}};
    }
    const auto fee = std::get<core::UInt256>((*values)[2]).bytes();
    const auto spacing = std::get<abi::SignedWord>((*values)[3]).bytes;
    const PoolKey pool{std::get<core::Address>((*values)[0]), std::get<core::Address>((*values)[1]),
        read24(std::span{fee}.last<3>()), signed24(std::span{spacing}.last<3>()),
        std::get<core::Address>((*values)[4])};
    const auto hash = poolId(pool, provider);
    if (!hash) {
        return std::unexpected{hash.error()};
    }
    const auto packed = std::get<core::UInt256>((*values)[5]).bytes();
    const auto lower = signed24(std::span{packed}.subspan<28, 3>());
    const auto upper = signed24(std::span{packed}.subspan<25, 3>());
    const auto hashBytes = hash->bytes();
    if (!std::ranges::equal(std::span{packed}.first<25>(), std::span{hashBytes}.first<25>()) ||
        packed.back() > 1 || lower < -887272 || upper > 887272 || lower >= upper ||
        lower % pool.tickSpacing != 0 || upper % pool.tickSpacing != 0) {
        return std::unexpected{PoolFailure{Error::InvalidResult}};
    }
    return PositionInfo{pool, *hash, lower, upper, packed.back() == 1};
}

auto decodePositionLiquidity(std::span<const std::uint8_t> result)
    -> std::expected<core::UInt256, Failure>
{
    constexpr std::array types{u128};
    const auto values = abi::decodeScalars(types, result);
    if (!values) {
        return std::unexpected{Failure{values.error()}};
    }
    return std::get<core::UInt256>(values->front());
}

namespace {

auto mintPlan(Target manager, const PoolKey& pool, std::int32_t tickLower,
    std::int32_t tickUpper, const core::UInt256& liquidity,
    const core::UInt256& maximum0, const core::UInt256& maximum1,
    const core::Address& owner, Deadline deadline, bool nativeFunding,
    bool reviewedHook = false) -> PreparedCall
{
    if (!validIdentity(manager, owner) || !explicitRecipient(owner) ||
        !(reviewedHook ? liquidityHookPool(pool) : validPool(pool)) ||
        (pool.currency0 == zeroAddress) != nativeFunding ||
        tickLower < -887272 || tickUpper > 887272 || tickLower >= tickUpper ||
        tickLower % pool.tickSpacing != 0 || tickUpper % pool.tickSpacing != 0) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    if (!boundedDelta(liquidity) || !boundedDelta(maximum0) || !boundedDelta(maximum1)) {
        return std::unexpected{Failure{Error::InvalidAmount}};
    }
    if (expired(deadline)) {
        return std::unexpected{Failure{Error::Expired}};
    }
    const auto schema = tuple({keySchema(), scalar(abi::ScalarKind::Signed, 24),
        scalar(abi::ScalarKind::Signed, 24), scalar(abi::ScalarKind::Unsigned, 256),
        scalar(abi::ScalarKind::Unsigned, 128), scalar(abi::ScalarKind::Unsigned, 128),
        scalar(abi::ScalarKind::Address), scalar(abi::ScalarKind::DynamicBytes)});
    const aggregate::Node node{aggregate::Node::Children{keyNode(pool),
        {abi::ScalarValue{signedTick(tickLower)}}, {abi::ScalarValue{signedTick(tickUpper)}},
        {abi::ScalarValue{liquidity}}, {abi::ScalarValue{maximum0}},
        {abi::ScalarValue{maximum1}}, {abi::ScalarValue{owner}}, {abi::ScalarValue{abi::Bytes{}}}}};
    const auto mint = aggregate::encode(schema, node);
    const std::array pair{abi::Value{pool.currency0}, abi::Value{pool.currency1}};
    const auto settle = abi::encode(pair);
    if (!mint) {
        return std::unexpected{Failure{mint.error()}};
    }
    if (!settle) {
        return std::unexpected{Failure{settle.error()}};
    }
    constexpr std::array<std::uint8_t, 2> actions{0x02, 0x0d};
    const std::array params{*mint, *settle};
    return positionPlan(manager, actions, params, deadline, nativeFunding);
}

auto increasePlan(Target manager, const PoolKey& pool, const core::UInt256& tokenId,
    const core::UInt256& liquidity, const core::UInt256& maximum0,
    const core::UInt256& maximum1, Deadline deadline, bool nativeFunding,
    bool reviewedHook = false) -> PreparedCall
{
    if (!validIdentity(manager, manager.address) ||
        !(reviewedHook ? liquidityHookPool(pool) : validPool(pool)) ||
        (pool.currency0 == zeroAddress) != nativeFunding || !finiteAmount(tokenId)) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    if (!boundedDelta(liquidity) || !boundedDelta(maximum0) || !boundedDelta(maximum1)) {
        return std::unexpected{Failure{Error::InvalidAmount}};
    }
    if (expired(deadline)) {
        return std::unexpected{Failure{Error::Expired}};
    }
    constexpr std::array types{u256, u256, u128, u128,
        abi::ScalarType{abi::ScalarKind::DynamicBytes, 0}};
    const std::array values{abi::ScalarValue{tokenId}, abi::ScalarValue{liquidity},
        abi::ScalarValue{maximum0}, abi::ScalarValue{maximum1}, abi::ScalarValue{abi::Bytes{}}};
    const auto increase = abi::encodeScalars(types, values);
    const std::array currency0{abi::Value{pool.currency0}};
    const std::array currency1{abi::Value{pool.currency1}};
    const auto close0 = abi::encode(currency0);
    const auto close1 = abi::encode(currency1);
    if (!increase) {
        return std::unexpected{Failure{increase.error()}};
    }
    if (!close0) {
        return std::unexpected{Failure{close0.error()}};
    }
    if (!close1) {
        return std::unexpected{Failure{close1.error()}};
    }
    constexpr std::array<std::uint8_t, 3> actions{0x00, 0x12, 0x12};
    const std::array params{*increase, *close0, *close1};
    return positionPlan(manager, actions, params, deadline, nativeFunding);
}

auto fundedPosition(PreparedCall call, const core::UInt256& value)
    -> std::expected<NativeCall, Failure>
{
    if (!call) {
        return std::unexpected{call.error()};
    }
    return NativeCall{std::move(*call), value};
}

}

auto mint(Target manager, const PoolKey& pool, std::int32_t tickLower,
    std::int32_t tickUpper, const core::UInt256& liquidity,
    const core::UInt256& maximum0, const core::UInt256& maximum1,
    const core::Address& owner, Deadline deadline) -> PreparedCall
{
    return mintPlan(manager, pool, tickLower, tickUpper, liquidity, maximum0, maximum1,
        owner, deadline, false);
}

auto increaseLiquidity(Target manager, const PoolKey& pool, const core::UInt256& tokenId,
    const core::UInt256& liquidity, const core::UInt256& maximum0,
    const core::UInt256& maximum1, Deadline deadline) -> PreparedCall
{
    return increasePlan(manager, pool, tokenId, liquidity, maximum0, maximum1, deadline, false);
}

auto mintNative(Target manager, const PoolKey& pool, std::int32_t tickLower,
    std::int32_t tickUpper, const core::UInt256& liquidity,
    const core::UInt256& maximum0, const core::UInt256& maximum1,
    const core::Address& owner, Deadline deadline, NativeRefund refund)
    -> std::expected<NativeCall, Failure>
{
    if (refund != NativeRefund::EntireContractBalanceToCaller) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    return fundedPosition(mintPlan(manager, pool, tickLower, tickUpper, liquidity,
        maximum0, maximum1, owner, deadline, true), maximum0);
}

auto increaseNativeLiquidity(Target manager, const PoolKey& pool, const core::UInt256& tokenId,
    const core::UInt256& liquidity, const core::UInt256& maximum0,
    const core::UInt256& maximum1, Deadline deadline, NativeRefund refund)
    -> std::expected<NativeCall, Failure>
{
    if (refund != NativeRefund::EntireContractBalanceToCaller) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    return fundedPosition(increasePlan(manager, pool, tokenId, liquidity,
        maximum0, maximum1, deadline, true), maximum0);
}

namespace {

auto collectPlan(Target manager, const PoolKey& pool, const core::UInt256& tokenId,
    const core::Address& recipient, Deadline deadline, bool reviewedHook = false) -> PreparedCall
{
    if (!validIdentity(manager, recipient) || !explicitRecipient(recipient) ||
        !(reviewedHook ? liquidityHookPool(pool) : validPool(pool)) || !finiteAmount(tokenId)) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    if (expired(deadline)) {
        return std::unexpected{Failure{Error::Expired}};
    }
    constexpr std::array types{u256, u256, u128, u128,
        abi::ScalarType{abi::ScalarKind::DynamicBytes, 0}};
    const std::array values{abi::ScalarValue{tokenId}, abi::ScalarValue{core::UInt256{}},
        abi::ScalarValue{core::UInt256{}}, abi::ScalarValue{core::UInt256{}},
        abi::ScalarValue{abi::Bytes{}}};
    const auto decrease = abi::encodeScalars(types, values);
    const std::array pair{abi::Value{pool.currency0}, abi::Value{pool.currency1},
        abi::Value{recipient}};
    const auto take = abi::encode(pair);
    if (!decrease) {
        return std::unexpected{Failure{decrease.error()}};
    }
    if (!take) {
        return std::unexpected{Failure{take.error()}};
    }
    constexpr std::array<std::uint8_t, 2> actions{0x01, 0x11};
    const std::array params{*decrease, *take};
    return positionPlan(manager, actions, params, deadline);
}

auto decreasePlan(Target manager, const PoolKey& pool, const core::UInt256& tokenId,
    const core::UInt256& liquidity, const core::UInt256& minimum0,
    const core::UInt256& minimum1, const core::Address& recipient, Deadline deadline,
    bool reviewedHook = false) -> PreparedCall
{
    if (!validIdentity(manager, recipient) || !explicitRecipient(recipient) ||
        !(reviewedHook ? liquidityHookPool(pool) : validPool(pool)) || !finiteAmount(tokenId)) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    if (!boundedDelta(liquidity) || !boundedDelta(minimum0) || !boundedDelta(minimum1)) {
        return std::unexpected{Failure{Error::InvalidAmount}};
    }
    if (expired(deadline)) {
        return std::unexpected{Failure{Error::Expired}};
    }
    constexpr std::array types{u256, u256, u128, u128,
        abi::ScalarType{abi::ScalarKind::DynamicBytes, 0}};
    const std::array values{abi::ScalarValue{tokenId}, abi::ScalarValue{liquidity},
        abi::ScalarValue{minimum0}, abi::ScalarValue{minimum1}, abi::ScalarValue{abi::Bytes{}}};
    const auto decrease = abi::encodeScalars(types, values);
    const std::array pair{abi::Value{pool.currency0}, abi::Value{pool.currency1},
        abi::Value{recipient}};
    const auto take = abi::encode(pair);
    if (!decrease) {
        return std::unexpected{Failure{decrease.error()}};
    }
    if (!take) {
        return std::unexpected{Failure{take.error()}};
    }
    constexpr std::array<std::uint8_t, 2> actions{0x01, 0x11};
    const std::array params{*decrease, *take};
    return positionPlan(manager, actions, params, deadline);
}

auto equalPool(const PoolKey& a, const PoolKey& b) noexcept -> bool
{
    return a.currency0 == b.currency0 && a.currency1 == b.currency1 &&
        a.fee == b.fee && a.tickSpacing == b.tickSpacing && a.hooks == b.hooks;
}

auto equalPosition(const HookPositionState& a, const HookPositionState& b) noexcept -> bool
{
    return a.tokenId == b.tokenId && a.owner == b.owner && a.liquidity == b.liquidity &&
        equalPool(a.info.pool, b.info.pool) && a.info.poolId == b.info.poolId &&
        a.info.tickLower == b.info.tickLower && a.info.tickUpper == b.info.tickUpper &&
        a.info.hasSubscriber == b.info.hasSubscriber;
}

auto equalLiquidityObservation(const HookLiquidityObservation& a,
    const HookLiquidityObservation& b) noexcept -> bool
{
    return hookTargetEqual(a.positionManager, b.positionManager) &&
        hookTargetEqual(a.poolManager, b.poolManager) &&
        a.poolId == b.poolId && a.hookCodeHash == b.hookCodeHash &&
        a.blockHash == b.blockHash && a.blockNumber == b.blockNumber &&
        a.blockUnixSeconds == b.blockUnixSeconds &&
        a.slot.sqrtPriceX96 == b.slot.sqrtPriceX96 && a.slot.tick == b.slot.tick &&
        a.slot.protocolFee == b.slot.protocolFee && a.slot.lpFee == b.slot.lpFee &&
        a.position.has_value() == b.position.has_value() &&
        (!a.position || equalPosition(*a.position, *b.position));
}

auto checkLiquidityReview(const HookLiquidityTerms& terms,
    const HookLiquidityObservation& observed, std::uint64_t now)
    -> std::expected<void, HookFailure>
{
    if (!liquidityHookPool(terms.pool) ||
        !validIdentity(terms.positionManager, terms.owner) || !explicitRecipient(terms.owner) ||
        !validIdentity(terms.poolManager, terms.poolManager.address) ||
        terms.positionManager.chainId != terms.poolManager.chainId ||
        terms.positionManager.address == terms.poolManager.address ||
        terms.owner == terms.positionManager.address || terms.owner == terms.poolManager.address ||
        terms.owner == terms.pool.hooks || terms.positionManager.address == terms.pool.hooks ||
        terms.poolManager.address == terms.pool.hooks ||
        !hookTargetEqual(terms.positionManager, observed.positionManager) ||
        !hookTargetEqual(terms.poolManager, observed.poolManager) ||
        observed.poolId == emptyHash || observed.blockHash == emptyHash ||
        terms.expectedHookCodeHash == emptyHash || terms.expectedHookCodeHash != observed.hookCodeHash ||
        !validSlot(observed.slot) || observed.slot.lpFee != terms.pool.fee ||
        terms.tickLower < -887272 || terms.tickUpper > 887272 ||
        terms.tickLower >= terms.tickUpper ||
        terms.tickLower % terms.pool.tickSpacing != 0 || terms.tickUpper % terms.pool.tickSpacing != 0) {
        return std::unexpected{HookFailure{HookError::InvalidObservation}};
    }
    if (now < observed.blockUnixSeconds || now - observed.blockUnixSeconds > 120 ||
        terms.expiresSeconds <= now || terms.expiresSeconds - observed.blockUnixSeconds > 120) {
        return std::unexpected{HookFailure{Failure{Error::Expired}}};
    }
    if (terms.action == HookLiquidityAction::Collect) {
        if (terms.liquidity != core::UInt256{} || terms.limit0 != core::UInt256{} ||
            terms.limit1 != core::UInt256{}) {
            return std::unexpected{HookFailure{Failure{Error::InvalidAmount}}};
        }
    } else if (!boundedDelta(terms.liquidity) || !boundedDelta(terms.limit0) ||
        !boundedDelta(terms.limit1)) {
        return std::unexpected{HookFailure{Failure{Error::InvalidAmount}}};
    }
    if (terms.action == HookLiquidityAction::Mint) {
        if (terms.tokenId || observed.position) {
            return std::unexpected{HookFailure{HookError::InvalidObservation}};
        }
        return {};
    }
    if (terms.action != HookLiquidityAction::Increase &&
        terms.action != HookLiquidityAction::Decrease && terms.action != HookLiquidityAction::Collect) {
        return std::unexpected{HookFailure{Failure{Error::InvalidIdentity}}};
    }
    if (!terms.tokenId || !finiteAmount(*terms.tokenId) || !observed.position) {
        return std::unexpected{HookFailure{HookError::InvalidObservation}};
    }
    const auto& state = *observed.position;
    if (state.tokenId != *terms.tokenId || state.owner != terms.owner ||
        !equalPool(state.info.pool, terms.pool) || state.info.poolId != observed.poolId ||
        state.info.tickLower != terms.tickLower || state.info.tickUpper != terms.tickUpper ||
        state.info.hasSubscriber || !fits(state.liquidity, 16)) {
        return std::unexpected{HookFailure{HookError::InvalidObservation}};
    }
    if (terms.action == HookLiquidityAction::Increase) {
        const auto total = state.liquidity.checkedAdd(terms.liquidity);
        if (!total || !fits(*total, 16)) {
            return std::unexpected{HookFailure{Failure{Error::InvalidAmount}}};
        }
    }
    if (terms.action == HookLiquidityAction::Decrease &&
        !state.liquidity.checkedSubtract(terms.liquidity)) {
        return std::unexpected{HookFailure{Failure{Error::InvalidAmount}}};
    }
    return {};
}

}

auto collectFees(Target manager, const PoolKey& pool, const core::UInt256& tokenId,
    const core::Address& recipient, Deadline deadline) -> PreparedCall
{
    return collectPlan(manager, pool, tokenId, recipient, deadline);
}

auto decreaseLiquidity(Target manager, const PoolKey& pool, const core::UInt256& tokenId,
    const core::UInt256& liquidity, const core::UInt256& minimum0,
    const core::UInt256& minimum1, const core::Address& recipient, Deadline deadline)
    -> PreparedCall
{
    return decreasePlan(manager, pool, tokenId, liquidity, minimum0, minimum1, recipient, deadline);
}

HookLiquidityReview::HookLiquidityReview(HookLiquidityTerms terms,
    HookLiquidityObservation observed, std::uint64_t reviewedAt) noexcept
    : m_terms{terms}, m_observed{observed}, m_reviewedAt{reviewedAt}
{
}

auto HookLiquidityReview::capture(const HookLiquidityTerms& terms,
    const HookLiquidityObservation& observed, std::uint64_t now,
    const crypto::KeccakProvider& provider) -> std::expected<HookLiquidityReview, HookFailure>
{
    const auto intent = terms;
    const auto observation = observed;
    const auto checked = checkLiquidityReview(intent, observation, now);
    if (!checked) {
        return std::unexpected{checked.error()};
    }
    const auto id = poolId(intent.pool, provider);
    if (!id) {
        return std::unexpected{HookFailure{id.error()}};
    }
    if (*id != observation.poolId) {
        return std::unexpected{HookFailure{HookError::InvalidObservation}};
    }
    return HookLiquidityReview{intent, observation, now};
}

auto HookLiquidityReview::terms() const noexcept -> HookLiquidityTerms { return m_terms; }
auto HookLiquidityReview::observation() const noexcept -> HookLiquidityObservation { return m_observed; }

auto HookLiquidityReview::prepare(const HookLiquidityObservation& current, std::uint64_t now,
    HookDecision decision) const -> std::expected<HookLiquidityCall, HookFailure>
{
    if (decision != HookDecision::Approve) {
        return std::unexpected{HookFailure{HookError::NotApproved}};
    }
    if (now < m_reviewedAt || !equalLiquidityObservation(m_observed, current)) {
        return std::unexpected{HookFailure{HookError::ObservationChanged}};
    }
    const auto checked = checkLiquidityReview(m_terms, current, now);
    if (!checked) {
        return std::unexpected{checked.error()};
    }
    const Deadline deadline{now, m_terms.expiresSeconds};
    const auto& terms = m_terms;
    auto call = [&]() -> PreparedCall {
        switch (terms.action) {
        case HookLiquidityAction::Mint:
            return mintPlan(terms.positionManager, terms.pool, terms.tickLower, terms.tickUpper,
                terms.liquidity, terms.limit0, terms.limit1, terms.owner, deadline, false, true);
        case HookLiquidityAction::Increase:
            return increasePlan(terms.positionManager, terms.pool, *terms.tokenId,
                terms.liquidity, terms.limit0, terms.limit1, deadline, false, true);
        case HookLiquidityAction::Decrease:
            return decreasePlan(terms.positionManager, terms.pool, *terms.tokenId,
                terms.liquidity, terms.limit0, terms.limit1, terms.owner, deadline, true);
        case HookLiquidityAction::Collect:
            return collectPlan(terms.positionManager, terms.pool, *terms.tokenId,
                terms.owner, deadline, true);
        }
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }();
    if (!call) {
        return std::unexpected{HookFailure{call.error()}};
    }
    return HookLiquidityCall{std::move(*call), terms.owner};
}

auto allowance(Target permit2, const core::Address& owner, const core::Address& token,
    const core::Address& spender) -> PreparedCall
{
    if (!validIdentity(permit2, owner) || token == zeroAddress || spender == zeroAddress) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    const std::array values{abi::Value{owner}, abi::Value{token}, abi::Value{spender}};
    return flat(permit2, {0x92, 0x7d, 0xa1, 0x05}, values);
}

auto decodeAllowance(std::span<const std::uint8_t> result) -> std::expected<Allowance, Failure>
{
    constexpr abi::ScalarType u48{abi::ScalarKind::Unsigned, 48};
    constexpr std::array types{u160, u48, u48};
    const auto values = abi::decodeScalars(types, result);
    if (!values) {
        return std::unexpected{Failure{values.error()}};
    }
    const auto read48 = [](const core::UInt256& value) {
        std::uint64_t decoded{};
        const auto bytes = value.bytes();
        for (std::size_t i = 26; i < bytes.size(); ++i) {
            decoded = (decoded << 8u) | bytes[i];
        }
        return decoded;
    };
    return Allowance{std::get<core::UInt256>((*values)[0]),
        read48(std::get<core::UInt256>((*values)[1])),
        read48(std::get<core::UInt256>((*values)[2]))};
}

auto approve(Target permit2, Target spender, const core::Address& token,
    const core::UInt256& amount, Deadline expiry) -> PreparedCall
{
    if (!validIdentity(permit2, spender.address) || spender.chainId != permit2.chainId ||
        token == zeroAddress || spender.address == permit2.address) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    const auto bytes = amount.bytes();
    if (!finiteAmount(amount) || !fits(amount, 20) ||
        std::ranges::all_of(std::span{bytes}.last(20), [](auto byte) { return byte == 0xffu; })) {
        return std::unexpected{Failure{Error::InvalidAmount}};
    }
    constexpr std::uint64_t maxExpiry = (std::uint64_t{1} << 48u) - 1;
    constexpr std::uint64_t maxDuration = 24 * 60 * 60;
    if (expired(expiry) || expiry.expiresSeconds > maxExpiry ||
        expiry.expiresSeconds - expiry.observedSeconds > maxDuration) {
        return std::unexpected{Failure{Error::Expired}};
    }
    constexpr std::array types{addr, addr, u160, abi::ScalarType{abi::ScalarKind::Unsigned, 48}};
    const std::array values{abi::ScalarValue{token}, abi::ScalarValue{spender.address},
        abi::ScalarValue{amount}, abi::ScalarValue{number(expiry.expiresSeconds)}};
    return typed(permit2, {0x87, 0x51, 0x7c, 0x45}, types, values);
}

namespace {

constexpr std::uint64_t permitMax48 = (std::uint64_t{1} << 48u) - 1;
constexpr std::uint64_t permitMaxDuration = 24 * 60 * 60;
constexpr std::uint64_t permitMaxAge = 120;
constexpr core::Hash256 zeroHash{core::Hash256::Bytes{}};

auto sameTarget(const Target& a, const Target& b) noexcept -> bool
{
    return a.chainId == b.chainId && a.address == b.address;
}

auto sameObservation(const PermitObservation& a, const PermitObservation& b) noexcept -> bool
{
    return sameTarget(a.permit2, b.permit2) && a.owner == b.owner &&
        a.token == b.token && a.spender == b.spender &&
        a.blockHash == b.blockHash && a.blockNumber == b.blockNumber &&
        a.blockUnixSeconds == b.blockUnixSeconds && a.domainSeparator == b.domainSeparator &&
        a.allowance.amount == b.allowance.amount &&
        a.allowance.expiration == b.allowance.expiration && a.allowance.nonce == b.allowance.nonce;
}

auto permitIdentity(Target permit2, Target spender, const core::Address& token) noexcept -> bool
{
    return validIdentity(permit2, spender.address) && spender.chainId == permit2.chainId &&
        token != zeroAddress && spender.address != permit2.address;
}

auto checkPermit(const PermitTerms& terms, const PermitObservation& observed, std::uint64_t now)
    -> std::expected<void, PermitFailure>
{
    if (!permitIdentity(terms.permit2, terms.spender, terms.token) || terms.owner == zeroAddress ||
        !sameTarget(terms.permit2, observed.permit2) || terms.owner != observed.owner ||
        terms.token != observed.token || terms.spender.address != observed.spender ||
        observed.blockHash == zeroHash || observed.domainSeparator == zeroHash ||
        !fits(observed.allowance.amount, 20) || observed.allowance.expiration > permitMax48) {
        return std::unexpected{PermitFailure{PermitError::InvalidObservation}};
    }
    const auto bytes = terms.amount.bytes();
    if (!finiteAmount(terms.amount) || !fits(terms.amount, 20) ||
        std::ranges::all_of(std::span{bytes}.last(20), [](auto byte) { return byte == 0xffu; })) {
        return std::unexpected{PermitFailure{Failure{Error::InvalidAmount}}};
    }
    if (terms.nonce >= permitMax48 || observed.allowance.nonce != terms.nonce) {
        return std::unexpected{PermitFailure{PermitError::InvalidNonce}};
    }
    if (now < observed.blockUnixSeconds || now - observed.blockUnixSeconds > permitMaxAge ||
        terms.expiration <= now || terms.signatureDeadline <= now ||
        terms.signatureDeadline > terms.expiration || terms.expiration > permitMax48 ||
        terms.expiration - observed.blockUnixSeconds > permitMaxDuration) {
        return std::unexpected{PermitFailure{Failure{Error::Expired}}};
    }
    return {};
}

auto hashText(const crypto::KeccakProvider& provider, std::string_view value)
    -> std::expected<core::Hash256, PermitFailure>
{
    const auto result = provider.digest(std::as_bytes(std::span{value.data(), value.size()}));
    if (!result) {
        return std::unexpected{PermitFailure{result.error()}};
    }
    return *result;
}

auto hashValues(const crypto::KeccakProvider& provider, std::span<const abi::Value> values)
    -> std::expected<core::Hash256, PermitFailure>
{
    const auto encoded = abi::encode(values);
    if (!encoded) {
        return std::unexpected{PermitFailure{Failure{encoded.error()}}};
    }
    const auto result = provider.digest(std::as_bytes(std::span{*encoded}));
    if (!result) {
        return std::unexpected{PermitFailure{result.error()}};
    }
    return *result;
}

auto permitDomainHash(Target target, const crypto::KeccakProvider& provider)
    -> std::expected<core::Hash256, PermitFailure>
{
    const auto domainType = hashText(provider,
        "EIP712Domain(string name,uint256 chainId,address verifyingContract)");
    if (!domainType) {
        return std::unexpected{domainType.error()};
    }
    const auto name = hashText(provider, "Permit2");
    if (!name) {
        return std::unexpected{name.error()};
    }
    const std::array values{abi::Value{domainType->bytes()}, abi::Value{name->bytes()},
        abi::Value{target.chainId}, abi::Value{target.address}};
    return hashValues(provider, values);
}

auto permitDetailHash(const PermitTerms& terms, const core::Hash256& detailsType,
    const crypto::KeccakProvider& provider) -> std::expected<core::Hash256, PermitFailure>
{
    const std::array values{abi::Value{detailsType.bytes()}, abi::Value{terms.token},
        abi::Value{terms.amount}, abi::Value{number(terms.expiration)}, abi::Value{number(terms.nonce)}};
    return hashValues(provider, values);
}

auto finishPermitHash(const PermitTerms& terms, const core::Hash256& domain,
    const core::Hash256& details, bool batch, const crypto::KeccakProvider& provider)
    -> std::expected<PermitHashes, PermitFailure>
{
    const auto type = hashText(provider, batch
        ? "PermitBatch(PermitDetails[] details,address spender,uint256 sigDeadline)"
          "PermitDetails(address token,uint160 amount,uint48 expiration,uint48 nonce)"
        : "PermitSingle(PermitDetails details,address spender,uint256 sigDeadline)"
          "PermitDetails(address token,uint160 amount,uint48 expiration,uint48 nonce)");
    if (!type) {
        return std::unexpected{type.error()};
    }
    const std::array values{abi::Value{type->bytes()}, abi::Value{details.bytes()},
        abi::Value{terms.spender.address}, abi::Value{number(terms.signatureDeadline)}};
    const auto structure = hashValues(provider, values);
    if (!structure) {
        return std::unexpected{structure.error()};
    }
    std::array<std::uint8_t, 66> preimage{0x19, 0x01};
    const auto domainBytes = domain.bytes();
    const auto structureBytes = structure->bytes();
    const auto out = std::ranges::copy(domainBytes, preimage.begin() + 2).out;
    std::ranges::copy(structureBytes, out);
    const auto digest = provider.digest(std::as_bytes(std::span{preimage}));
    if (!digest) {
        return std::unexpected{PermitFailure{digest.error()}};
    }
    if (*digest == zeroHash) {
        return std::unexpected{PermitFailure{crypto::Error::InvalidInput}};
    }
    return PermitHashes{domain, details, *structure, *digest};
}

auto derivePermit(const PermitTerms& terms, const crypto::KeccakProvider& provider)
    -> std::expected<PermitHashes, PermitFailure>
{
    const auto domain = permitDomainHash(terms.permit2, provider);
    if (!domain) {
        return std::unexpected{domain.error()};
    }
    const auto detailsType = hashText(provider,
        "PermitDetails(address token,uint160 amount,uint48 expiration,uint48 nonce)");
    if (!detailsType) {
        return std::unexpected{detailsType.error()};
    }
    const auto details = permitDetailHash(terms, *detailsType, provider);
    if (!details) {
        return std::unexpected{details.error()};
    }
    return finishPermitHash(terms, *domain, *details, false, provider);
}

auto checkBatch(std::span<const PermitTerms> terms, std::span<const PermitObservation> observed,
    std::uint64_t now) -> std::expected<void, PermitFailure>
{
    if (terms.size() < 2 || terms.size() > maximumPermitBatchTokens ||
        observed.size() != terms.size()) {
        return std::unexpected{PermitFailure{PermitError::InvalidObservation}};
    }
    const auto& first = terms.front();
    const auto& block = observed.front();
    for (std::size_t i = 0; i < terms.size(); ++i) {
        const auto& item = terms[i];
        const auto& observation = observed[i];
        if (!sameTarget(item.permit2, first.permit2) ||
            !sameTarget(item.spender, first.spender) || item.owner != first.owner ||
            item.signatureDeadline != first.signatureDeadline ||
            observation.blockHash != block.blockHash ||
            observation.blockNumber != block.blockNumber ||
            observation.blockUnixSeconds != block.blockUnixSeconds ||
            observation.domainSeparator != block.domainSeparator ||
            std::ranges::any_of(terms.first(i), [&](const auto& prior) {
                return prior.token == item.token;
            })) {
            return std::unexpected{PermitFailure{PermitError::InvalidObservation}};
        }
        const auto checked = checkPermit(item, observation, now);
        if (!checked) {
            return std::unexpected{checked.error()};
        }
    }
    return {};
}

auto deriveBatch(std::span<const PermitTerms> terms, const crypto::KeccakProvider& provider)
    -> std::expected<PermitHashes, PermitFailure>
{
    const auto domain = permitDomainHash(terms.front().permit2, provider);
    if (!domain) {
        return std::unexpected{domain.error()};
    }
    const auto type = hashText(provider,
        "PermitDetails(address token,uint160 amount,uint48 expiration,uint48 nonce)");
    if (!type) {
        return std::unexpected{type.error()};
    }
    // Static bytes32 words have the same representation as abi.encodePacked.
    std::vector<abi::Value> hashes;
    hashes.reserve(terms.size());
    for (const auto& item : terms) {
        const auto hash = permitDetailHash(item, *type, provider);
        if (!hash) {
            return std::unexpected{hash.error()};
        }
        hashes.emplace_back(hash->bytes());
    }
    const auto details = hashValues(provider, hashes);
    if (!details) {
        return std::unexpected{details.error()};
    }
    return finishPermitHash(terms.front(), *domain, *details, true, provider);
}


}

auto permitDomain(Target permit2) -> PreparedCall
{
    if (!validIdentity(permit2, permit2.address)) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    return flat(permit2, {0x36, 0x44, 0xe5, 0x15}, {});
}

auto decodePermitDomain(std::span<const std::uint8_t> result)
    -> std::expected<core::Hash256, Failure>
{
    const auto values = abi::decode(std::array{abi::Type::Bytes32}, result);
    if (!values) {
        return std::unexpected{Failure{values.error()}};
    }
    const core::Hash256 domain{std::get<abi::Word>(values->front())};
    if (domain == zeroHash) {
        return std::unexpected{Failure{Error::InvalidResult}};
    }
    return domain;
}

PermitReview::PermitReview(PermitTerms terms, PermitObservation observed, PermitHashes hashes,
    std::uint64_t reviewedAt) noexcept
    : m_terms{terms}, m_observed{observed}, m_hashes{hashes}, m_reviewedAt{reviewedAt}
{
}

auto PermitReview::capture(const PermitTerms& terms, const PermitObservation& observed,
    std::uint64_t now, const crypto::KeccakProvider& keccak)
    -> std::expected<PermitReview, PermitFailure>
{
    const auto intent = terms;
    const auto observation = observed;
    const auto checked = checkPermit(intent, observation, now);
    if (!checked) {
        return std::unexpected{checked.error()};
    }
    const auto hashes = derivePermit(intent, keccak);
    if (!hashes) {
        return std::unexpected{hashes.error()};
    }
    if (hashes->domainSeparator != observation.domainSeparator) {
        return std::unexpected{PermitFailure{PermitError::DomainMismatch}};
    }
    return PermitReview{intent, observation, *hashes, now};
}

auto PermitReview::terms() const noexcept -> PermitTerms { return m_terms; }
auto PermitReview::observation() const noexcept -> PermitObservation { return m_observed; }
auto PermitReview::hashes() const noexcept -> PermitHashes { return m_hashes; }

auto PermitReview::prepare(const PermitObservation& current, std::uint64_t now,
    PermitDecision decision, const crypto::Signature& signature,
    const crypto::KeccakProvider& keccak, const crypto::RecoveryProvider& recovery) const
    -> std::expected<contract::Call, PermitFailure>
{
    if (decision != PermitDecision::Approve) {
        return std::unexpected{PermitFailure{PermitError::NotApproved}};
    }
    if (!sameObservation(m_observed, current) || now < m_reviewedAt) {
        return std::unexpected{PermitFailure{PermitError::ObservationChanged}};
    }
    const auto checked = checkPermit(m_terms, current, now);
    if (!checked) {
        return std::unexpected{checked.error()};
    }
    const auto canonicalSignature = signature;
    const auto recovered = crypto::recoverAddress(recovery, keccak, m_hashes.digest, canonicalSignature);
    if (!recovered) {
        return std::unexpected{PermitFailure{recovered.error()}};
    }
    if (*recovered != m_terms.owner) {
        return std::unexpected{PermitFailure{PermitError::WrongSigner}};
    }
    const auto bytes = canonicalSignature.bytes();
    abi::Bytes wire{bytes.begin(), bytes.end()};
    wire.push_back(static_cast<std::uint8_t>(27u + canonicalSignature.parity()));
    // PermitSingle is a static nested tuple; its words are inlined.
    const std::array values{abi::Value{m_terms.owner}, abi::Value{m_terms.token},
        abi::Value{m_terms.amount}, abi::Value{number(m_terms.expiration)},
        abi::Value{number(m_terms.nonce)}, abi::Value{m_terms.spender.address},
        abi::Value{number(m_terms.signatureDeadline)}, abi::Value{std::move(wire)}};
    auto call = flat(m_terms.permit2, {0x2b, 0x67, 0xb5, 0x70}, values);
    if (!call) {
        return std::unexpected{PermitFailure{call.error()}};
    }
    return std::move(*call);
}

PermitBatchReview::PermitBatchReview(std::vector<PermitTerms> terms,
    std::vector<PermitObservation> observed, PermitHashes hashes, std::uint64_t reviewedAt) noexcept
    : m_terms{std::move(terms)}, m_observed{std::move(observed)}, m_hashes{hashes},
      m_reviewedAt{reviewedAt}
{
}

auto PermitBatchReview::capture(std::span<const PermitTerms> terms,
    std::span<const PermitObservation> observed, std::uint64_t now,
    const crypto::KeccakProvider& keccak) -> std::expected<PermitBatchReview, PermitFailure>
{
    if (terms.size() < 2 || terms.size() > maximumPermitBatchTokens ||
        observed.size() != terms.size()) {
        return std::unexpected{PermitFailure{PermitError::InvalidObservation}};
    }
    std::vector<PermitTerms> intent{terms.begin(), terms.end()};
    std::vector<PermitObservation> observations{observed.begin(), observed.end()};
    const auto checked = checkBatch(intent, observations, now);
    if (!checked) {
        return std::unexpected{checked.error()};
    }
    const auto hashes = deriveBatch(intent, keccak);
    if (!hashes) {
        return std::unexpected{hashes.error()};
    }
    if (hashes->domainSeparator != observations.front().domainSeparator) {
        return std::unexpected{PermitFailure{PermitError::DomainMismatch}};
    }
    return PermitBatchReview{std::move(intent), std::move(observations), *hashes, now};
}

auto PermitBatchReview::terms() const -> std::vector<PermitTerms> { return m_terms; }
auto PermitBatchReview::observations() const -> std::vector<PermitObservation> { return m_observed; }
auto PermitBatchReview::hashes() const noexcept -> PermitHashes { return m_hashes; }

auto PermitBatchReview::prepare(std::span<const PermitObservation> current, std::uint64_t now,
    PermitDecision decision, const crypto::Signature& signature,
    const crypto::KeccakProvider& keccak, const crypto::RecoveryProvider& recovery) const
    -> std::expected<contract::Call, PermitFailure>
{
    if (decision != PermitDecision::Approve) {
        return std::unexpected{PermitFailure{PermitError::NotApproved}};
    }
    if (now < m_reviewedAt || !std::ranges::equal(m_observed, current, sameObservation)) {
        return std::unexpected{PermitFailure{PermitError::ObservationChanged}};
    }
    const auto checked = checkBatch(m_terms, current, now);
    if (!checked) {
        return std::unexpected{checked.error()};
    }
    const auto canonicalSignature = signature;
    const auto recovered = crypto::recoverAddress(recovery, keccak, m_hashes.digest, canonicalSignature);
    if (!recovered) {
        return std::unexpected{PermitFailure{recovered.error()}};
    }
    const auto& first = m_terms.front();
    if (*recovered != first.owner) {
        return std::unexpected{PermitFailure{PermitError::WrongSigner}};
    }
    const auto bytes = canonicalSignature.bytes();
    abi::Bytes wire{bytes.begin(), bytes.end()};
    wire.push_back(static_cast<std::uint8_t>(27u + canonicalSignature.parity()));
    const auto addressType = scalar(abi::ScalarKind::Address);
    const auto u48 = scalar(abi::ScalarKind::Unsigned, 48);
    const auto detailsType = tuple({addressType, scalar(abi::ScalarKind::Unsigned, 160), u48, u48});
    const auto schema = tuple({addressType, tuple({array(detailsType), addressType,
        scalar(abi::ScalarKind::Unsigned, 256)}), scalar(abi::ScalarKind::DynamicBytes)});
    aggregate::Node::Children details;
    details.reserve(m_terms.size());
    for (const auto& item : m_terms) {
        details.push_back({aggregate::Node::Children{{abi::ScalarValue{item.token}},
            {abi::ScalarValue{item.amount}}, {abi::ScalarValue{number(item.expiration)}},
            {abi::ScalarValue{number(item.nonce)}}}});
    }
    const aggregate::Node value{aggregate::Node::Children{{abi::ScalarValue{first.owner}},
        {aggregate::Node::Children{{std::move(details)}, {abi::ScalarValue{first.spender.address}},
            {abi::ScalarValue{number(first.signatureDeadline)}}}},
        {abi::ScalarValue{std::move(wire)}}}};
    auto call = bind(first.permit2, {0x2a, 0x2d, 0x80, 0xd1}, aggregate::encode(schema, value));
    if (!call) {
        return std::unexpected{PermitFailure{call.error()}};
    }
    return std::move(*call);
}

auto splitTransferNonce(const core::UInt256& nonce) noexcept -> TransferNonce
{
    const auto bytes = nonce.bytes();
    core::UInt256::Bytes word{};
    std::ranges::copy(std::span{bytes}.first<31>(), word.begin() + 1);
    const auto bit = bytes.back();
    core::UInt256::Bytes mask{};
    const auto byteIndex = mask.size() - 1 - static_cast<std::size_t>(bit / 8u);
    mask[byteIndex] = static_cast<std::uint8_t>(1u << (bit % 8u));
    return TransferNonce{core::UInt256{word}, bit, core::UInt256{mask}};
}

auto transferNonceUsed(const core::UInt256& nonce, const core::UInt256& bitmap) noexcept -> bool
{
    const auto bit = nonce.bytes().back();
    const auto bytes = bitmap.bytes();
    return (bytes[bytes.size() - 1 - static_cast<std::size_t>(bit / 8u)] &
        (1u << (bit % 8u))) != 0;
}

auto transferNonceBitmap(Target permit2, const core::Address& owner,
    const core::UInt256& nonce) -> PreparedCall
{
    if (!validIdentity(permit2, owner)) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    const std::array values{abi::Value{owner}, abi::Value{splitTransferNonce(nonce).word}};
    return flat(permit2, {0x4f, 0xe0, 0x2b, 0x44}, values);
}

auto decodeTransferNonceBitmap(std::span<const std::uint8_t> result)
    -> std::expected<core::UInt256, Failure>
{
    const auto values = abi::decode(std::array{abi::Type::UInt256}, result);
    if (!values) {
        return std::unexpected{Failure{values.error()}};
    }
    return std::get<core::UInt256>(values->front());
}

auto invalidateTransferNonce(Target permit2, const core::UInt256& nonce) -> PreparedCall
{
    if (!validIdentity(permit2, permit2.address)) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    const auto split = splitTransferNonce(nonce);
    const std::array values{abi::Value{split.word}, abi::Value{split.mask}};
    return flat(permit2, {0x3f, 0xf9, 0xdc, 0xb1}, values);
}

namespace {

auto sameTransferObservation(const SignatureTransferObservation& a,
    const SignatureTransferObservation& b) noexcept -> bool
{
    return sameTarget(a.permit2, b.permit2) && a.owner == b.owner &&
        a.nonce == b.nonce && a.blockHash == b.blockHash &&
        a.blockNumber == b.blockNumber && a.blockUnixSeconds == b.blockUnixSeconds &&
        a.domainSeparator == b.domainSeparator && a.bitmap == b.bitmap;
}

auto checkSignatureTransfer(const SignatureTransferTerms& terms,
    const SignatureTransferObservation& observed, std::uint64_t now)
    -> std::expected<void, PermitFailure>
{
    if (!permitIdentity(terms.permit2, terms.spender, terms.token) ||
        terms.owner != terms.spender.address || terms.recipient == zeroAddress ||
        terms.recipient == terms.permit2.address ||
        !sameTarget(terms.permit2, observed.permit2) ||
        terms.owner != observed.owner || terms.nonce != observed.nonce ||
        observed.blockHash == zeroHash || observed.domainSeparator == zeroHash) {
        return std::unexpected{PermitFailure{PermitError::InvalidObservation}};
    }
    if (!finiteAmount(terms.amount)) {
        return std::unexpected{PermitFailure{Failure{Error::InvalidAmount}}};
    }
    if (transferNonceUsed(terms.nonce, observed.bitmap)) {
        return std::unexpected{PermitFailure{PermitError::InvalidNonce}};
    }
    if (now < observed.blockUnixSeconds || now - observed.blockUnixSeconds > permitMaxAge ||
        terms.deadline <= now || terms.deadline - observed.blockUnixSeconds > permitMaxAge) {
        return std::unexpected{PermitFailure{Failure{Error::Expired}}};
    }
    return {};
}

constexpr std::string_view transferWitnessType{
    "TransferIntent(address recipient,uint256 amount)"};
constexpr std::string_view transferWitnessStub{
    "TransferIntent witness)TokenPermissions(address token,uint256 amount)"
    "TransferIntent(address recipient,uint256 amount)"};
constexpr std::string_view transferWitnessFullType{
    "PermitWitnessTransferFrom(TokenPermissions permitted,address spender,uint256 nonce,uint256 deadline,"
    "TransferIntent witness)TokenPermissions(address token,uint256 amount)"
    "TransferIntent(address recipient,uint256 amount)"};

auto deriveTransferWitness(const SignatureTransferTerms& terms, const crypto::KeccakProvider& provider)
    -> std::expected<core::Hash256, PermitFailure>
{
    const auto type = hashText(provider, transferWitnessType);
    if (!type) {
        return std::unexpected{type.error()};
    }
    const std::array values{abi::Value{type->bytes()}, abi::Value{terms.recipient},
        abi::Value{terms.amount}};
    return hashValues(provider, values);
}

constexpr std::string_view batchTransferWitnessType{
    "BatchTransferIntent(TransferIntent[] transfers)"
    "TransferIntent(address recipient,uint256 amount)"};
constexpr std::string_view batchTransferWitnessStub{
    "BatchTransferIntent witness)BatchTransferIntent(TransferIntent[] transfers)"
    "TokenPermissions(address token,uint256 amount)"
    "TransferIntent(address recipient,uint256 amount)"};
constexpr std::string_view batchTransferWitnessFullType{
    "PermitBatchWitnessTransferFrom(TokenPermissions[] permitted,address spender,uint256 nonce,uint256 deadline,"
    "BatchTransferIntent witness)BatchTransferIntent(TransferIntent[] transfers)"
    "TokenPermissions(address token,uint256 amount)"
    "TransferIntent(address recipient,uint256 amount)"};

auto deriveBatchTransferWitness(std::span<const SignatureTransferTerms> entries,
    const crypto::KeccakProvider& provider) -> std::expected<core::Hash256, PermitFailure>
{
    const auto type = hashText(provider, batchTransferWitnessType);
    if (!type) {
        return std::unexpected{type.error()};
    }
    std::vector<abi::Value> hashes;
    hashes.reserve(entries.size());
    for (const auto& entry : entries) {
        const auto hash = deriveTransferWitness(entry, provider);
        if (!hash) {
            return std::unexpected{hash.error()};
        }
        hashes.emplace_back(hash->bytes());
    }
    const auto arrayHash = hashValues(provider, hashes);
    if (!arrayHash) {
        return std::unexpected{arrayHash.error()};
    }
    const std::array values{abi::Value{type->bytes()}, abi::Value{arrayHash->bytes()}};
    return hashValues(provider, values);
}

auto deriveSignatureTransfer(std::span<const SignatureTransferTerms> entries,
    const crypto::KeccakProvider& provider, std::optional<core::Hash256> witness = {})
    -> std::expected<PermitHashes, PermitFailure>
{
    const auto& terms = entries.front();
    const bool batch = entries.size() > 1;
    const auto domain = permitDomainHash(terms.permit2, provider);
    if (!domain) {
        return std::unexpected{domain.error()};
    }
    const auto permissionsType = hashText(provider, "TokenPermissions(address token,uint256 amount)");
    if (!permissionsType) {
        return std::unexpected{permissionsType.error()};
    }
    std::vector<abi::Value> hashes;
    hashes.reserve(entries.size());
    for (const auto& entry : entries) {
        const std::array permissions{abi::Value{permissionsType->bytes()}, abi::Value{entry.token},
            abi::Value{entry.amount}};
        const auto hash = hashValues(provider, permissions);
        if (!hash) {
            return std::unexpected{hash.error()};
        }
        hashes.emplace_back(hash->bytes());
    }
    const auto details = batch ? hashValues(provider, hashes)
        : std::expected<core::Hash256, PermitFailure>{
            core::Hash256{std::get<abi::Word>(hashes.front())}};
    if (!details) {
        return std::unexpected{details.error()};
    }
    const auto type = hashText(provider, witness ? (batch ? batchTransferWitnessFullType : transferWitnessFullType) : batch
        ? "PermitBatchTransferFrom(TokenPermissions[] permitted,address spender,uint256 nonce,uint256 deadline)"
          "TokenPermissions(address token,uint256 amount)"
        : "PermitTransferFrom(TokenPermissions permitted,address spender,uint256 nonce,uint256 deadline)"
        "TokenPermissions(address token,uint256 amount)");
    if (!type) {
        return std::unexpected{type.error()};
    }
    std::vector values{abi::Value{type->bytes()}, abi::Value{details->bytes()},
        abi::Value{terms.spender.address}, abi::Value{terms.nonce}, abi::Value{number(terms.deadline)}};
    if (witness) {
        values.emplace_back(witness->bytes());
    }
    const auto structure = hashValues(provider, values);
    if (!structure) {
        return std::unexpected{structure.error()};
    }
    std::array<std::uint8_t, 66> preimage{0x19, 0x01};
    const auto domainBytes = domain->bytes();
    const auto structureBytes = structure->bytes();
    const auto out = std::ranges::copy(domainBytes, preimage.begin() + 2).out;
    std::ranges::copy(structureBytes, out);
    const auto digest = provider.digest(std::as_bytes(std::span{preimage}));
    if (!digest) {
        return std::unexpected{PermitFailure{digest.error()}};
    }
    if (*digest == zeroHash) {
        return std::unexpected{PermitFailure{crypto::Error::InvalidInput}};
    }
    return PermitHashes{*domain, *details, *structure, *digest};
}

}

SignatureTransferReview::SignatureTransferReview(SignatureTransferTerms terms,
    SignatureTransferObservation observed, PermitHashes hashes, std::uint64_t reviewedAt,
    std::optional<core::Hash256> witness) noexcept
    : m_witness{witness}, m_terms{terms}, m_observed{observed}, m_hashes{hashes},
      m_reviewedAt{reviewedAt}
{
}

auto SignatureTransferReview::capture(const SignatureTransferTerms& terms,
    const SignatureTransferObservation& observed, std::uint64_t now,
    const crypto::KeccakProvider& keccak) -> std::expected<SignatureTransferReview, PermitFailure>
{
    const auto intent = terms;
    const auto observation = observed;
    const auto checked = checkSignatureTransfer(intent, observation, now);
    if (!checked) {
        return std::unexpected{checked.error()};
    }
    const auto hashes = deriveSignatureTransfer(std::span{&intent, std::size_t{1}}, keccak);
    if (!hashes) {
        return std::unexpected{hashes.error()};
    }
    if (hashes->domainSeparator != observation.domainSeparator) {
        return std::unexpected{PermitFailure{PermitError::DomainMismatch}};
    }
    return SignatureTransferReview{intent, observation, *hashes, now};
}

auto SignatureTransferReview::captureWitness(const SignatureTransferTerms& terms,
    const SignatureTransferObservation& observed, std::uint64_t now,
    const crypto::KeccakProvider& keccak) -> std::expected<SignatureTransferReview, PermitFailure>
{
    const auto intent = terms;
    const auto observation = observed;
    const auto checked = checkSignatureTransfer(intent, observation, now);
    if (!checked) {
        return std::unexpected{checked.error()};
    }
    const auto witness = deriveTransferWitness(intent, keccak);
    if (!witness) {
        return std::unexpected{witness.error()};
    }
    const auto hashes = deriveSignatureTransfer(std::span{&intent, std::size_t{1}}, keccak, *witness);
    if (!hashes) {
        return std::unexpected{hashes.error()};
    }
    if (hashes->domainSeparator != observation.domainSeparator) {
        return std::unexpected{PermitFailure{PermitError::DomainMismatch}};
    }
    return SignatureTransferReview{intent, observation, *hashes, now, *witness};
}

auto SignatureTransferReview::witness() const noexcept -> std::optional<core::Hash256>
{
    return m_witness;
}

auto SignatureTransferReview::terms() const noexcept -> SignatureTransferTerms { return m_terms; }
auto SignatureTransferReview::observation() const noexcept -> SignatureTransferObservation
{
    return m_observed;
}
auto SignatureTransferReview::hashes() const noexcept -> PermitHashes { return m_hashes; }

auto SignatureTransferReview::prepare(const SignatureTransferObservation& current,
    std::uint64_t now, PermitDecision decision, const crypto::Signature& signature,
    const crypto::KeccakProvider& keccak, const crypto::RecoveryProvider& recovery) const
    -> std::expected<SignatureTransferCall, PermitFailure>
{
    if (decision != PermitDecision::Approve) {
        return std::unexpected{PermitFailure{PermitError::NotApproved}};
    }
    if (now < m_reviewedAt || !sameTransferObservation(m_observed, current)) {
        return std::unexpected{PermitFailure{PermitError::ObservationChanged}};
    }
    const auto checked = checkSignatureTransfer(m_terms, current, now);
    if (!checked) {
        return std::unexpected{checked.error()};
    }
    const auto canonical = signature;
    const auto recovered = crypto::recoverAddress(recovery, keccak, m_hashes.digest, canonical);
    if (!recovered) {
        return std::unexpected{PermitFailure{recovered.error()}};
    }
    if (*recovered != m_terms.owner) {
        return std::unexpected{PermitFailure{PermitError::WrongSigner}};
    }
    const auto bytes = canonical.bytes();
    abi::Bytes wire{bytes.begin(), bytes.end()};
    wire.push_back(static_cast<std::uint8_t>(27u + canonical.parity()));
    const std::array values{abi::Value{m_terms.token}, abi::Value{m_terms.amount},
        abi::Value{m_terms.nonce}, abi::Value{number(m_terms.deadline)},
        abi::Value{m_terms.recipient}, abi::Value{m_terms.amount}, abi::Value{m_terms.owner},
        abi::Value{std::move(wire)}};
    auto call = [&]() -> PreparedCall {
        if (!m_witness) {
            return flat(m_terms.permit2, {0x30, 0xf2, 0x8b, 0x7a}, values);
        }
        // String and dynamic bytes have identical canonical ABI layout.
        // The only accepted string is the fixed ASCII EIP-712 type stub.
        const std::array witnessValues{abi::Value{m_terms.token}, abi::Value{m_terms.amount},
            abi::Value{m_terms.nonce}, abi::Value{number(m_terms.deadline)},
            abi::Value{m_terms.recipient}, abi::Value{m_terms.amount}, abi::Value{m_terms.owner},
            abi::Value{m_witness->bytes()},
            abi::Value{abi::Bytes{transferWitnessStub.begin(), transferWitnessStub.end()}},
            values.back()};
        return flat(m_terms.permit2, {0x13, 0x7c, 0x29, 0xfe}, witnessValues);
    }();
    if (!call) {
        return std::unexpected{PermitFailure{call.error()}};
    }
    return SignatureTransferCall{std::move(*call), m_terms.owner};
}

namespace {

auto checkTransferBatch(std::span<const SignatureTransferTerms> terms,
    const SignatureTransferObservation& observed, std::uint64_t now)
    -> std::expected<void, PermitFailure>
{
    if (terms.size() < 2 || terms.size() > maximumPermitBatchTokens) {
        return std::unexpected{PermitFailure{PermitError::InvalidObservation}};
    }
    const auto& first = terms.front();
    for (std::size_t i = 0; i < terms.size(); ++i) {
        const auto& entry = terms[i];
        if (!sameTarget(first.permit2, entry.permit2) ||
            !sameTarget(first.spender, entry.spender) || first.owner != entry.owner ||
            first.nonce != entry.nonce || first.deadline != entry.deadline ||
            std::ranges::any_of(terms.first(i), [&](const auto& prior) {
                return prior.token == entry.token;
            })) {
            return std::unexpected{PermitFailure{PermitError::InvalidObservation}};
        }
        const auto checked = checkSignatureTransfer(entry, observed, now);
        if (!checked) {
            return std::unexpected{checked.error()};
        }
    }
    return {};
}

}

SignatureTransferBatchReview::SignatureTransferBatchReview(
    std::vector<SignatureTransferTerms> terms, SignatureTransferObservation observed,
    PermitHashes hashes, std::uint64_t reviewedAt, std::optional<core::Hash256> witness) noexcept
    : m_witness{witness}, m_terms{std::move(terms)}, m_observed{observed},
      m_hashes{hashes}, m_reviewedAt{reviewedAt}
{
}

auto SignatureTransferBatchReview::capture(std::span<const SignatureTransferTerms> terms,
    const SignatureTransferObservation& observed, std::uint64_t now,
    const crypto::KeccakProvider& keccak) -> std::expected<SignatureTransferBatchReview, PermitFailure>
{
    if (terms.size() < 2 || terms.size() > maximumPermitBatchTokens) {
        return std::unexpected{PermitFailure{PermitError::InvalidObservation}};
    }
    std::vector<SignatureTransferTerms> intent{terms.begin(), terms.end()};
    const auto observation = observed;
    const auto checked = checkTransferBatch(intent, observation, now);
    if (!checked) {
        return std::unexpected{checked.error()};
    }
    const auto hashes = deriveSignatureTransfer(intent, keccak);
    if (!hashes) {
        return std::unexpected{hashes.error()};
    }
    if (hashes->domainSeparator != observation.domainSeparator) {
        return std::unexpected{PermitFailure{PermitError::DomainMismatch}};
    }
    return SignatureTransferBatchReview{std::move(intent), observation, *hashes, now};
}

auto SignatureTransferBatchReview::captureWitness(std::span<const SignatureTransferTerms> terms,
    const SignatureTransferObservation& observed, std::uint64_t now,
    const crypto::KeccakProvider& keccak) -> std::expected<SignatureTransferBatchReview, PermitFailure>
{
    if (terms.size() < 2 || terms.size() > maximumPermitBatchTokens) {
        return std::unexpected{PermitFailure{PermitError::InvalidObservation}};
    }
    std::vector<SignatureTransferTerms> intent{terms.begin(), terms.end()};
    const auto observation = observed;
    const auto checked = checkTransferBatch(intent, observation, now);
    if (!checked) {
        return std::unexpected{checked.error()};
    }
    const auto witness = deriveBatchTransferWitness(intent, keccak);
    if (!witness) {
        return std::unexpected{witness.error()};
    }
    const auto hashes = deriveSignatureTransfer(intent, keccak, *witness);
    if (!hashes) {
        return std::unexpected{hashes.error()};
    }
    if (hashes->domainSeparator != observation.domainSeparator) {
        return std::unexpected{PermitFailure{PermitError::DomainMismatch}};
    }
    return SignatureTransferBatchReview{std::move(intent), observation, *hashes, now, *witness};
}

auto SignatureTransferBatchReview::witness() const noexcept -> std::optional<core::Hash256>
{
    return m_witness;
}

auto SignatureTransferBatchReview::terms() const -> std::vector<SignatureTransferTerms>
{
    return m_terms;
}

auto SignatureTransferBatchReview::observation() const noexcept -> SignatureTransferObservation
{
    return m_observed;
}

auto SignatureTransferBatchReview::hashes() const noexcept -> PermitHashes { return m_hashes; }

auto SignatureTransferBatchReview::prepare(const SignatureTransferObservation& current,
    std::uint64_t now, PermitDecision decision, const crypto::Signature& signature,
    const crypto::KeccakProvider& keccak, const crypto::RecoveryProvider& recovery) const
    -> std::expected<SignatureTransferCall, PermitFailure>
{
    if (decision != PermitDecision::Approve) {
        return std::unexpected{PermitFailure{PermitError::NotApproved}};
    }
    if (now < m_reviewedAt || !sameTransferObservation(m_observed, current)) {
        return std::unexpected{PermitFailure{PermitError::ObservationChanged}};
    }
    const auto checked = checkTransferBatch(m_terms, current, now);
    if (!checked) {
        return std::unexpected{checked.error()};
    }
    const auto& first = m_terms.front();
    const auto canonical = signature;
    const auto recovered = crypto::recoverAddress(recovery, keccak, m_hashes.digest, canonical);
    if (!recovered) {
        return std::unexpected{PermitFailure{recovered.error()}};
    }
    if (*recovered != first.owner) {
        return std::unexpected{PermitFailure{PermitError::WrongSigner}};
    }
    const auto bytes = canonical.bytes();
    abi::Bytes wire{bytes.begin(), bytes.end()};
    wire.push_back(static_cast<std::uint8_t>(27u + canonical.parity()));
    const auto addressType = scalar(abi::ScalarKind::Address);
    const auto uint = scalar(abi::ScalarKind::Unsigned, 256);
    const auto pair = tuple({addressType, uint});
    const auto permitType = tuple({array(pair), uint, uint});
    const auto signatureType = scalar(abi::ScalarKind::DynamicBytes);
    const auto schema = m_witness
        ? tuple({permitType, array(pair), addressType, scalar(abi::ScalarKind::FixedBytes, 32),
            scalar(abi::ScalarKind::String), signatureType})
        : tuple({permitType, array(pair), addressType, signatureType});
    aggregate::Node::Children permissions, transfers;
    permissions.reserve(m_terms.size());
    transfers.reserve(m_terms.size());
    for (const auto& entry : m_terms) {
        permissions.push_back({aggregate::Node::Children{{abi::ScalarValue{entry.token}},
            {abi::ScalarValue{entry.amount}}}});
        transfers.push_back({aggregate::Node::Children{{abi::ScalarValue{entry.recipient}},
            {abi::ScalarValue{entry.amount}}}});
    }
    aggregate::Node::Children fields{
        {aggregate::Node::Children{{std::move(permissions)}, {abi::ScalarValue{first.nonce}},
            {abi::ScalarValue{number(first.deadline)}}}},
        {std::move(transfers)}, {abi::ScalarValue{first.owner}}};
    if (m_witness) {
        const auto hash = m_witness->bytes();
        fields.push_back({abi::ScalarValue{abi::Bytes{hash.begin(), hash.end()}}});
        fields.push_back({abi::ScalarValue{std::string{batchTransferWitnessStub}}});
    }
    fields.push_back({abi::ScalarValue{std::move(wire)}});
    const aggregate::Node value{std::move(fields)};
    const auto selector = m_witness ? Selector{0xfe, 0x8e, 0xc1, 0xa7}
        : Selector{0xed, 0xd9, 0x44, 0x4b};
    auto call = bind(first.permit2, selector, aggregate::encode(schema, value));
    if (!call) {
        return std::unexpected{PermitFailure{call.error()}};
    }
    return SignatureTransferCall{std::move(*call), first.owner};
}

auto revokeAllowances(Target permit2, Target spender, std::span<const core::Address> tokens)
    -> PreparedCall
{
    if (tokens.size() < 2 || tokens.size() > maximumPermitBatchTokens) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    aggregate::Node::Children pairs;
    pairs.reserve(tokens.size());
    for (std::size_t i = 0; i < tokens.size(); ++i) {
        if (!permitIdentity(permit2, spender, tokens[i]) ||
            std::ranges::find(tokens.first(i), tokens[i]) != tokens.first(i).end()) {
            return std::unexpected{Failure{Error::InvalidIdentity}};
        }
        pairs.push_back({aggregate::Node::Children{{abi::ScalarValue{tokens[i]}},
            {abi::ScalarValue{spender.address}}}});
    }
    const auto addressType = scalar(abi::ScalarKind::Address);
    const auto schema = tuple({array(tuple({addressType, addressType}))});
    const aggregate::Node value{aggregate::Node::Children{{std::move(pairs)}}};
    return bind(permit2, {0xcc, 0x53, 0x28, 0x7f}, aggregate::encode(schema, value));
}

auto revokeAllowance(Target permit2, Target spender, const core::Address& token) -> PreparedCall
{
    if (!permitIdentity(permit2, spender, token)) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    constexpr std::array types{addr, addr, u160, abi::ScalarType{abi::ScalarKind::Unsigned, 48}};
    const std::array values{abi::ScalarValue{token}, abi::ScalarValue{spender.address},
        abi::ScalarValue{core::UInt256{}}, abi::ScalarValue{core::UInt256{}}};
    return typed(permit2, {0x87, 0x51, 0x7c, 0x45}, types, values);
}

auto invalidatePermitNonce(Target permit2, Target spender, const core::Address& token,
    std::uint64_t observedNonce, std::uint64_t newNonce) -> PreparedCall
{
    if (!permitIdentity(permit2, spender, token)) {
        return std::unexpected{Failure{Error::InvalidIdentity}};
    }
    if (newNonce > permitMax48 || newNonce <= observedNonce || newNonce - observedNonce > 65535) {
        return std::unexpected{Failure{Error::InvalidAmount}};
    }
    constexpr std::array types{addr, addr, abi::ScalarType{abi::ScalarKind::Unsigned, 48}};
    const std::array values{abi::ScalarValue{token}, abi::ScalarValue{spender.address},
        abi::ScalarValue{number(newNonce)}};
    return typed(permit2, {0x65, 0xd9, 0x72, 0x3c}, types, values);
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
