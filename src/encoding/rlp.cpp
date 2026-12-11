module;

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <vector>

module onchain.encoding.rlp;

namespace onchain::encoding::rlp {

auto encodeBytes(std::span<const std::uint8_t> bytes) -> std::expected<Bytes, Error>
{
    if (bytes.size() > maximumPayloadSize) {
        return std::unexpected{Error::SizeLimit};
    }
    if (bytes.size() == 1 && bytes.front() < 0x80u) {
        return Bytes{bytes.front()};
    }

    Bytes result{};
    result.reserve(bytes.size() + 4);
    if (bytes.size() <= 55) {
        result.push_back(static_cast<std::uint8_t>(0x80u + bytes.size()));
    } else {
        std::array<std::uint8_t, sizeof(std::size_t)> lengthBytes{};
        auto length = bytes.size();
        auto offset = lengthBytes.size();
        while (length != 0) {
            --offset;
            lengthBytes[offset] = static_cast<std::uint8_t>(length & 0xffu);
            length >>= 8;
        }
        result.push_back(static_cast<std::uint8_t>(0xb7u + lengthBytes.size() - offset));
        const auto prefix = std::span{lengthBytes}.subspan(offset);
        result.insert(result.end(), prefix.begin(), prefix.end());
    }
    result.insert(result.end(), bytes.begin(), bytes.end());
    return result;
}

auto decodeBytes(std::span<const std::uint8_t> encoded) -> std::expected<Bytes, Error>
{
    if (encoded.empty()) {
        return std::unexpected{Error::Truncated};
    }
    if (encoded.size() > maximumPayloadSize + 4) {
        return std::unexpected{Error::SizeLimit};
    }
    const auto prefix = encoded.front();
    if (prefix < 0x80u) {
        if (encoded.size() != 1) {
            return std::unexpected{Error::TrailingData};
        }
        return Bytes{prefix};
    }
    if (prefix >= 0xc0u) {
        return std::unexpected{Error::UnexpectedList};
    }

    std::size_t headerSize{1};
    std::size_t length{0};
    if (prefix <= 0xb7u) {
        length = static_cast<std::size_t>(prefix - 0x80u);
    } else {
        const auto width = static_cast<std::size_t>(prefix - 0xb7u);
        if (encoded.size() - 1 < width) {
            return std::unexpected{Error::Truncated};
        }
        if (encoded[1] == 0) {
            return std::unexpected{Error::NonCanonical};
        }
        for (const auto digit : encoded.subspan(1, width)) {
            if (length > (maximumPayloadSize - digit) / 256u) {
                return std::unexpected{Error::SizeLimit};
            }
            length = length * 256u + digit;
        }
        if (length <= 55) {
            return std::unexpected{Error::NonCanonical};
        }
        headerSize += width;
    }

    const auto payload = encoded.subspan(headerSize);
    if (payload.size() < length) {
        return std::unexpected{Error::Truncated};
    }
    if (payload.size() > length) {
        return std::unexpected{Error::TrailingData};
    }
    if (length == 1 && payload.front() < 0x80u) {
        return std::unexpected{Error::NonCanonical};
    }
    return Bytes(payload.begin(), payload.end());
}

}
