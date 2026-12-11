#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <span>
#include <string_view>

#include <ethash/keccak.h>

import onchain.core;
import onchain.crypto;
import onchain.crypto.keccak;

namespace {

struct Vector final {
    std::size_t size;
    std::string_view hash256;
    std::string_view hash512;
};

#include "vectors.inc"

bool matches(std::span<const std::uint8_t> bytes, std::string_view hex)
{
    constexpr std::string_view digits{"0123456789abcdef"};
    if (hex.size() != bytes.size() * 2) {
        return false;
    }

    for (std::size_t index{}; index < bytes.size(); ++index) {
        if (hex[index * 2] != digits[bytes[index] >> 4u] ||
            hex[index * 2 + 1] != digits[bytes[index] & 0x0fu]) {
            return false;
        }
    }
    return true;
}

template <std::size_t N, typename T>
std::array<std::uint8_t, N> representation(const T& hash)
{
    static_assert(sizeof(T) == N);
    std::array<std::uint8_t, N> bytes{};
    std::memcpy(bytes.data(), &hash, N);
    return bytes;
}

}

int main()
{
    using onchain::crypto::EthashKeccak;

    const EthashKeccak provider{};
    alignas(std::uint64_t) std::array<std::uint8_t, 174> buffer{};
    std::size_t checks{};
    for (std::size_t offset{}; offset < 8; ++offset) {
        std::memcpy(buffer.data() + offset, payload.data(), payload.size());
        for (const auto& vector : vectors) {
            const auto input = std::span{buffer}.subspan(offset, vector.size);
            const auto actual = provider.digest(std::as_bytes(input));
            if (!actual || !matches(actual->bytes(), vector.hash256) ||
                !matches(
                    representation<32>(ethash_keccak256(input.data(), input.size())),
                    vector.hash256) ||
                !matches(
                    representation<64>(ethash_keccak512(input.data(), input.size())),
                    vector.hash512)) {
                std::fprintf(
                    stderr, "Vector mismatch at length %zu offset %zu\n", vector.size, offset);
                return 1;
            }
            checks += 3;
        }
    }
    if (!matches(representation<32>(ethash_keccak256(nullptr, 0)), vectors.front().hash256) ||
        !matches(representation<64>(ethash_keccak512(nullptr, 0)), vectors.front().hash512)) {
        return 2;
    }
    checks += 2;
    std::array<std::uint8_t, 64> fixed{};
    fixed.front() = 42;
    if (representation<32>(ethash_keccak256_32(fixed.data())) !=
            representation<32>(ethash_keccak256(fixed.data(), 32)) ||
        representation<64>(ethash_keccak512_64(fixed.data())) !=
            representation<64>(ethash_keccak512(fixed.data(), 64))) {
        return 3;
    }
    checks += 2;
    std::printf(
        "PASS: %zu checks, %zu upstream vector pairs, eight alignment offsets\n",
        checks,
        vectors.size());
    return 0;
}
