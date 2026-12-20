#include <array>
#include <cstddef>
#include <string_view>

#include <openssl/crypto.h>
#include <openssl/evp.h>

namespace {

using Digest = std::array<unsigned char, 32>;

bool matches(std::string_view input, const Digest& expected)
{
    Digest digest{};
    std::size_t size{};
    return EVP_Q_digest(nullptr, "KECCAK-256", nullptr, input.data(), input.size(), digest.data(), &size) ==
               1 &&
           size == digest.size() && digest == expected;
}

}

int main()
{
    static_assert(OPENSSL_VERSION_NUMBER >= 0x30500000L);
    if (OpenSSL_version_num() < 0x30500000L) {
        return 2;
    }
    // clang-format off: preserve byte-table rows.
    constexpr Digest empty {
        0xC5, 0xD2, 0x46, 0x01, 0x86, 0xF7, 0x23, 0x3C,
        0x92, 0x7E, 0x7D, 0xB2, 0xDC, 0xC7, 0x03, 0xC0,
        0xE5, 0x00, 0xB6, 0x53, 0xCA, 0x82, 0x27, 0x3B,
        0x7B, 0xFA, 0xD8, 0x04, 0x5D, 0x85, 0xA4, 0x70,
    };
    // clang-format on
    // clang-format off: preserve byte-table rows.
    constexpr Digest abc {
        0x4E, 0x03, 0x65, 0x7A, 0xEA, 0x45, 0xA9, 0x4F,
        0xC7, 0xD4, 0x7B, 0xA8, 0x26, 0xC8, 0xD6, 0x67,
        0xC0, 0xD1, 0xE6, 0xE3, 0x3A, 0x64, 0xA0, 0x36,
        0xEC, 0x44, 0xF5, 0x8F, 0xA1, 0x2D, 0x6C, 0x45,
    };
    // clang-format on

    return matches("", empty) && matches("abc", abc) ? 0 : 1;
}
