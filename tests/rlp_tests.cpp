#include <cstdint>
#include <expected>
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

}

int main()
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
