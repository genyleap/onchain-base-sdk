#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <string>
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

int testScalarWidths()
{
    using abi::ScalarKind;

    using abi::ScalarType;

    for (std::uint16_t width{8}; width <= 256; width += 8) {
        const auto start = 32u - static_cast<std::size_t>(width / 8u);
        abi::Word unsignedMax{};
        for (std::size_t index{start}; index < unsignedMax.size(); ++index) {
            unsignedMax[index] = 0xff;
        }
        abi::Word signedMax = unsignedMax;
        signedMax[start] = 0x7f;
        abi::Word signedMin{};
        signedMin.fill(0xff);
        signedMin[start] = 0x80;
        for (std::size_t index{start + 1}; index < signedMin.size(); ++index) {
            signedMin[index] = 0;
        }
        const std::array types{
            ScalarType{ScalarKind::Unsigned, width},
            ScalarType{ScalarKind::Signed, width},
            ScalarType{ScalarKind::Signed, width}};
        const abi::ScalarValues values{
            core::UInt256{unsignedMax}, abi::SignedWord{signedMax}, abi::SignedWord{signedMin}};
        abi::Bytes expected{};
        for (const auto& word : {unsignedMax, signedMax, signedMin}) {
            expected.insert(expected.end(), word.begin(), word.end());
        }
        const auto encoded = abi::encodeScalars(types, values);
        const auto decoded = abi::decodeScalars(types, expected);
        if (!encoded || *encoded != expected || !decoded || *decoded != values) {
            return 30;
        }
        if (start != 0) {
            auto badUnsigned = unsignedMax;
            badUnsigned[start - 1] = 1;
            const std::array unsignedType{ScalarType{ScalarKind::Unsigned, width}};
            const abi::ScalarValues unsignedValues{core::UInt256{badUnsigned}};
            const abi::Bytes unsignedWire(badUnsigned.begin(), badUnsigned.end());
            if (!hasError(
                    abi::encodeScalars(unsignedType, unsignedValues), abi::Error::NonCanonical) ||
                !hasError(
                    abi::decodeScalars(unsignedType, unsignedWire), abi::Error::NonCanonical)) {
                return 31;
            }
            auto badSigned = signedMin;
            badSigned[start - 1] = 0;
            const std::array signedType{ScalarType{ScalarKind::Signed, width}};
            const abi::ScalarValues signedValues{abi::SignedWord{badSigned}};
            const abi::Bytes signedWire(badSigned.begin(), badSigned.end());
            if (!hasError(abi::encodeScalars(signedType, signedValues), abi::Error::NonCanonical) ||
                !hasError(abi::decodeScalars(signedType, signedWire), abi::Error::NonCanonical)) {
                return 32;
            }
        }
    }

    for (std::uint16_t width{1}; width <= 32; ++width) {
        const std::array types{ScalarType{ScalarKind::FixedBytes, width}};
        const abi::ScalarValues values{abi::Bytes(width, 0xab)};
        abi::Bytes expected(32, 0);
        for (std::size_t index{}; index < width; ++index) {
            expected[index] = 0xab;
        }
        const auto encoded = abi::encodeScalars(types, values);
        const auto decoded = abi::decodeScalars(types, expected);
        if (!encoded || *encoded != expected || !decoded || *decoded != values) {
            return 33;
        }
        if (width != 32) {
            expected[width] = 1;
            if (!hasError(abi::decodeScalars(types, expected), abi::Error::NonCanonical)) {
                return 34;
            }
        }
    }
    const std::array invalid{ScalarType{ScalarKind::Signed, 7}};
    if (!hasError(abi::decodeScalars(invalid, abi::Bytes(32, 0)), abi::Error::InvalidType)) {
        return 35;
    }
    const std::array fixed{ScalarType{ScalarKind::FixedBytes, 3}};
    return hasError(
               abi::encodeScalars(fixed, abi::ScalarValues{abi::Bytes{1, 2}}),
               abi::Error::NonCanonical)
               ? 0
               : 36;
}

int testStrings()
{
    using abi::ScalarKind;

    using abi::ScalarType;

    const std::array types{
        ScalarType{ScalarKind::String, 0}, ScalarType{ScalarKind::DynamicBytes, 0}};
    const std::string utf8{"\xc3\xa9\x00\xf0\x9f\x98\x80", 7};
    const abi::ScalarValues values{utf8, abi::Bytes{0xff}};
    abi::Bytes expected(192, 0);
    expected[31] = 64;
    expected[63] = 128;
    expected[95] = 7;
    const abi::Bytes utf8Bytes{0xc3, 0xa9, 0, 0xf0, 0x9f, 0x98, 0x80};
    for (std::size_t index{}; index < utf8Bytes.size(); ++index) {
        expected[96 + index] = utf8Bytes[index];
    }
    expected[159] = 1;
    expected[160] = 0xff;
    const auto encoded = abi::encodeScalars(types, values);
    const auto decoded = abi::decodeScalars(types, expected);
    if (!encoded || *encoded != expected || !decoded || *decoded != values) {
        return 40;
    }

    const std::array stringType{ScalarType{ScalarKind::String, 0}};
    for (const auto& invalid :
         {std::string{"\xc0\x80"},
          std::string{"\xed\xa0\x80"},
          std::string{"\xf4\x90\x80\x80"},
          std::string{"\xe2\x82"},
          std::string{"\x80"},
          std::string{"\xe2\x28\xa1"}}) {
        if (!hasError(
                abi::encodeScalars(stringType, abi::ScalarValues{invalid}),
                abi::Error::NonCanonical)) {
            return 41;
        }
    }
    expected[96] = 0xff;
    if (!hasError(abi::decodeScalars(types, expected), abi::Error::NonCanonical)) {
        return 42;
    }

    const abi::ScalarValues oversized{std::string(abi::maximumEncodedSize, 'a')};
    if (!hasError(abi::encodeScalars(stringType, oversized), abi::Error::SizeLimit) ||
        !hasError(
            abi::encodeScalars(stringType, abi::ScalarValues{abi::Bytes{}}),
            abi::Error::InvalidType) ||
        !hasError(abi::encodeScalars(stringType, {}), abi::Error::InvalidType)) {
        return 43;
    }
    return 0;
}

int testFixedPointAndFunction()
{
    using abi::ScalarKind;

    using abi::ScalarType;

    const auto signedType = abi::makeFixedPointType(ScalarKind::FixedPoint, 16, 2);
    const auto unsignedType = abi::makeFixedPointType(ScalarKind::UnsignedFixedPoint, 16, 2);
    if (!signedType || !unsignedType) {
        return 50;
    }
    // -12.34 and +12.34 are passed as exact scaled integers -1234 and 1234.
    abi::Word negative{};
    negative.fill(0xff);
    negative[30] = 0xfb;
    negative[31] = 0x2e;
    abi::Word positive{};
    positive[30] = 0x04;
    positive[31] = 0xd2;
    abi::Bytes function(24, 0);
    function[19] = 0xab;
    function[20] = 0xa9;
    function[21] = 0x05;
    function[22] = 0x9c;
    function[23] = 0xbb;
    const std::array types{*signedType, *unsignedType, ScalarType{ScalarKind::Function, 0}};
    const abi::ScalarValues values{abi::SignedWord{negative}, core::UInt256{positive}, function};
    abi::Bytes expected(96, 0);
    for (std::size_t index{}; index < 32; ++index) {
        expected[index] = negative[index];
        expected[32 + index] = positive[index];
    }
    for (std::size_t index{}; index < function.size(); ++index) {
        expected[64 + index] = function[index];
    }
    const auto encoded = abi::encodeScalars(types, values);
    const auto decoded = abi::decodeScalars(types, expected);
    if (!encoded || *encoded != expected || !decoded || *decoded != values) {
        return 51;
    }
    for (std::uint16_t width{8}; width <= 256; width += 8) {
        for (std::uint16_t decimals{1}; decimals <= 80; ++decimals) {
            for (const auto kind : {ScalarKind::FixedPoint, ScalarKind::UnsignedFixedPoint}) {
                const auto type = abi::makeFixedPointType(kind, width, decimals);
                if (!type || !abi::isValidScalarType(*type)) {
                    return 52;
                }
            }
        }
    }
    if (abi::makeFixedPointType(ScalarKind::Signed, 128, 18) ||
        abi::makeFixedPointType(ScalarKind::FixedPoint, 7, 18) ||
        abi::makeFixedPointType(ScalarKind::FixedPoint, 264, 18) ||
        abi::makeFixedPointType(ScalarKind::FixedPoint, 128, 0) ||
        abi::makeFixedPointType(ScalarKind::FixedPoint, 128, 81) ||
        abi::isValidScalarType({ScalarKind::FixedPoint, 0}) ||
        abi::isValidScalarType({ScalarKind::Function, 24})) {
        return 53;
    }
    expected[0] = 0;
    if (!hasError(abi::decodeScalars(types, expected), abi::Error::NonCanonical)) {
        return 54;
    }
    expected[0] = 0xff;
    expected[32] = 1;
    if (!hasError(abi::decodeScalars(types, expected), abi::Error::NonCanonical)) {
        return 55;
    }
    expected[32] = 0;
    expected[95] = 1;
    if (!hasError(abi::decodeScalars(types, expected), abi::Error::NonCanonical)) {
        return 56;
    }
    const std::array functionType{ScalarType{ScalarKind::Function, 0}};
    return hasError(
               abi::encodeScalars(functionType, abi::ScalarValues{abi::Bytes(23, 0)}),
               abi::Error::NonCanonical)
               ? 0
               : 57;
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
    if (test == "widths") {
        return testScalarWidths();
    }
    if (test == "strings") {
        return testStrings();
    }
    if (test == "fixedpoint") {
        return testFixedPointAndFunction();
    }
    return 1;
}
