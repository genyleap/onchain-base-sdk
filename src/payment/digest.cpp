module;

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <string>
#include <string_view>

module onchain.payment.x402.digest;

import onchain.core;
import onchain.crypto;
import onchain.payment.x402;
import onchain.payment.x402.authorization;

namespace onchain::payment::x402::digest {

namespace {

using Word = core::UInt256::Bytes;

constexpr std::string_view domainType{
    "EIP712Domain(string name,string version,uint256 chainId,address verifyingContract)"};

constexpr std::string_view authorizationType{
    "TransferWithAuthorization(address from,address to,uint256 value,"
    "uint256 validAfter,uint256 validBefore,bytes32 nonce)"};

auto word(const core::Address& address) noexcept -> Word
{
    Word result{};
    const auto bytes = address.bytes();
    std::ranges::copy(bytes, result.begin() + 12);
    return result;
}

auto word(std::uint64_t value) noexcept -> Word
{
    Word result{};
    for (std::size_t index{}; index < sizeof(value); ++index) {
        result[result.size() - 1 - index] = static_cast<std::uint8_t>(value & 0xff);
        value >>= 8;
    }
    return result;
}

auto hashText(const crypto::KeccakProvider& provider,
    std::string_view value) -> std::expected<core::Hash256, crypto::Error>
{
    return provider.digest(std::as_bytes(std::span{value.data(), value.size()}));
}

template <std::size_t Count>
auto hashWords(const crypto::KeccakProvider& provider,
    const std::array<Word, Count>& words) -> std::expected<core::Hash256, crypto::Error>
{
    std::array<std::uint8_t, Count * 32> bytes{};
    auto output = bytes.begin();
    for (const auto& item : words) {
        output = std::ranges::copy(item, output).out;
    }
    return provider.digest(std::as_bytes(std::span{bytes}));
}

}

auto derive(const authorization::PreparedAuthorization& prepared,
    const crypto::KeccakProvider& provider) -> std::expected<AuthorizationDigest, crypto::Error>
{
    // Snapshot all values before invoking the external provider.
    const auto requirement = prepared.requirement();
    const auto fields = prepared.fields();
    const auto domainHash = hashText(provider, domainType);
    if (!domainHash) {
        return std::unexpected{domainHash.error()};
    }
    const auto nameHash = hashText(provider, requirement.domainName);
    if (!nameHash) {
        return std::unexpected{nameHash.error()};
    }
    const auto versionHash = hashText(provider, requirement.domainVersion);
    if (!versionHash) {
        return std::unexpected{versionHash.error()};
    }
    const auto domain =
        hashWords(provider, std::array{domainHash->bytes(), nameHash->bytes(), versionHash->bytes(),
                                requirement.chainId.bytes(), word(requirement.asset)});
    if (!domain) {
        return std::unexpected{domain.error()};
    }
    const auto typeHash = hashText(provider, authorizationType);
    if (!typeHash) {
        return std::unexpected{typeHash.error()};
    }
    const auto structure =
        hashWords(provider, std::array{typeHash->bytes(), word(fields.payer), word(requirement.recipient),
                                requirement.amount.bytes(), word(fields.validAfter), word(fields.validBefore),
                                fields.nonce.bytes()});
    if (!structure) {
        return std::unexpected{structure.error()};
    }
    std::array<std::uint8_t, 66> preimage{0x19, 0x01};
    const auto domainBytes = domain->bytes();
    const auto structureBytes = structure->bytes();
    auto output = std::ranges::copy(domainBytes, preimage.begin() + 2).out;
    std::ranges::copy(structureBytes, output);
    const auto result = provider.digest(std::as_bytes(std::span{preimage}));
    if (!result) {
        return std::unexpected{result.error()};
    }
    return AuthorizationDigest{.domainSeparator = *domain, .structHash = *structure, .value = *result};
}

}
