#include <cstdint>
#include <expected>
#include <string_view>
#include <vector>

import onchain.encoding.rlp;

namespace {

namespace rlp = onchain::encoding::rlp;

bool roundTrip(const rlp::Bytes& bytes, const rlp::Bytes& expected)
{
    const auto encoded = rlp::encodeBytes(bytes);
    if (!encoded || *encoded != expected) {
        return false;
    }
    const auto decoded = rlp::decodeBytes(*encoded);
    return decoded && *decoded == bytes;
}

bool rejected(const rlp::Bytes& bytes, rlp::Error error)
{
    const auto decoded = rlp::decodeBytes(bytes);
    return !decoded && decoded.error() == error;
}

int testBytes()
{
    if (!roundTrip({}, {0x80}) || !roundTrip({0x00}, {0x00}) || !roundTrip({0x7f}, {0x7f}) ||
        !roundTrip({0x80}, {0x81, 0x80}) ||
        !roundTrip({0x64, 0x6f, 0x67}, {0x83, 0x64, 0x6f, 0x67})) {
        return 1;
    }
    const rlp::Bytes shortPayload(55, 0x61);
    rlp::Bytes shortExpected{0xb7};
    shortExpected.insert(shortExpected.end(), shortPayload.begin(), shortPayload.end());
    const rlp::Bytes longPayload(56, 0x61);
    rlp::Bytes longExpected{0xb8, 56};
    longExpected.insert(longExpected.end(), longPayload.begin(), longPayload.end());
    if (!roundTrip(shortPayload, shortExpected) || !roundTrip(longPayload, longExpected)) {
        return 2;
    }
    if (!rejected({}, rlp::Error::Truncated) || !rejected({0x82, 0x01}, rlp::Error::Truncated) ||
        !rejected({0x81, 0x7f}, rlp::Error::NonCanonical) ||
        !rejected({0xb8, 0x01, 0x80}, rlp::Error::NonCanonical) ||
        !rejected({0xb9, 0x00, 0x38}, rlp::Error::NonCanonical) ||
        !rejected({0x80, 0x80}, rlp::Error::TrailingData) ||
        !rejected({0xc0}, rlp::Error::UnexpectedList) ||
        !rejected({0xbb, 0xff, 0xff, 0xff, 0xff}, rlp::Error::SizeLimit)) {
        return 3;
    }
    const rlp::Bytes maximum(rlp::maximumPayloadSize, 0x42);
    const auto encoded = rlp::encodeBytes(maximum);
    if (!encoded || encoded->size() != maximum.size() + 4) {
        return 4;
    }
    const auto decoded = rlp::decodeBytes(*encoded);
    const auto oversized = rlp::encodeBytes(rlp::Bytes(rlp::maximumPayloadSize + 1, 0));
    return decoded && *decoded == maximum && !oversized &&
                   oversized.error() == rlp::Error::SizeLimit
               ? 0
               : 5;
}

template <typename T>
bool hasError(const std::expected<T, rlp::Error>& result, rlp::Error error)
{
    return !result && result.error() == error;
}

bool listRoundTrip(const rlp::EncodedItems& items, const rlp::Bytes& wire)
{
    const auto encoded = rlp::encodeList(items);
    if (!encoded || *encoded != wire) {
        return false;
    }
    const auto decoded = rlp::decodeList(wire);
    return decoded && *decoded == items;
}

int testLists()
{
    if (!listRoundTrip({}, {0xc0}) ||
        !listRoundTrip(
            {{0x83, 0x63, 0x61, 0x74}, {0x83, 0x64, 0x6f, 0x67}},
            {0xc8, 0x83, 0x63, 0x61, 0x74, 0x83, 0x64, 0x6f, 0x67}) ||
        !listRoundTrip(
            {{0xc0}, {0xc1, 0xc0}, {0xc3, 0xc0, 0xc1, 0xc0}},
            {0xc7, 0xc0, 0xc1, 0xc0, 0xc3, 0xc0, 0xc1, 0xc0})) {
        return 10;
    }

    const rlp::EncodedItems shortItems(55, rlp::Bytes{0x01});
    rlp::Bytes shortWire(56, 0x01);
    shortWire.front() = 0xf7;
    const rlp::EncodedItems longItems(56, rlp::Bytes{0x01});
    rlp::Bytes longWire(58, 0x01);
    longWire[0] = 0xf8;
    longWire[1] = 56;
    if (!listRoundTrip(shortItems, shortWire) || !listRoundTrip(longItems, longWire)) {
        return 11;
    }

    if (!hasError(rlp::decodeList(rlp::Bytes{0x80}), rlp::Error::UnexpectedBytes) ||
        !hasError(rlp::decodeList(rlp::Bytes{0xc2, 0x82, 0x01}), rlp::Error::Truncated) ||
        !hasError(rlp::decodeList(rlp::Bytes{0xc2, 0x81, 0x01}), rlp::Error::NonCanonical) ||
        !hasError(rlp::decodeList(rlp::Bytes{0xf8, 0x01, 0xc0}), rlp::Error::NonCanonical) ||
        !hasError(rlp::decodeList(rlp::Bytes{0xf9, 0x00, 0x38}), rlp::Error::NonCanonical) ||
        !hasError(rlp::decodeList(rlp::Bytes{0xc0, 0xc0}), rlp::Error::TrailingData) ||
        !hasError(rlp::encodeList(rlp::EncodedItems{{0x80, 0x80}}), rlp::Error::TrailingData) ||
        !hasError(rlp::encodeList(rlp::EncodedItems{{}}), rlp::Error::Truncated)) {
        return 12;
    }

    rlp::Bytes nested{0xc0};
    for (std::size_t level{1}; level < rlp::maximumNestingDepth; ++level) {
        const auto next = rlp::encodeList(rlp::EncodedItems{nested});
        if (!next) {
            return 13;
        }
        nested = *next;
    }
    if (!rlp::decodeList(nested) ||
        !hasError(rlp::encodeList(rlp::EncodedItems{nested}), rlp::Error::DepthLimit)) {
        return 14;
    }
    nested.insert(nested.begin(), static_cast<std::uint8_t>(0xc0u + nested.size()));
    if (!hasError(rlp::decodeList(nested), rlp::Error::DepthLimit)) {
        return 15;
    }

    const rlp::EncodedItems maximumItems(rlp::maximumItemCount - 1, rlp::Bytes{0x01});
    const auto maximumWire = rlp::encodeList(maximumItems);
    if (!maximumWire) {
        return 16;
    }
    const auto decoded = rlp::decodeList(*maximumWire);
    if (!decoded || *decoded != maximumItems) {
        return 17;
    }

    const rlp::EncodedItems oversizedItems(rlp::maximumItemCount, rlp::Bytes{0x01});
    rlp::Bytes oversizedWire{0xfa, 0x01, 0x00, 0x00};
    oversizedWire.resize(4 + rlp::maximumItemCount, 0x01);
    if (!hasError(rlp::encodeList(oversizedItems), rlp::Error::ItemLimit) ||
        !hasError(rlp::decodeList(oversizedWire), rlp::Error::ItemLimit)) {
        return 18;
    }
    return 0;
}

int testUnsigned()
{
    const auto zero = rlp::encodeUnsigned(rlp::Bytes{0, 0});
    const auto positive = rlp::encodeUnsigned(rlp::Bytes{0, 0x80});
    const auto decodedZero = rlp::decodeUnsigned(rlp::Bytes{0x80});
    const auto decodedPositive = rlp::decodeUnsigned(rlp::Bytes{0x81, 0x80});
    if (!zero || *zero != rlp::Bytes{0x80} || !positive || *positive != rlp::Bytes{0x81, 0x80} ||
        !decodedZero || !decodedZero->empty() || !decodedPositive ||
        *decodedPositive != rlp::Bytes{0x80}) {
        return 20;
    }

    const rlp::Bytes maximum(32, 0xff);
    const auto encoded = rlp::encodeUnsigned(maximum);
    if (!encoded || encoded->size() != 33 || encoded->front() != 0xa0) {
        return 21;
    }
    const auto decoded = rlp::decodeUnsigned(*encoded);
    const auto oversized = rlp::encodeBytes(rlp::Bytes(33, 0xff));
    if (!decoded || *decoded != maximum || !oversized) {
        return 22;
    }
    if (!hasError(rlp::decodeUnsigned(rlp::Bytes{0x00}), rlp::Error::NonCanonical) ||
        !hasError(rlp::decodeUnsigned(rlp::Bytes{0x82, 0x00, 0x01}), rlp::Error::NonCanonical) ||
        !hasError(rlp::decodeUnsigned(*oversized), rlp::Error::SizeLimit) ||
        !hasError(rlp::encodeUnsigned(rlp::Bytes(33, 0)), rlp::Error::SizeLimit)) {
        return 23;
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
    if (test == "bytes") {
        return testBytes();
    }
    if (test == "lists") {
        return testLists();
    }
    if (test == "unsigned") {
        return testUnsigned();
    }
    return 1;
}
