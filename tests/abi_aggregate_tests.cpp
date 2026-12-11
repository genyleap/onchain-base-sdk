#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

import onchain.core;
import onchain.encoding.abi;
import onchain.encoding.abi.aggregate;

namespace {

namespace abi = onchain::encoding::abi;

namespace aggregate = onchain::encoding::abi::aggregate;

using aggregate::Kind;

using aggregate::Node;

using aggregate::Schema;

using abi::ScalarKind;

using onchain::core::UInt256;

static_assert(Node{abi::ScalarValue{true}} == Node{abi::ScalarValue{true}});
static_assert(Node{abi::ScalarValue{true}} != Node{abi::ScalarValue{false}});
static_assert(!noexcept(Node{} == Node{}));

template <typename T>
bool hasError(const std::expected<T, abi::Error>& result, abi::Error error)
{
    return !result && result.error() == error;
}

Schema scalar(ScalarKind kind, std::uint16_t width = 0)
{
    return Schema{.kind = Kind::Scalar, .scalar = {kind, width}};
}

Schema tuple(std::vector<Schema> children)
{
    return Schema{.kind = Kind::Tuple, .children = std::move(children)};
}

Schema fixedArray(Schema element, std::size_t count)
{
    return Schema{.kind = Kind::FixedArray, .count = count, .children = {std::move(element)}};
}

Schema dynamicArray(Schema element)
{
    return Schema{.kind = Kind::DynamicArray, .children = {std::move(element)}};
}

Node group(Node::Children children)
{
    return Node{std::move(children)};
}

Node unsignedValue(std::uint16_t number)
{
    UInt256::Bytes bytes{};
    bytes[30] = static_cast<std::uint8_t>(number >> 8u);
    bytes[31] = static_cast<std::uint8_t>(number & 0xffu);
    return Node{abi::ScalarValue{UInt256{bytes}}};
}

Node stringValue(std::string string)
{
    return Node{abi::ScalarValue{std::move(string)}};
}

Node byteValue(abi::Bytes bytes)
{
    return Node{abi::ScalarValue{std::move(bytes)}};
}

void setWord(abi::Bytes& wire, std::size_t offset, std::size_t number)
{
    for (std::size_t index{}; index < 32; ++index) {
        wire[offset + 31 - index] = static_cast<std::uint8_t>(number & 0xffu);
        number >>= 8u;
    }
}

bool roundTrip(const Schema& schema, const Node& value, const abi::Bytes& expected)
{
    const auto encoded = aggregate::encode(schema, value);
    const auto decoded = aggregate::decode(schema, expected);
    return encoded && *encoded == expected && decoded && *decoded == value;
}

int testMixed()
{
    const auto one = unsignedValue(1);
    const auto two = unsignedValue(2);
    if (one != unsignedValue(1) || one == two || one == group({one}) ||
        group({one, two}) == group({two, one}) || group({one}) == group({one, two}) ||
        group({group({one})}) != group({group({one})}) ||
        group({group({one})}) == group({group({two})}) ||
        stringValue("a") == byteValue({0x61})) {
        return 6;
    }

    const auto schema = tuple(
        {fixedArray(scalar(ScalarKind::Unsigned, 16), 2),
         scalar(ScalarKind::String),
         tuple({scalar(ScalarKind::Bool), scalar(ScalarKind::DynamicBytes)}),
         dynamicArray(scalar(ScalarKind::Unsigned, 8))});
    const auto value = group(
        {group({unsignedValue(1), unsignedValue(256)}),
         stringValue("abc"),
         group({Node{abi::ScalarValue{true}}, byteValue({0xde, 0xad})}),
         group({unsignedValue(1), unsignedValue(2), unsignedValue(3)})});
    abi::Bytes expected(480, 0);
    setWord(expected, 0, 1);
    setWord(expected, 32, 256);
    setWord(expected, 64, 160);
    setWord(expected, 96, 224);
    setWord(expected, 128, 352);
    setWord(expected, 160, 3);
    expected[192] = 0x61;
    expected[193] = 0x62;
    expected[194] = 0x63;
    setWord(expected, 224, 1);
    setWord(expected, 256, 64);
    setWord(expected, 288, 2);
    expected[320] = 0xde;
    expected[321] = 0xad;
    setWord(expected, 352, 3);
    setWord(expected, 384, 1);
    setWord(expected, 416, 2);
    setWord(expected, 448, 3);
    if (!roundTrip(schema, value, expected)) {
        return 1;
    }

    setWord(expected, 256, 32);
    if (!hasError(aggregate::decode(schema, expected), abi::Error::NonCanonical)) {
        return 2;
    }
    setWord(expected, 256, 64);
    expected[351] = 1;
    if (!hasError(aggregate::decode(schema, expected), abi::Error::NonCanonical)) {
        return 3;
    }
    expected[351] = 0;
    expected.pop_back();
    if (!hasError(aggregate::decode(schema, expected), abi::Error::Truncated)) {
        return 4;
    }
    expected.push_back(3);
    expected.push_back(0);
    return hasError(aggregate::decode(schema, expected), abi::Error::TrailingData) ? 0 : 5;
}

int testArrays()
{
    const auto element = scalar(ScalarKind::String);
    const auto value = group({group({stringValue("a"), stringValue("")})});
    const auto dynamicSchema = tuple({dynamicArray(element)});
    abi::Bytes dynamicWire(224, 0);
    setWord(dynamicWire, 0, 32);
    setWord(dynamicWire, 32, 2);
    setWord(dynamicWire, 64, 64);
    setWord(dynamicWire, 96, 128);
    setWord(dynamicWire, 128, 1);
    dynamicWire[160] = 0x61;
    if (!roundTrip(dynamicSchema, value, dynamicWire)) {
        return 10;
    }
    setWord(dynamicWire, 64, 96);
    if (!hasError(aggregate::decode(dynamicSchema, dynamicWire), abi::Error::NonCanonical)) {
        return 11;
    }

    const auto fixedSchema = tuple({fixedArray(element, 2)});
    abi::Bytes fixedWire(192, 0);
    setWord(fixedWire, 0, 32);
    setWord(fixedWire, 32, 64);
    setWord(fixedWire, 64, 128);
    setWord(fixedWire, 96, 1);
    fixedWire[128] = 0x61;
    if (!roundTrip(fixedSchema, value, fixedWire) ||
        !hasError(
            aggregate::encode(fixedSchema, group({group({stringValue("a")})})),
            abi::Error::InvalidType)) {
        return 12;
    }
    abi::Bytes emptyWire(64, 0);
    setWord(emptyWire, 0, 32);
    if (!roundTrip(dynamicSchema, group({group({})}), emptyWire)) {
        return 13;
    }
    const auto nested =
        tuple({dynamicArray(tuple({scalar(ScalarKind::Unsigned, 8), scalar(ScalarKind::Bool)}))});
    const auto nestedValue = group({group(
        {group({unsignedValue(3), Node{abi::ScalarValue{false}}}),
         group({unsignedValue(4), Node{abi::ScalarValue{true}}})})});
    abi::Bytes nestedWire(192, 0);
    setWord(nestedWire, 0, 32);
    setWord(nestedWire, 32, 2);
    setWord(nestedWire, 64, 3);
    setWord(nestedWire, 128, 4);
    setWord(nestedWire, 160, 1);
    return roundTrip(nested, nestedValue, nestedWire) ? 0 : 14;
}

int testLimits()
{
    const auto emptyTuple = tuple({});
    if (!roundTrip(emptyTuple, group({}), {})) {
        return 20;
    }

    const auto emptyElements = tuple({dynamicArray(emptyTuple)});
    abi::Bytes wire(64, 0);
    setWord(wire, 0, 32);
    setWord(wire, 32, aggregate::maximumNodes - 2);
    const auto maximum = group({group(Node::Children(aggregate::maximumNodes - 2, group({})))});
    if (!roundTrip(emptyElements, maximum, wire)) {
        return 21;
    }
    setWord(wire, 32, aggregate::maximumNodes - 1);
    if (!hasError(aggregate::decode(emptyElements, wire), abi::Error::SizeLimit)) {
        return 22;
    }

    auto schema = scalar(ScalarKind::Unsigned, 8);
    auto value = unsignedValue(1);
    for (std::size_t level{1}; level < aggregate::maximumDepth; ++level) {
        schema = tuple({std::move(schema)});
        value = group({std::move(value)});
    }
    abi::Bytes oneWord(32, 0);
    oneWord.back() = 1;
    if (!roundTrip(schema, value, oneWord)) {
        return 23;
    }
    schema = tuple({std::move(schema)});
    value = group({std::move(value)});
    if (!hasError(aggregate::encode(schema, value), abi::Error::SizeLimit) ||
        !hasError(aggregate::decode(schema, oneWord), abi::Error::SizeLimit)) {
        return 24;
    }
    const auto invalidSchema = tuple({dynamicArray(scalar(ScalarKind::Signed, 7))});
    if (!hasError(aggregate::encode(invalidSchema, group({group({})})), abi::Error::InvalidType) ||
        !hasError(
            aggregate::decode(tuple({fixedArray(emptyTuple, 0)}), {}), abi::Error::InvalidType) ||
        !hasError(
            aggregate::encode(tuple({scalar(ScalarKind::Bool)}), group({unsignedValue(1)})),
            abi::Error::InvalidType)) {
        return 25;
    }
    const auto bytesSchema = tuple({scalar(ScalarKind::DynamicBytes)});
    const auto oversized = group({byteValue(abi::Bytes(abi::maximumEncodedSize, 0))});
    if (!hasError(aggregate::encode(bytesSchema, oversized), abi::Error::SizeLimit) ||
        !hasError(
            aggregate::decode(bytesSchema, abi::Bytes(abi::maximumEncodedSize + 1, 0)),
            abi::Error::SizeLimit)) {
        return 26;
    }
    return 0;
}

}

int main(int argc, char** argv)
{
    if (argc != 2) {
        return 1;
    }
    const std::string_view test{argv[1]};
    if (test == "mixed") {
        return testMixed();
    }
    if (test == "arrays") {
        return testArrays();
    }
    if (test == "limits") {
        return testLimits();
    }
    return 1;
}
