#include <array>
#include <cstddef>
#include <expected>
#include <string>
#include <string_view>
#include <utility>

import onchain.encoding.base64;

namespace {

namespace base64 = onchain::encoding::base64;

int vectors()
{
    constexpr std::array<std::pair<std::string_view, std::string_view>, 7> examples{{
        {"", ""}, {"f", "Zg=="}, {"fo", "Zm8="}, {"foo", "Zm9v"},
        {"foob", "Zm9vYg=="}, {"fooba", "Zm9vYmE="}, {"foobar", "Zm9vYmFy"}}};
    for (const auto& [plain, encoded] : examples) {
        const auto wire = base64::encode(plain);
        const auto decoded = base64::decode(encoded);
        if (!wire || *wire != encoded || !decoded || *decoded != plain) {
            return 1;
        }
    }
    std::string octets;
    for (unsigned value{}; value < 256; ++value) {
        octets.push_back(static_cast<char>(value));
    }
    const auto wire = base64::encode(octets);
    return wire && base64::decode(*wire) == octets ? 0 : 1;
}

bool rejects(std::string_view wire, base64::Error error)
{
    const auto result = base64::decode(wire);
    return !result && result.error() == error;
}

int malformed()
{
    using base64::Error;

    return rejects("Zg", Error::InvalidLength) &&
                   rejects("Zg=Z", Error::InvalidPadding) &&
                   rejects("=m9v", Error::InvalidPadding) &&
                   rejects("Zg==Zm8=", Error::InvalidPadding) &&
                   rejects("====", Error::InvalidPadding) &&
                   rejects("Zm_8", Error::InvalidAlphabet) &&
                   rejects("Zm-8", Error::InvalidAlphabet) &&
                   rejects("Zm 8", Error::InvalidAlphabet) &&
                   rejects("Zm\n8", Error::InvalidAlphabet) &&
                   rejects(std::string_view{"Zm\0v", 4}, Error::InvalidAlphabet) &&
                   rejects("Zh==", Error::NonCanonical) &&
                   rejects("Zm9=", Error::NonCanonical)
               ? 0
               : 1;
}

int limits()
{
    const std::string maximum(base64::maximumDecodedSize, '\xff');
    const auto encoded = base64::encode(maximum);
    if (!encoded || base64::decode(*encoded) != maximum) {
        return 1;
    }
    const auto tooLarge = base64::encode(maximum + 'x');
    const auto tooSmall = base64::decode("Zm9v", 2);
    const auto invalidLimit = base64::decode("", base64::maximumDecodedSize + 1);
    return !tooLarge && tooLarge.error() == base64::Error::SizeLimit &&
                   !tooSmall && tooSmall.error() == base64::Error::SizeLimit &&
                   !invalidLimit && invalidLimit.error() == base64::Error::SizeLimit &&
                   base64::decode("", 0) == "" && base64::decode("Zg==", 1) == "f"
               ? 0
               : 1;
}

}

int main(int argc, char** argv)
{
    if (argc != 2) {
        return 2;
    }
    const std::string_view name{argv[1]};
    if (name == "vectors") {
        return vectors();
    }
    if (name == "malformed") {
        return malformed();
    }
    if (name == "limits") {
        return limits();
    }
    return 2;
}
