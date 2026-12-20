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

constexpr Scalar order{0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xfe, 0xba, 0xae, 0xdc, 0xe6, 0xaf, 0x48, 0xa0, 0x3b, 0xbf, 0xd2, 0x5e, 0x8c, 0xd0, 0x36, 0x41,
    0x41};

constexpr Scalar halfOrder{0x7f, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0x5d, 0x57, 0x6e, 0x73, 0x57, 0xa4, 0x50, 0x1d, 0xdf, 0xe9, 0x2f, 0x46, 0x68, 0x1b, 0x20,
    0xa0};

[[nodiscard]] bool validScalar(std::span<const std::uint8_t, 32> scalar) noexcept
{
    return std::ranges::any_of(scalar, [](std::uint8_t byte) {
        return byte != 0;
    }) && std::ranges::lexicographical_compare(scalar, order);
}

}

std::expected<Signature, Error> Signature::fromCompact(
    std::span<const std::uint8_t> bytes, std::uint8_t parity) noexcept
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

std::expected<Selector, Error> deriveFunctionSelector(
    const KeccakProvider& provider, std::string_view canonicalSignature)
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
