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

constexpr std::array<std::uint8_t, 32> order{
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xfe,
    0xba, 0xae, 0xdc, 0xe6, 0xaf, 0x48, 0xa0, 0x3b, 0xbf, 0xd2, 0x5e, 0x8c, 0xd0, 0x36, 0x41, 0x41};

constexpr std::array<std::uint8_t, 32> halfOrder{
    0x7f, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0x5d, 0x57, 0x6e, 0x73, 0x57, 0xa4, 0x50, 0x1d, 0xdf, 0xe9, 0x2f, 0x46, 0x68, 0x1b, 0x20, 0xa0};

constexpr crypto::PublicKey::Bytes generator{
    0x04, 0x79, 0xbe, 0x66, 0x7e, 0xf9, 0xdc, 0xbb, 0xac, 0x55, 0xa0, 0x62, 0x95,
    0xce, 0x87, 0x0b, 0x07, 0x02, 0x9b, 0xfc, 0xdb, 0x2d, 0xce, 0x28, 0xd9, 0x59,
    0xf2, 0x81, 0x5b, 0x16, 0xf8, 0x17, 0x98, 0x48, 0x3a, 0xda, 0x77, 0x26, 0xa3,
    0xc4, 0x65, 0x5d, 0xa4, 0xfb, 0xfc, 0x0e, 0x11, 0x08, 0xa8, 0xfd, 0x17, 0xb4,
    0x48, 0xa6, 0x85, 0x54, 0x19, 0x9c, 0x47, 0xd0, 0x8f, 0xfb, 0x10, 0xd4, 0xb8};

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
    if (!hasError(
            crypto::Signature::fromCompact(std::span{minimum}.first(63), 0),
            crypto::Error::InvalidLength) ||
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
    return hasError(crypto::Signature::fromCompact(invalid, 0), crypto::Error::InvalidScalar) ? 0
                                                                                              : 9;
}

int testPublicKey()
{
    const auto key = crypto::PublicKey::fromUncompressed(generator);
    auto wrongPrefix = generator;
    wrongPrefix.front() = 0x02;
    return key && key->bytes() == generator &&
                   hasError(
                       crypto::PublicKey::fromUncompressed(wrongPrefix),
                       crypto::Error::InvalidPublicKey) &&
                   hasError(
                       crypto::PublicKey::fromUncompressed(std::span{generator}.first(33)),
                       crypto::Error::InvalidLength)
               ? 0
               : 10;
}

/** @brief Test-only scripted provider, not a cryptographic implementation. */
class VectorKeccak final : public crypto::KeccakProvider {
public:
    [[nodiscard]] auto digest(std::span<const std::byte> bytes) const
        -> std::expected<Hash256, crypto::Error> override
    {
        constexpr std::string_view signature{"transfer(address,uint256)"};
        if (std::ranges::equal(bytes, std::as_bytes(std::span{signature}))) {
            return Hash256{Hash256::Bytes{0xa9, 0x05, 0x9c, 0xbb}};
        }
        if (std::ranges::equal(bytes, std::as_bytes(std::span{generator}.subspan(1)))) {
            return Hash256{Hash256::Bytes{0xc0, 0xa6, 0xc4, 0x24, 0xac, 0x71, 0x57, 0xae,
                                          0x40, 0x83, 0x98, 0xdf, 0x7e, 0x5f, 0x45, 0x52,
                                          0x09, 0x1a, 0x69, 0x12, 0x5d, 0x5d, 0xfc, 0xb7,
                                          0xb8, 0xc2, 0x65, 0x90, 0x29, 0x39, 0x5b, 0xdf}};
        }
        return std::unexpected{crypto::Error::ProviderFailure};
    }
};

class VectorRecovery final : public crypto::RecoveryProvider {
public:
    [[nodiscard]] auto recover(const Hash256& digest, const crypto::Signature& signature) const
        -> std::expected<crypto::PublicKey, crypto::Error> override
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
    [[nodiscard]] auto digest(std::span<const std::byte>) const
        -> std::expected<Hash256, crypto::Error> override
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
        !hasError(
            crypto::deriveFunctionSelector(keccak, "transfer(address, uint256)"),
            crypto::Error::InvalidInput) ||
        !hasError(
            crypto::deriveFunctionSelector(keccak, "f(\xc3\xa9)"), crypto::Error::InvalidInput) ||
        !hasError(
            crypto::deriveFunctionSelector(
                keccak, std::string(crypto::maximumSignatureTextSize + 1, 'a')),
            crypto::Error::SizeLimit) ||
        !hasError(
            crypto::deriveFunctionSelector(unavailable, "transfer(address,uint256)"),
            crypto::Error::ProviderUnavailable)) {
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
    if (!verified || !*verified || !mismatch || *mismatch || !address || !expected ||
        *address != *expected) {
        return 23;
    }
    if (!hasError(
            crypto::verifyRecoveredKey(recovery, digest, *odd, *key),
            crypto::Error::InvalidSignature) ||
        !hasError(
            crypto::recoverAddress(recovery, unavailable, digest, *even),
            crypto::Error::ProviderUnavailable)) {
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
