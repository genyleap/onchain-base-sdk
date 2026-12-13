#include <array>
#include <chrono>
#include <expected>
#include <string>
#include <variant>
#include <vector>

import onchain.core;
import onchain.encoding.rlp;
import onchain.encoding.abi;
import onchain.encoding.abi.aggregate;
import onchain.crypto;
import onchain.transport;
import onchain.evm.transaction;

int main()
{
    using onchain::core::UInt256;

    namespace rlp = onchain::encoding::rlp;

    namespace abi = onchain::encoding::abi;

    const auto value = UInt256::fromQuantity("0x100");
    const auto decimal = UInt256::fromDecimal("256");
    if (!value || !decimal || *decimal != *value || decimal->toDecimal() != "256") {
        return 1;
    }
    const auto encoded = rlp::encodeBytes({});
    const auto list = rlp::encodeList(rlp::EncodedItems{{0x80}, {0xc0}});
    if (!value || value->toQuantity() != "0x100" || !encoded || *encoded != rlp::Bytes{0x80} ||
        !list) {
        return 1;
    }
    const auto decoded = rlp::decodeList(*list);
    const auto integer = rlp::encodeUnsigned(value->bytes());
    if (!decoded || decoded->size() != 2 || !integer || *integer != rlp::Bytes{0x82, 0x01, 0x00}) {
        return 1;
    }
    const abi::Values values{*value, true, abi::Bytes{0x42}};
    constexpr std::array types{abi::Type::UInt256, abi::Type::Bool, abi::Type::DynamicBytes};
    const auto tuple = abi::encode(values);
    if (!tuple) {
        return 1;
    }
    const auto decodedTuple = abi::decode(types, *tuple);
    if (!decodedTuple || *decodedTuple != values) {
        return 1;
    }

    using abi::ScalarKind;

    using abi::ScalarType;

    const std::array scalarTypes{
        ScalarType{ScalarKind::Unsigned, 16},
        ScalarType{ScalarKind::String, 0},
        ScalarType{ScalarKind::Bool, 0},
        ScalarType{ScalarKind::Address, 0}};
    const auto address =
        onchain::core::Address::fromHex("0x00000000000000000000000000000000000000ab");
    if (!address) {
        return 1;
    }
    const abi::ScalarValues scalarValues{*value, std::string{"Base"}, true, *address};
    const auto scalarWire = abi::encodeScalars(scalarTypes, scalarValues);
    if (!scalarWire) {
        return 1;
    }
    const auto scalarDecoded = abi::decodeScalars(scalarTypes, *scalarWire);
    if (!scalarDecoded || *scalarDecoded != scalarValues) {
        return 1;
    }

    namespace aggregate = onchain::encoding::abi::aggregate;

    const aggregate::Schema schema{
        .kind = aggregate::Kind::Tuple,
        .children = {
            {.kind = aggregate::Kind::DynamicArray,
             .children = {{.kind = aggregate::Kind::Scalar, .scalar = {ScalarKind::Unsigned, 16}}}},
            {.kind = aggregate::Kind::Scalar, .scalar = {ScalarKind::String, 0}}}};
    const aggregate::Node aggregateValue{aggregate::Node::Children{
        aggregate::Node{aggregate::Node::Children{aggregate::Node{abi::ScalarValue{*value}}}},
        aggregate::Node{abi::ScalarValue{std::string{"Base"}}}}};
    const auto aggregateWire = aggregate::encode(schema, aggregateValue);
    if (!aggregateWire) {
        return 1;
    }
    const auto aggregateDecoded = aggregate::decode(schema, *aggregateWire);
    if (!aggregateDecoded || *aggregateDecoded != aggregateValue) {
        return 1;
    }

    const auto fixed = abi::makeFixedPointType(ScalarKind::UnsignedFixedPoint, 16, 2);
    if (!fixed) {
        return 1;
    }
    const std::array fixedTypes{*fixed, ScalarType{ScalarKind::Function, 0}};
    const abi::ScalarValues fixedValues{*value, abi::Bytes(24, 0xab)};
    const auto fixedWire = abi::encodeScalars(fixedTypes, fixedValues);
    if (!fixedWire) {
        return 1;
    }
    const auto fixedDecoded = abi::decodeScalars(fixedTypes, *fixedWire);
    if (!fixedDecoded || *fixedDecoded != fixedValues) {
        return 1;
    }

    using onchain::crypto::Signature;

    Signature::Bytes compact{};
    compact[31] = 1;
    compact[63] = 1;
    const auto signature = Signature::fromCompact(compact, 0);
    if (!signature || signature->bytes() != compact || signature->parity() != 0) {
        return 1;
    }

    namespace transaction = onchain::evm::transaction;
    const transaction::Fields fields{.chainId = *value, .gasLimit = 21000};
    const auto preimage = transaction::prepare(*value, fields);
    if (!preimage || preimage->empty() || preimage->front() != 0x02) {
        return 1;
    }

    namespace transport = onchain::transport;

    const auto now = transport::Clock::now();
    const auto request =
        transport::Request::create("request", {.deadline = now + std::chrono::seconds{1}}, now);
    if (!request) {
        return 1;
    }
    const auto reply = transport::acceptReply(*request, "reply", now);
    return reply && *reply == "reply" ? 0 : 1;
}
