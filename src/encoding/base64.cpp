module;

#include <cstddef>
#include <expected>
#include <string>
#include <string_view>

module onchain.encoding.base64;

namespace onchain::encoding::base64 {

namespace {

constexpr std::string_view alphabet{
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"};

constexpr unsigned invalidSymbol{64};

constexpr auto symbol(char ch) noexcept -> unsigned
{
    const auto index = alphabet.find(ch);
    return index == std::string_view::npos ? invalidSymbol : static_cast<unsigned>(index);
}

constexpr auto octet(char ch) noexcept -> unsigned
{
    return static_cast<unsigned char>(ch);
}

}

auto encode(std::string_view bytes) -> std::expected<std::string, Error>
{
    if (bytes.size() > maximumDecodedSize) {
        return std::unexpected{Error::SizeLimit};
    }
    std::string result;
    result.reserve(((bytes.size() + 2) / 3) * 4);
    for (std::size_t offset{}; offset < bytes.size(); offset += 3) {
        const auto remaining = bytes.size() - offset;
        const auto a = octet(bytes[offset]);
        const auto b = remaining > 1 ? octet(bytes[offset + 1]) : 0u;
        const auto c = remaining > 2 ? octet(bytes[offset + 2]) : 0u;
        result.push_back(alphabet[a >> 2]);
        result.push_back(alphabet[((a & 3u) << 4) | (b >> 4)]);
        result.push_back(remaining > 1 ? alphabet[((b & 15u) << 2) | (c >> 6)] : '=');
        result.push_back(remaining > 2 ? alphabet[c & 63u] : '=');
    }
    return result;
}

auto decode(std::string_view encoded, std::size_t decodedLimit)
    -> std::expected<std::string, Error>
{
    if (decodedLimit > maximumDecodedSize ||
        encoded.size() > ((decodedLimit + 2) / 3) * 4) {
        return std::unexpected{Error::SizeLimit};
    }
    if (encoded.size() % 4 != 0) {
        return std::unexpected{Error::InvalidLength};
    }
    if (encoded.empty()) {
        return std::string{};
    }
    const std::size_t padding = encoded.ends_with("==") ? 2 : encoded.ends_with('=') ? 1 : 0;
    const auto size = (encoded.size() / 4) * 3 - padding;
    if (size > decodedLimit) {
        return std::unexpected{Error::SizeLimit};
    }
    std::string result;
    result.reserve(size);
    for (std::size_t offset{}; offset < encoded.size(); offset += 4) {
        const bool last = encoded.size() - offset == 4;
        const bool padC = encoded[offset + 2] == '=';
        const bool padD = encoded[offset + 3] == '=';
        if (encoded[offset] == '=' || encoded[offset + 1] == '=' ||
            (!last && (padC || padD)) || (padC && !padD)) {
            return std::unexpected{Error::InvalidPadding};
        }
        const auto a = symbol(encoded[offset]);
        const auto b = symbol(encoded[offset + 1]);
        const auto c = padC ? 0u : symbol(encoded[offset + 2]);
        const auto d = padD ? 0u : symbol(encoded[offset + 3]);
        if (a == invalidSymbol || b == invalidSymbol ||
            c == invalidSymbol || d == invalidSymbol) {
            return std::unexpected{Error::InvalidAlphabet};
        }
        if ((padC && (b & 15u) != 0) || (!padC && padD && (c & 3u) != 0)) {
            return std::unexpected{Error::NonCanonical};
        }
        result.push_back(static_cast<char>((a << 2) | (b >> 4)));
        if (!padC) {
            result.push_back(static_cast<char>(((b & 15u) << 4) | (c >> 2)));
        }
        if (!padD) {
            result.push_back(static_cast<char>(((c & 3u) << 6) | d));
        }
    }
    return result;
}

}
