module;

#include <cstddef>
#include <expected>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <variant>

module onchain.identity.siwe.verification;

import onchain.core;
import onchain.crypto;
import onchain.identity.siwe;

namespace onchain::identity::siwe::verification {

namespace {

auto checkChecksum(const siwe::Message& message, const crypto::KeccakProvider& keccak)
    -> std::expected<void, Failure>
{
    auto canonical = message.account.toHex();
    const auto lowercase = std::string_view{canonical}.substr(2);
    const auto hash = keccak.digest(std::as_bytes(std::span{lowercase}));
    if (!hash) {
        return std::unexpected{Failure{hash.error()}};
    }
    const auto bytes = hash->bytes();
    for (std::size_t index{}; index < lowercase.size(); ++index) {
        const auto nibble = index % 2 == 0 ? bytes[index / 2] >> 4 : bytes[index / 2] & 15;
        auto& digit = canonical[index + 2];
        if (digit >= 'a' && digit <= 'f' && nibble >= 8) {
            digit = static_cast<char>(digit - 'a' + 'A');
        }
    }
    // validate() already proved the second line is an exact 42-byte address.
    const auto start = message.text.find('\n') + 1;
    if (std::string_view{message.text}.substr(start, canonical.size()) != canonical) {
        return std::unexpected{Failure{Error::ChecksumMismatch}};
    }
    return {};
}

auto verifyDigest(
    const siwe::Message& message,
    const crypto::Signature& signature,
    const crypto::KeccakProvider& keccak,
    const crypto::RecoveryProvider& recovery) -> std::expected<core::Hash256, Failure>
{
    if (const auto checked = checkChecksum(message, keccak); !checked) {
        return std::unexpected{checked.error()};
    }
    auto preimage = std::string{"\x19"
                                "Ethereum Signed Message:\n"};
    preimage += std::to_string(message.text.size());
    preimage += message.text;
    const auto digest = keccak.digest(std::as_bytes(std::span{preimage}));
    if (!digest) {
        return std::unexpected{Failure{digest.error()}};
    }
    const auto account = crypto::recoverAddress(recovery, keccak, *digest, signature);
    if (!account) {
        return std::unexpected{Failure{account.error()}};
    }
    if (*account != message.account) {
        return std::unexpected{Failure{Error::AccountMismatch}};
    }
    return *digest;
}

}

VerifiedMessage::VerifiedMessage(siwe::Message message, core::Hash256 digest)
    : m_message(std::move(message)), m_digest(digest)
{
}

auto VerifiedMessage::verify(
    std::string_view input,
    const siwe::Policy& policy,
    const crypto::Signature& signature,
    const crypto::KeccakProvider& keccak,
    const crypto::RecoveryProvider& recovery) -> std::expected<VerifiedMessage, Failure>
{
    auto message = siwe::validate(input, policy);
    if (!message) {
        return std::unexpected{Failure{message.error()}};
    }
    const auto digest = verifyDigest(*message, signature, keccak, recovery);
    if (!digest) {
        return std::unexpected{digest.error()};
    }
    return VerifiedMessage{std::move(*message), *digest};
}

auto VerifiedMessage::verifyExtended(
    std::string_view input,
    const siwe::ExtendedPolicy& policy,
    const crypto::Signature& signature,
    const crypto::KeccakProvider& keccak,
    const crypto::RecoveryProvider& recovery) -> std::expected<VerifiedMessage, Failure>
{
    auto message = siwe::validateExtended(input, policy);
    if (!message) {
        return std::unexpected{Failure{message.error()}};
    }
    const auto digest = verifyDigest(*message, signature, keccak, recovery);
    if (!digest) {
        return std::unexpected{digest.error()};
    }
    return VerifiedMessage{std::move(*message), *digest};
}

auto VerifiedMessage::message() const -> siwe::Message
{
    return m_message;
}

auto VerifiedMessage::digest() const noexcept -> core::Hash256
{
    return m_digest;
}

}
