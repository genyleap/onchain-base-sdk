#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <string_view>
#include <variant>
#include <vector>

import onchain.core;
import onchain.encoding.abi;

namespace {

namespace abi = onchain::encoding::abi;

namespace core = onchain::core;

template <typename T>
bool hasError(const std::expected<T, abi::Error>& result, abi::Error error)
{
    return !result && result.error() == error;
}

int testStatic()
{
    const auto amount = core::UInt256::fromQuantity("0x1234");
    const auto address = core::Address::fromHex("0x00112233445566778899aabbccddeeff00112233");
    if (!amount || !address) {
        return 1;
    }
    abi::Word word{};
    word.front() = 0xab;
    word.back() = 0xcd;
    const abi::Values values{*amount, *address, true, word};
    constexpr std::array types{
        abi::Type::UInt256, abi::Type::Address, abi::Type::Bool, abi::Type::Bytes32};
    const auto encoded = abi::encode(values);
    if (!encoded || encoded->size() != 128) {
        return 2;
    }
    abi::Bytes expected(128, 0);
    expected[30] = 0x12;
    expected[31] = 0x34;
    const std::array<std::uint8_t, 20> addressBytes{0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66,
                                                    0x77, 0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd,
                                                    0xee, 0xff, 0x00, 0x11, 0x22, 0x33};
    for (std::size_t index{}; index < addressBytes.size(); ++index) {
        expected[44 + index] = addressBytes[index];
    }
    expected[95] = 1;
    expected[96] = 0xab;
    expected[127] = 0xcd;
    const auto decoded = abi::decode(types, expected);
    if (*encoded != expected || !decoded || *decoded != values) {
        return 3;
    }
    expected[32] = 1;
    if (!hasError(abi::decode(types, expected), abi::Error::NonCanonical)) {
        return 4;
    }
    expected[32] = 0;
    expected[95] = 2;
    if (!hasError(abi::decode(types, expected), abi::Error::NonCanonical)) {
        return 5;
    }
    expected[95] = 1;
    expected[64] = 1;
    return hasError(abi::decode(types, expected), abi::Error::NonCanonical) ? 0 : 6;
}

int testDynamic()
{
    const abi::Values values{abi::Bytes{0x61, 0x62, 0x63}, true, abi::Bytes{}};
    constexpr std::array types{abi::Type::DynamicBytes, abi::Type::Bool, abi::Type::DynamicBytes};
    abi::Bytes expected(192, 0);
    expected[31] = 96;
    expected[63] = 1;
    expected[95] = 160;
    expected[127] = 3;
    expected[128] = 0x61;
    expected[129] = 0x62;
    expected[130] = 0x63;
    const auto encoded = abi::encode(values);
    const auto decoded = abi::decode(types, expected);
    if (!encoded || *encoded != expected || !decoded || *decoded != values) {
        return 10;
    }
    const auto empty = abi::encode({});
    const auto emptyDecoded = abi::decode({}, {});
    if (!empty || !empty->empty() || !emptyDecoded || !emptyDecoded->empty()) {
        return 11;
    }
    expected[95] = 96;
    if (!hasError(abi::decode(types, expected), abi::Error::NonCanonical)) {
        return 12;
    }
    expected[95] = 160;
    expected[31] = 128;
    if (!hasError(abi::decode(types, expected), abi::Error::NonCanonical)) {
        return 13;
    }
    expected[31] = 96;
    expected[159] = 1;
    if (!hasError(abi::decode(types, expected), abi::Error::NonCanonical)) {
        return 14;
    }
    expected[159] = 0;
    expected[0] = 1;
    if (!hasError(abi::decode(types, expected), abi::Error::SizeLimit)) {
        return 15;
    }
    expected[0] = 0;
    expected[96] = 1;
    if (!hasError(abi::decode(types, expected), abi::Error::SizeLimit)) {
        return 16;
    }
    expected[96] = 0;
    expected.pop_back();
    if (!hasError(abi::decode(types, expected), abi::Error::Truncated)) {
        return 17;
    }
    expected.push_back(0);
    expected.push_back(0);
    return hasError(abi::decode(types, expected), abi::Error::TrailingData) ? 0 : 18;
}

int testLimits()
{
    constexpr std::array types{abi::Type::DynamicBytes};
    const abi::Values maximum{abi::Bytes(abi::maximumEncodedSize - 64, 0x42)};
    const auto encoded = abi::encode(maximum);
    if (!encoded || encoded->size() != abi::maximumEncodedSize) {
        return 20;
    }
    const auto decoded = abi::decode(types, *encoded);
    if (!decoded || *decoded != maximum) {
        return 21;
    }
    const abi::Values oversized{abi::Bytes(abi::maximumEncodedSize - 63, 0)};
    if (!hasError(abi::encode(oversized), abi::Error::SizeLimit)) {
        return 22;
    }
    if (!hasError(
            abi::encode(abi::Values(abi::maximumParameterCount + 1, false)),
            abi::Error::SizeLimit)) {
        return 23;
    }
    constexpr std::array invalid{static_cast<abi::Type>(99)};
    if (!hasError(abi::decode(invalid, abi::Bytes(32, 0)), abi::Error::InvalidType) ||
        !hasError(abi::decode(types, abi::Bytes(31, 0)), abi::Error::Truncated) ||
        !hasError(abi::decode({}, abi::Bytes{0}), abi::Error::TrailingData)) {
        return 24;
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
    if (test == "static") {
        return testStatic();
    }
    if (test == "dynamic") {
        return testDynamic();
    }
    if (test == "limits") {
        return testLimits();
    }
    return 1;
}
