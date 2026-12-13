module;

#include <expected>
#include <string_view>
#include <variant>

export module onchain.identity.siwe.verification;

import onchain.core;
import onchain.crypto;
import onchain.identity.siwe;

export namespace onchain::identity::siwe::verification {

/** @brief Local EOA verification failure. */
enum class Error {
    ChecksumMismatch,
    AccountMismatch
};

/** @brief Preserve validation, provider and recovered-account errors. */
using Failure = std::variant<siwe::Error, crypto::Error, Error>;

/** @brief Owning record of restricted SIWE message and EOA recovery.
 * @note Not a session, proof of account type, or nonce-consumption record.
 * Caller must independently establish EOA eligibility and consume the nonce
 * atomically before authenticating a session.
 */
class VerifiedMessage final {
public:
    /** @brief Validate exact input against current relying-party policy,
     * check canonical ERC-55 spelling and verify the ERC-191 signature.
     * @note Inputs and trusted providers are borrowed synchronously.
     * Provider and allocation exceptions may propagate. No signing or I/O.
     */
    [[nodiscard]] static auto verify(
        std::string_view input,
        const siwe::Policy& policy,
        const crypto::Signature& signature,
        const crypto::KeccakProvider& keccak,
        const crypto::RecoveryProvider& recovery) -> std::expected<VerifiedMessage, Failure>;

    /** @brief Same signature verification over the complete extended SIWE bytes. */
    [[nodiscard]] static auto verifyExtended(
        std::string_view input,
        const siwe::ExtendedPolicy& policy,
        const crypto::Signature& signature,
        const crypto::KeccakProvider& keccak,
        const crypto::RecoveryProvider& recovery) -> std::expected<VerifiedMessage, Failure>;

    VerifiedMessage(const VerifiedMessage&) = default;
    auto operator=(const VerifiedMessage&) -> VerifiedMessage& = delete;

    /** @brief Return an independent copy of the original validated message. */
    [[nodiscard]] auto message() const -> siwe::Message;

    /** @brief Return the exact ERC-191 digest. */
    [[nodiscard]] auto digest() const noexcept -> core::Hash256;

private:
    VerifiedMessage(siwe::Message message, core::Hash256 digest);

    siwe::Message m_message;
    core::Hash256 m_digest;
};

}
