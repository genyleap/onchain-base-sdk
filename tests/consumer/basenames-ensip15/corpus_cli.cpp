#include <expected>
#include <iostream>
#include <string>
#include <string_view>

import onchain.crypto;
import onchain.identity.basenames;
import onchain.identity.basenames.ensip15.candidate;

namespace {

constexpr std::string_view digits{"0123456789abcdef"};

auto decode(std::string_view hex) -> std::expected<std::string, onchain::crypto::Error>
{
    using onchain::crypto::Error;

    if (hex.size() > 2 * onchain::identity::basenames::maximumNameSize || hex.size() % 2 != 0) {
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

void writeHex(std::string_view bytes)
{
    for (const auto value : bytes) {
        const auto byte = static_cast<unsigned char>(value);
        std::cout << digits[byte >> 4u] << digits[byte & 15u];
    }
    std::cout << '\n';
}

}

int main()
{
    using onchain::crypto::Error;

    const onchain::identity::basenames::ZigEnsNormalizer normalizer;
    for (std::string line; std::getline(std::cin, line);) {
        const auto input = decode(line);
        if (!input) {
            return 1;
        }
        const auto result = normalizer.normalize(*input);
        if (result) {
            std::cout << "ok:";
            writeHex(*result);
        } else {
            switch (result.error()) {
            case Error::InvalidInput:
                std::cout << "invalid\n";
                break;
            case Error::SizeLimit:
                std::cout << "size\n";
                break;
            default:
                std::cout << "provider\n";
                break;
            }
        }
    }
    return std::cin.eof() && std::cout ? 0 : 2;
}
