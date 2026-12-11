module;

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <vector>

module onchain.encoding.rlp;

namespace onchain::encoding::rlp {

namespace {

struct Frame final {
    bool isList{};
    std::size_t headerSize{};
    std::size_t payloadSize{};

    [[nodiscard]] std::size_t totalSize() const noexcept
    {
        return headerSize + payloadSize;
    }
};

[[nodiscard]] auto readFrame(std::span<const std::uint8_t> encoded) -> std::expected<Frame, Error>
{
    if (encoded.empty()) {
        return std::unexpected{Error::Truncated};
    }

    const auto prefix = encoded.front();
    if (prefix < 0x80u) {
        return Frame{.isList = false, .headerSize = 0, .payloadSize = 1};
    }

    const bool isList = prefix >= 0xc0u;
    const unsigned shortBase = isList ? 0xc0u : 0x80u;
    const unsigned longBase = shortBase + 55u;

    Frame frame{.isList = isList, .headerSize = 1, .payloadSize = 0};
    if (prefix <= longBase) {
        frame.payloadSize = prefix - shortBase;
    } else {
        const auto width = static_cast<std::size_t>(prefix - longBase);
        if (encoded.size() - 1 < width) {
            return std::unexpected{Error::Truncated};
        }
        if (encoded[1] == 0) {
            return std::unexpected{Error::NonCanonical};
        }
        for (const auto digit : encoded.subspan(1, width)) {
            if (frame.payloadSize > (maximumPayloadSize - digit) / 256u) {
                return std::unexpected{Error::SizeLimit};
            }
            frame.payloadSize = frame.payloadSize * 256u + digit;
        }
        if (frame.payloadSize <= 55) {
            return std::unexpected{Error::NonCanonical};
        }
        frame.headerSize += width;
    }

    if (encoded.size() - frame.headerSize < frame.payloadSize) {
        return std::unexpected{Error::Truncated};
    }
    return frame;
}

void appendHeader(Bytes& result, std::size_t length, bool isList)
{
    const unsigned shortBase = isList ? 0xc0u : 0x80u;
    if (length <= 55) {
        result.push_back(static_cast<std::uint8_t>(shortBase + length));
        return;
    }

    std::array<std::uint8_t, sizeof(std::size_t)> lengthBytes{};
    auto offset = lengthBytes.size();
    while (length != 0) {
        --offset;
        lengthBytes[offset] = static_cast<std::uint8_t>(length & 0xffu);
        length >>= 8;
    }
    result.push_back(static_cast<std::uint8_t>(shortBase + 55u + lengthBytes.size() - offset));
    const auto prefix = std::span{lengthBytes}.subspan(offset);
    result.insert(result.end(), prefix.begin(), prefix.end());
}

[[nodiscard]] auto validateTree(
    std::span<const std::uint8_t> encoded,
    std::size_t depth,
    std::size_t& count) -> std::expected<std::size_t, Error>
{
    if (count >= maximumItemCount) {
        return std::unexpected{Error::ItemLimit};
    }
    ++count;

    const auto frame = readFrame(encoded);
    if (!frame) {
        return std::unexpected{frame.error()};
    }

    if (!frame->isList && frame->headerSize != 0 && frame->payloadSize == 1 &&
        encoded[frame->headerSize] < 0x80u) {
        return std::unexpected{Error::NonCanonical};
    }
    if (frame->isList) {
        if (depth >= maximumNestingDepth) {
            return std::unexpected{Error::DepthLimit};
        }
        auto remaining = encoded.subspan(frame->headerSize, frame->payloadSize);
        while (!remaining.empty()) {
            const auto size = validateTree(remaining, depth + 1, count);
            if (!size) {
                return std::unexpected{size.error()};
            }
            remaining = remaining.subspan(*size);
        }
    }
    return frame->totalSize();
}

[[nodiscard]] auto completeFrame(std::span<const std::uint8_t> encoded, bool isList)
    -> std::expected<Frame, Error>
{
    if (encoded.empty()) {
        return std::unexpected{Error::Truncated};
    }
    if (encoded.size() > maximumPayloadSize + 4) {
        return std::unexpected{Error::SizeLimit};
    }
    if ((encoded.front() >= 0xc0u) != isList) {
        return std::unexpected{isList ? Error::UnexpectedBytes : Error::UnexpectedList};
    }

    const auto frame = readFrame(encoded);
    if (!frame) {
        return std::unexpected{frame.error()};
    }
    if (frame->totalSize() != encoded.size()) {
        return std::unexpected{Error::TrailingData};
    }
    if (!isList && frame->headerSize != 0 && frame->payloadSize == 1 &&
        encoded[frame->headerSize] < 0x80u) {
        return std::unexpected{Error::NonCanonical};
    }
    return frame;
}

}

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
    appendHeader(result, bytes.size(), false);
    result.insert(result.end(), bytes.begin(), bytes.end());
    return result;
}

auto decodeBytes(std::span<const std::uint8_t> encoded) -> std::expected<Bytes, Error>
{
    const auto frame = completeFrame(encoded, false);
    if (!frame) {
        return std::unexpected{frame.error()};
    }
    const auto payload = encoded.subspan(frame->headerSize, frame->payloadSize);
    return Bytes(payload.begin(), payload.end());
}

auto encodeList(std::span<const Bytes> items) -> std::expected<Bytes, Error>
{
    if (items.size() >= maximumItemCount) {
        return std::unexpected{Error::ItemLimit};
    }

    std::size_t payloadSize{};
    std::size_t count{1};
    for (const auto& item : items) {
        if (item.size() > maximumPayloadSize - payloadSize) {
            return std::unexpected{Error::SizeLimit};
        }
        const auto size = validateTree(item, 1, count);
        if (!size) {
            return std::unexpected{size.error()};
        }
        if (*size != item.size()) {
            return std::unexpected{Error::TrailingData};
        }
        payloadSize += item.size();
    }

    Bytes result{};
    result.reserve(payloadSize + 4);
    appendHeader(result, payloadSize, true);
    for (const auto& item : items) {
        result.insert(result.end(), item.begin(), item.end());
    }
    return result;
}

auto decodeList(std::span<const std::uint8_t> encoded) -> std::expected<EncodedItems, Error>
{
    const auto frame = completeFrame(encoded, true);
    if (!frame) {
        return std::unexpected{frame.error()};
    }
    std::size_t count{};
    const auto validated = validateTree(encoded, 0, count);
    if (!validated) {
        return std::unexpected{validated.error()};
    }

    EncodedItems result{};
    auto remaining = encoded.subspan(frame->headerSize, frame->payloadSize);
    while (!remaining.empty()) {
        const auto child = readFrame(remaining);
        if (!child) {
            return std::unexpected{child.error()};
        }
        const auto item = remaining.first(child->totalSize());
        result.emplace_back(item.begin(), item.end());
        remaining = remaining.subspan(item.size());
    }
    return result;
}

auto encodeUnsigned(std::span<const std::uint8_t> bigEndian) -> std::expected<Bytes, Error>
{
    if (bigEndian.size() > 32) {
        return std::unexpected{Error::SizeLimit};
    }
    while (!bigEndian.empty() && bigEndian.front() == 0) {
        bigEndian = bigEndian.subspan(1);
    }
    return encodeBytes(bigEndian);
}

auto decodeUnsigned(std::span<const std::uint8_t> encoded) -> std::expected<Bytes, Error>
{
    const auto frame = completeFrame(encoded, false);
    if (!frame) {
        return std::unexpected{frame.error()};
    }
    if (frame->payloadSize > 32) {
        return std::unexpected{Error::SizeLimit};
    }
    const auto payload = encoded.subspan(frame->headerSize, frame->payloadSize);
    if (!payload.empty() && payload.front() == 0) {
        return std::unexpected{Error::NonCanonical};
    }
    return Bytes(payload.begin(), payload.end());
}

}
