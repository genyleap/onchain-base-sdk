#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <string>
#include <string_view>

import onchain.core;
import onchain.crypto;

namespace {

namespace crypto = onchain::crypto;

using onchain::core::Hash256;

using onchain::core::Address;

template <typename T>
bool hasError(const std::expected<T, crypto::Error>& result, crypto::Error error)
{
    return !result && result.error() == error;
}

// clang-format off: preserve byte-table rows.
constexpr std::array<std::uint8_t, 32> order {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFE,
    0xBA, 0xAE, 0xDC, 0xE6, 0xAF, 0x48, 0xA0, 0x3B,
    0xBF, 0xD2, 0x5E, 0x8C, 0xD0, 0x36, 0x41, 0x41,
};
// clang-format on

// clang-format off: preserve byte-table rows.
constexpr std::array<std::uint8_t, 32> halfOrder {
    0x7F, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0x5D, 0x57, 0x6E, 0x73, 0x57, 0xA4, 0x50, 0x1D,
    0xDF, 0xE9, 0x2F, 0x46, 0x68, 0x1B, 0x20, 0xA0,
};
// clang-format on

// clang-format off: preserve byte-table rows.
constexpr crypto::PublicKey::Bytes generator {
    0x04, 0x79, 0xBE, 0x66, 0x7E, 0xF9, 0xDC, 0xBB,
    0xAC, 0x55, 0xA0, 0x62, 0x95, 0xCE, 0x87, 0x0B,
    0x07, 0x02, 0x9B, 0xFC, 0xDB, 0x2D, 0xCE, 0x28,
    0xD9, 0x59, 0xF2, 0x81, 0x5B, 0x16, 0xF8, 0x17,
    0x98, 0x48, 0x3A, 0xDA, 0x77, 0x26, 0xA3, 0xC4,
    0x65, 0x5D, 0xA4, 0xFB, 0xFC, 0x0E, 0x11, 0x08,
    0xA8, 0xFD, 0x17, 0xB4, 0x48, 0xA6, 0x85, 0x54,
    0x19, 0x9C, 0x47, 0xD0, 0x8F, 0xFB, 0x10, 0xD4,
    0xB8,
};
// clang-format on

crypto::Signature::Bytes minimumSignature()
{
    crypto::Signature::Bytes bytes{};
    bytes[31] = 1;
    bytes[63] = 1;
    return bytes;
}

int testSignature()
{
    const auto minimum = minimumSignature();
    const auto even = crypto::Signature::fromCompact(minimum, 0);
    const auto odd = crypto::Signature::fromCompact(minimum, 1);
    if (!even || !odd || even->bytes() != minimum || even->parity() != 0 || odd->parity() != 1 ||
        *even == *odd) {
        return 1;
    }
    if (!hasError(crypto::Signature::fromCompact(std::span{minimum}.first(63), 0), crypto::Error::InvalidLength) ||
        !hasError(crypto::Signature::fromCompact(minimum, 27), crypto::Error::InvalidParity)) {
        return 2;
    }
    auto invalid = minimum;
    invalid[31] = 0;
    if (!hasError(crypto::Signature::fromCompact(invalid, 0), crypto::Error::InvalidScalar)) {
        return 3;
    }
    invalid = minimum;
    invalid[63] = 0;
    if (!hasError(crypto::Signature::fromCompact(invalid, 0), crypto::Error::InvalidScalar)) {
        return 4;
    }
    invalid = minimum;
    std::ranges::copy(order, invalid.begin());
    if (!hasError(crypto::Signature::fromCompact(invalid, 0), crypto::Error::InvalidScalar)) {
        return 5;
    }
    --invalid[31];
    if (!crypto::Signature::fromCompact(invalid, 0)) {
        return 6;
    }
    std::ranges::copy(halfOrder, invalid.begin() + 32);
    if (!crypto::Signature::fromCompact(invalid, 0)) {
        return 7;
    }
    ++invalid[63];
    if (!hasError(crypto::Signature::fromCompact(invalid, 0), crypto::Error::HighS)) {
        return 8;
    }
    std::ranges::copy(order, invalid.begin() + 32);
    return hasError(crypto::Signature::fromCompact(invalid, 0), crypto::Error::InvalidScalar) ? 0 : 9;
}

int testPublicKey()
{
    const auto key = crypto::PublicKey::fromUncompressed(generator);
    auto wrongPrefix = generator;
    wrongPrefix.front() = 0x02;
    return key && key->bytes() == generator && hasError(crypto::PublicKey::fromUncompressed(wrongPrefix), crypto::Error::InvalidPublicKey) &&
                   hasError(crypto::PublicKey::fromUncompressed(std::span{generator}.first(33)), crypto::Error::InvalidLength)
               ? 0
               : 10;
}

/** @brief Test-only scripted provider, not a cryptographic implementation. */
class VectorKeccak final : public crypto::KeccakProvider {
public:
    [[nodiscard]] std::expected<Hash256, crypto::Error> digest(std::span<const std::byte> bytes) const override
    {
        constexpr std::string_view signature{"transfer(address,uint256)"};
        if (std::ranges::equal(bytes, std::as_bytes(std::span{signature}))) {
            return Hash256{Hash256::Bytes{0xa9, 0x05, 0x9c, 0xbb}};
        }
        if (std::ranges::equal(bytes, std::as_bytes(std::span{generator}.subspan(1)))) {
            // clang-format off: preserve byte-table rows.
            return Hash256{Hash256::Bytes{
                0xC0, 0xA6, 0xC4, 0x24, 0xAC, 0x71, 0x57, 0xAE,
                0x40, 0x83, 0x98, 0xDF, 0x7E, 0x5F, 0x45, 0x52,
                0x09, 0x1A, 0x69, 0x12, 0x5D, 0x5D, 0xFC, 0xB7,
                0xB8, 0xC2, 0x65, 0x90, 0x29, 0x39, 0x5B, 0xDF,
            }};
            // clang-format on
        }
        return std::unexpected{crypto::Error::ProviderFailure};
    }
};

class VectorRecovery final : public crypto::RecoveryProvider {
public:
    [[nodiscard]] std::expected<crypto::PublicKey, crypto::Error> recover(const Hash256& digest, const crypto::Signature& signature) const override
    {
        if (digest != Hash256{Hash256::Bytes{}} || signature.bytes() != minimumSignature() ||
            signature.parity() != 0) {
            return std::unexpected{crypto::Error::InvalidSignature};
        }
        return crypto::PublicKey::fromUncompressed(generator);
    }
};

class UnavailableKeccak final : public crypto::KeccakProvider {
public:
    [[nodiscard]] std::expected<Hash256, crypto::Error> digest(std::span<const std::byte>) const override
    {
        return std::unexpected{crypto::Error::ProviderUnavailable};
    }
};

int testProviders()
{
    const VectorKeccak keccak{};
    const VectorRecovery recovery{};
    const UnavailableKeccak unavailable{};
    const auto selector = crypto::deriveFunctionSelector(keccak, "transfer(address,uint256)");
    if (!selector || *selector != crypto::Selector{0xa9, 0x05, 0x9c, 0xbb}) {
        return 20;
    }
    if (!hasError(crypto::deriveFunctionSelector(keccak, ""), crypto::Error::InvalidInput) ||
        !hasError(crypto::deriveFunctionSelector(keccak, "transfer(address, uint256)"), crypto::Error::InvalidInput) ||
        !hasError(crypto::deriveFunctionSelector(keccak, "f(\xc3\xa9)"), crypto::Error::InvalidInput) ||
        !hasError(crypto::deriveFunctionSelector(keccak, std::string(crypto::maximumSignatureTextSize + 1, 'a')), crypto::Error::SizeLimit) ||
        !hasError(crypto::deriveFunctionSelector(unavailable, "transfer(address,uint256)"), crypto::Error::ProviderUnavailable)) {
        return 21;
    }
    const auto even = crypto::Signature::fromCompact(minimumSignature(), 0);
    const auto odd = crypto::Signature::fromCompact(minimumSignature(), 1);
    const auto key = crypto::PublicKey::fromUncompressed(generator);
    auto otherBytes = generator;
    otherBytes.back() ^= 1;
    const auto other = crypto::PublicKey::fromUncompressed(otherBytes);
    if (!even || !odd || !key || !other) {
        return 22;
    }
    const Hash256 digest{Hash256::Bytes{}};
    const auto verified = crypto::verifyRecoveredKey(recovery, digest, *even, *key);
    const auto mismatch = crypto::verifyRecoveredKey(recovery, digest, *even, *other);
    const auto address = crypto::recoverAddress(recovery, keccak, digest, *even);
    const auto expected = Address::fromHex("0x7e5f4552091a69125d5dfcb7b8c2659029395bdf");
    if (!verified || !*verified || !mismatch || *mismatch || !address || !expected || *address != *expected) {
        return 23;
    }
    if (!hasError(crypto::verifyRecoveredKey(recovery, digest, *odd, *key), crypto::Error::InvalidSignature) ||
        !hasError(crypto::recoverAddress(recovery, unavailable, digest, *even), crypto::Error::ProviderUnavailable)) {
        return 24;
    }
    return 0;
}

}

int main(int argc, char** argv)
{
    if (argc != 2) {
        return 1;
    }
    const std::string_view test{argv[1]};
    if (test == "signature") {
        return testSignature();
    }
    if (test == "publickey") {
        return testPublicKey();
    }
    if (test == "providers") {
        return testProviders();
    }
    return 1;
}
