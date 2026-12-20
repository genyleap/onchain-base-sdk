module;

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <string_view>

module onchain.crypto;

namespace onchain::crypto {

namespace {

using Scalar = std::array<std::uint8_t, 32>;

// clang-format off: preserve byte-table rows.
constexpr Scalar order {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFE,
    0xBA, 0xAE, 0xDC, 0xE6, 0xAF, 0x48, 0xA0, 0x3B,
    0xBF, 0xD2, 0x5E, 0x8C, 0xD0, 0x36, 0x41, 0x41,
};
// clang-format on

// clang-format off: preserve byte-table rows.
constexpr Scalar halfOrder {
    0x7F, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0x5D, 0x57, 0x6E, 0x73, 0x57, 0xA4, 0x50, 0x1D,
    0xDF, 0xE9, 0x2F, 0x46, 0x68, 0x1B, 0x20, 0xA0,
};
// clang-format on

[[nodiscard]] bool validScalar(std::span<const std::uint8_t, 32> scalar) noexcept
{
    return std::ranges::any_of(scalar, [](std::uint8_t byte) {
        return byte != 0;
    }) && std::ranges::lexicographical_compare(scalar, order);
}

}

std::expected<Signature, Error> Signature::fromCompact(std::span<const std::uint8_t> bytes, std::uint8_t parity) noexcept
{
    if (bytes.size() != Bytes{}.size()) {
        return std::unexpected{Error::InvalidLength};
    }
    if (parity > 1) {
        return std::unexpected{Error::InvalidParity};
    }
    const auto r = bytes.first<32>();
    const auto s = bytes.last<32>();
    if (!validScalar(r) || !validScalar(s)) {
        return std::unexpected{Error::InvalidScalar};
    }
    if (std::ranges::lexicographical_compare(halfOrder, s)) {
        return std::unexpected{Error::HighS};
    }

    Bytes compact{};
    std::ranges::copy(bytes, compact.begin());
    return Signature{compact, parity};
}

std::expected<PublicKey, Error> PublicKey::fromUncompressed(std::span<const std::uint8_t> bytes) noexcept
{
    if (bytes.size() != Bytes{}.size()) {
        return std::unexpected{Error::InvalidLength};
    }
    if (bytes.front() != 0x04u) {
        return std::unexpected{Error::InvalidPublicKey};
    }

    Bytes key{};
    std::ranges::copy(bytes, key.begin());
    return PublicKey{key};
}

std::expected<Selector, Error> deriveFunctionSelector(const KeccakProvider& provider, std::string_view canonicalSignature)
{
    if (canonicalSignature.empty()) {
        return std::unexpected{Error::InvalidInput};
    }
    if (canonicalSignature.size() > maximumSignatureTextSize) {
        return std::unexpected{Error::SizeLimit};
    }
    if (!std::ranges::all_of(canonicalSignature, [](char character) {
            return character >= 0x21 && character <= 0x7e;
        })) {
        return std::unexpected{Error::InvalidInput};
    }

    const auto digest = provider.digest(std::as_bytes(std::span{canonicalSignature}));
    if (!digest) {
        return std::unexpected{digest.error()};
    }

    Selector selector{};
    const auto bytes = digest->bytes();
    std::ranges::copy(std::span{bytes}.first<4>(), selector.begin());
    return selector;
}

std::expected<bool, Error> verifyRecoveredKey(const RecoveryProvider& provider, const core::Hash256& digest,
    const Signature& signature, const PublicKey& expectedKey)
{
    const auto recovered = provider.recover(digest, signature);
    if (!recovered) {
        return std::unexpected{recovered.error()};
    }
    return *recovered == expectedKey;
}

std::expected<core::Address, Error> recoverAddress(const RecoveryProvider& recovery,
    const KeccakProvider& keccak, const core::Hash256& digest, const Signature& signature)
{
    const auto key = recovery.recover(digest, signature);
    if (!key) {
        return std::unexpected{key.error()};
    }
    const auto publicBytes = key->bytes();
    const auto hash = keccak.digest(std::as_bytes(std::span{publicBytes}.subspan(1)));
    if (!hash) {
        return std::unexpected{hash.error()};
    }

    core::Address::Bytes address{};
    const auto hashBytes = hash->bytes();
    std::ranges::copy(std::span{hashBytes}.last<20>(), address.begin());
    return core::Address{address};
}

}
