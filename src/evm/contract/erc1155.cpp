module;

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <string>
#include <utility>
#include <variant>
#include <vector>

module onchain.evm.contract.erc1155;

import onchain.core;
import onchain.encoding.abi;
import onchain.encoding.abi.aggregate;
import onchain.evm.contract;

namespace onchain::evm::contract::erc1155 {

namespace {

namespace abi = encoding::abi;
namespace aggregate = encoding::abi::aggregate;
using Selector = std::array<std::uint8_t, 4>;

constexpr Selector balanceOfSelector{0x00, 0xfd, 0xd5, 0x8e};
constexpr Selector balanceOfBatchSelector{0x4e, 0x12, 0x73, 0xf4};
constexpr Selector isApprovedForAllSelector{0xe9, 0x85, 0xe9, 0xc5};
constexpr Selector setApprovalForAllSelector{0xa2, 0x2c, 0xb4, 0x65};
constexpr Selector safeTransferFromSelector{0xf2, 0x42, 0x43, 0x2a};
constexpr Selector safeBatchTransferFromSelector{0x2e, 0xb2, 0xc2, 0xd6};
constexpr Selector uriSelector{0x0e, 0x89, 0x34, 0x1c};
constexpr Selector supportsInterfaceSelector{0x01, 0xff, 0xc9, 0xa7};

auto scalar(abi::ScalarKind kind, std::uint16_t width = 0) -> aggregate::Schema
{
    return aggregate::Schema{.kind = aggregate::Kind::Scalar, .scalar = {kind, width}};
}

auto tuple(std::vector<aggregate::Schema> children) -> aggregate::Schema
{
    return aggregate::Schema{.kind = aggregate::Kind::Tuple, .children = std::move(children)};
}

auto dynamicArray(aggregate::Schema element) -> aggregate::Schema
{
    return aggregate::Schema{
        .kind = aggregate::Kind::DynamicArray, .children = {std::move(element)}};
}

auto group(aggregate::Node::Children children) -> aggregate::Node
{
    return aggregate::Node{std::move(children)};
}

auto addressNode(const core::Address& address) -> aggregate::Node
{
    return aggregate::Node{abi::ScalarValue{address}};
}

auto amountNode(const core::UInt256& amount) -> aggregate::Node
{
    return aggregate::Node{abi::ScalarValue{amount}};
}

auto prepare(
    Target token,
    const Selector& selector,
    const aggregate::Schema& schema,
    const aggregate::Node& value) -> PreparedCall
{
    const auto parameters = aggregate::encode(schema, value);
    if (!parameters) {
        return std::unexpected{Failure{parameters.error()}};
    }
    auto call = bindCall(token, selector, *parameters);
    if (!call) {
        return std::unexpected{Failure{call.error()}};
    }
    return *call;
}

auto scalarTuple(std::vector<aggregate::Schema> fields) -> aggregate::Schema
{
    return tuple(std::move(fields));
}

auto uintArraySchema() -> aggregate::Schema
{
    return dynamicArray(scalar(abi::ScalarKind::Unsigned, 256));
}

}

auto balanceOf(Target token, const core::Address& owner, const core::UInt256& id) -> PreparedCall
{
    const auto schema =
        scalarTuple({scalar(abi::ScalarKind::Address), scalar(abi::ScalarKind::Unsigned, 256)});
    const auto value = group({addressNode(owner), amountNode(id)});
    return prepare(token, balanceOfSelector, schema, value);
}

auto balanceOfBatch(
    Target token,
    std::span<const core::Address> owners,
    std::span<const core::UInt256> ids) -> PreparedCall
{
    if (owners.size() != ids.size()) {
        return std::unexpected{Failure{Error::MismatchedBatch}};
    }
    if (owners.size() > maximumBatchItems) {
        return std::unexpected{Failure{Error::SizeLimit}};
    }
    aggregate::Node::Children ownerValues{};
    ownerValues.reserve(owners.size());
    for (const auto& owner : owners) {
        ownerValues.push_back(addressNode(owner));
    }
    aggregate::Node::Children idValues{};
    idValues.reserve(ids.size());
    for (const auto& id : ids) {
        idValues.push_back(amountNode(id));
    }
    const auto schema =
        scalarTuple({dynamicArray(scalar(abi::ScalarKind::Address)), uintArraySchema()});
    const auto value = group({group(std::move(ownerValues)), group(std::move(idValues))});
    return prepare(token, balanceOfBatchSelector, schema, value);
}

auto isApprovedForAll(
    Target token,
    const core::Address& owner,
    const core::Address& operatorAddress) -> PreparedCall
{
    const auto schema =
        scalarTuple({scalar(abi::ScalarKind::Address), scalar(abi::ScalarKind::Address)});
    const auto value = group({addressNode(owner), addressNode(operatorAddress)});
    return prepare(token, isApprovedForAllSelector, schema, value);
}

auto setApprovalForAll(Target token, const core::Address& operatorAddress, bool approved)
    -> PreparedCall
{
    const auto schema =
        scalarTuple({scalar(abi::ScalarKind::Address), scalar(abi::ScalarKind::Bool)});
    const auto value =
        group({addressNode(operatorAddress), aggregate::Node{abi::ScalarValue{approved}}});
    return prepare(token, setApprovalForAllSelector, schema, value);
}

auto safeTransferFrom(
    Target token,
    const core::Address& from,
    const core::Address& to,
    const core::UInt256& id,
    const core::UInt256& amount,
    std::span<const std::uint8_t> data) -> PreparedCall
{
    if (data.size() > abi::maximumEncodedSize) {
        return std::unexpected{Failure{abi::Error::SizeLimit}};
    }
    const auto schema = scalarTuple(
        {scalar(abi::ScalarKind::Address),
         scalar(abi::ScalarKind::Address),
         scalar(abi::ScalarKind::Unsigned, 256),
         scalar(abi::ScalarKind::Unsigned, 256),
         scalar(abi::ScalarKind::DynamicBytes)});
    const auto value = group(
        {addressNode(from),
         addressNode(to),
         amountNode(id),
         amountNode(amount),
         aggregate::Node{abi::ScalarValue{abi::Bytes(data.begin(), data.end())}}});
    return prepare(token, safeTransferFromSelector, schema, value);
}

auto safeBatchTransferFrom(
    Target token,
    const core::Address& from,
    const core::Address& to,
    std::span<const core::UInt256> ids,
    std::span<const core::UInt256> amounts,
    std::span<const std::uint8_t> data) -> PreparedCall
{
    if (ids.size() != amounts.size()) {
        return std::unexpected{Failure{Error::MismatchedBatch}};
    }
    if (ids.size() > maximumBatchItems) {
        return std::unexpected{Failure{Error::SizeLimit}};
    }
    if (data.size() > abi::maximumEncodedSize) {
        return std::unexpected{Failure{abi::Error::SizeLimit}};
    }
    aggregate::Node::Children idValues{};
    idValues.reserve(ids.size());
    for (const auto& id : ids) {
        idValues.push_back(amountNode(id));
    }
    aggregate::Node::Children amountValues{};
    amountValues.reserve(amounts.size());
    for (const auto& amount : amounts) {
        amountValues.push_back(amountNode(amount));
    }
    const auto schema = scalarTuple(
        {scalar(abi::ScalarKind::Address),
         scalar(abi::ScalarKind::Address),
         uintArraySchema(),
         uintArraySchema(),
         scalar(abi::ScalarKind::DynamicBytes)});
    const auto value = group(
        {addressNode(from),
         addressNode(to),
         group(std::move(idValues)),
         group(std::move(amountValues)),
         aggregate::Node{abi::ScalarValue{abi::Bytes(data.begin(), data.end())}}});
    return prepare(token, safeBatchTransferFromSelector, schema, value);
}

auto uri(Target token, const core::UInt256& id) -> PreparedCall
{
    const auto schema = scalarTuple({scalar(abi::ScalarKind::Unsigned, 256)});
    const auto value = group({amountNode(id)});
    return prepare(token, uriSelector, schema, value);
}

auto supportsInterface(Target token, std::span<const std::uint8_t, 4> interfaceId) -> PreparedCall
{
    const auto schema = scalarTuple({scalar(abi::ScalarKind::FixedBytes, 4)});
    const auto value = group(
        {aggregate::Node{abi::ScalarValue{abi::Bytes{interfaceId.begin(), interfaceId.end()}}}});
    return prepare(token, supportsInterfaceSelector, schema, value);
}

auto decodeAmount(std::span<const std::uint8_t> bytes) -> std::expected<core::UInt256, abi::Error>
{
    const std::array schema{abi::Type::UInt256};
    auto result = abi::decode(schema, bytes);
    if (!result) {
        return std::unexpected{result.error()};
    }
    return std::get<core::UInt256>(result->front());
}

auto decodeAmounts(std::span<const std::uint8_t> bytes)
    -> std::expected<std::vector<core::UInt256>, abi::Error>
{
    const auto schema = tuple({uintArraySchema()});
    auto result = aggregate::decode(schema, bytes);
    if (!result) {
        return std::unexpected{result.error()};
    }
    const auto& tupleValues = std::get<aggregate::Node::Children>(result->data);
    const auto& arrayValues = std::get<aggregate::Node::Children>(tupleValues.front().data);
    if (arrayValues.size() > maximumBatchItems) {
        return std::unexpected{abi::Error::SizeLimit};
    }
    std::vector<core::UInt256> amounts{};
    amounts.reserve(arrayValues.size());
    for (const auto& value : arrayValues) {
        amounts.push_back(std::get<core::UInt256>(std::get<abi::ScalarValue>(value.data)));
    }
    return amounts;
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
