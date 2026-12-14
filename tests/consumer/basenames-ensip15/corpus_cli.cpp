#include <cstddef>
#include <expected>
#include <iostream>
#include <print>
#include <string>
#include <string_view>

import onchain.crypto;
import onchain.identity.basenames;
import onchain.identity.basenames.ensip15;

namespace {

using onchain::crypto::Error;

constexpr std::string_view digits{"0123456789abcdef"};

constexpr std::size_t maximumRawBytes{128 * 1024};

auto decodeHex(std::string_view hex, std::size_t maximumBytes) -> std::expected<std::string, Error>
{
    if (hex.size() > 2 * maximumBytes || hex.size() % 2 != 0) {
        return std::unexpected{Error::InvalidInput};
    }
    std::string bytes;
    bytes.reserve(hex.size() / 2);
    for (std::size_t index{}; index < hex.size(); index += 2) {
        const auto high = digits.find(hex[index]);
        const auto low = digits.find(hex[index + 1]);
        if (high == std::string_view::npos || low == std::string_view::npos) {
            return std::unexpected{Error::InvalidInput};
        }
        bytes.push_back(static_cast<char>(high * 16 + low));
    }
    return bytes;
}

auto encodeHex(std::string_view bytes) -> std::string
{
    std::string result;
    result.reserve(bytes.size() * 2);
    for (const auto value : bytes) {
        const auto byte = static_cast<unsigned char>(value);
        result.push_back(digits[byte >> 4u]);
        result.push_back(digits[byte & 15u]);
    }
    return result;
}

}

int main(int argc, char** argv)
{
    namespace names = onchain::identity::basenames;
    const auto mode = argc == 2 ? std::string_view{argv[1]} : std::string_view{};
    if (argc > 2 || (!mode.empty() && mode != "--raw" && mode != "--nfc" && mode != "--nfd")) {
        return 3;
    }
    const names::ensip15::NativeEnsNormalizer normalizer;
    for (std::string line; std::getline(std::cin, line);) {
        const auto input = decodeHex(line, mode.empty() ? names::maximumNameSize : maximumRawBytes);
        if (!input) {
            return 1;
        }
        const auto result = mode == "--raw" ? names::ensip15::normalizeRawEns(*input)
                            : mode.empty()
                                ? normalizer.normalize(*input)
                                : names::ensip15::normalizeCanonical(*input, mode == "--nfc");
        if (result) {
            std::println("ok:{}", encodeHex(*result));
        } else if (result.error() == Error::InvalidInput) {
            std::println("invalid");
        } else if (result.error() == Error::SizeLimit) {
            std::println("size");
        } else {
            std::println("provider");
        }
    }
    return std::cin.eof() && std::cout ? 0 : 2;
}
