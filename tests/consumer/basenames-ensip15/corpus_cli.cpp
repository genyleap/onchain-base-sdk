#include <cstddef>
#include <cstdint>
#include <expected>
#include <iostream>
#include <string>
#include <string_view>
#include <type_traits>

#include <z_ens_normalize.h>

import onchain.crypto;
import onchain.identity.basenames;
import onchain.identity.basenames.ensip15.candidate;

namespace {

constexpr std::string_view digits{"0123456789abcdef"};

constexpr std::size_t maximumRawCorpusBytes{128 * 1024};

auto decode(std::string_view hex, std::size_t maximumBytes)
    -> std::expected<std::string, onchain::crypto::Error>
{
    using onchain::crypto::Error;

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

void writeHex(std::string_view bytes)
{
    for (const auto value : bytes) {
        const auto byte = static_cast<unsigned char>(value);
        std::cout << digits[byte >> 4u] << digits[byte & 15u];
    }
    std::cout << '\n';
}

/** @brief Own the raw ABI result independently of the bounded SDK adapter. */
class RawResult final {
public:
    explicit RawResult(ZensResult result) noexcept : value{result}
    {
    }

    ~RawResult()
    {
        zens_free(value);
    }

    RawResult(const RawResult&) = delete;
    auto operator=(const RawResult&) -> RawResult& = delete;

    const ZensResult value;
};

void writeRawResult(const std::string& input)
{
    static_assert(std::is_same_v<std::uint8_t, unsigned char>);
    // Empty input deliberately exercises the ABI's documented strlen convention.
    const RawResult owned{
        zens_normalize(reinterpret_cast<const std::uint8_t*>(input.c_str()), input.size())};
    const auto& result = owned.value;
    if (result.error_code != ZENS_SUCCESS) {
        const bool semantic = result.error_code <= ZENS_ERROR_INVALID_UTF8 &&
                              result.error_code >= ZENS_ERROR_NSM_EXCESSIVE;
        std::cout << (semantic && !result.data && result.len == 0 ? "invalid\n" : "provider\n");
        return;
    }
    if (result.len > maximumRawCorpusBytes || (!result.data && result.len != 0)) {
        std::cout << "provider\n";
        return;
    }
    std::cout << "ok:";
    if (result.len == 0) {
        std::cout << '\n';
    } else {
        writeHex({reinterpret_cast<const char*>(result.data), result.len});
    }
}

}

int main(int argc, char** argv)
{
    using onchain::crypto::Error;
    const bool raw = argc == 2 && std::string_view{argv[1]} == "--raw";
    if (argc != 1 && !raw) {
        return 3;
    }

    const onchain::identity::basenames::ZigEnsNormalizer normalizer;
    for (std::string line; std::getline(std::cin, line);) {
        const auto input = decode(
            line, raw ? maximumRawCorpusBytes : onchain::identity::basenames::maximumNameSize);
        if (!input) {
            return 1;
        }
        if (raw) {
            writeRawResult(*input);
            continue;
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
