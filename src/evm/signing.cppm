module;

#include <expected>
#include <memory>
#include <variant>

export module onchain.evm.transaction.signing;

import onchain.core;
import onchain.crypto;
import onchain.evm.transaction;

export namespace onchain::evm::transaction::signing {

/**
 * @brief Distinct value representing an unsigned transaction signing digest.
 * @note This is a passive value, not evidence of approval or a signed transaction hash.
 */
struct SigningDigest final {
    core::Hash256 value;
};

/** @brief Preserve the originating preparation or cryptographic provider error. */
using DigestError = std::variant<transaction::Error, crypto::Error>;

/**
 * @brief Immutable owning snapshot of a validated unsigned transaction and intended signer.
 * @note Copies share immutable storage; no default construction, assignment, or mutable views.
 * This is not simulation evidence, approval, proof of signer ownership, or authorization.
 */
class PreparedTransaction final {
public:
    /** @brief Capture canonical preimage and digest using the explicitly selected provider. */
    [[nodiscard]] static auto capture(
        const core::UInt256& expectedChainId,
        const transaction::Fields& fields,
        const core::Address& expectedSigner,
        const crypto::KeccakProvider& provider) -> std::expected<PreparedTransaction, DigestError>;

    PreparedTransaction(const PreparedTransaction&) noexcept = default;
    auto operator=(const PreparedTransaction&) -> PreparedTransaction& = delete;

    /** @brief Return the validated chain ID. */
    [[nodiscard]] auto chainId() const noexcept -> core::UInt256;

    /** @brief Return the caller-selected expected signer, not a verified identity. */
    [[nodiscard]] auto expectedSigner() const noexcept -> core::Address;

    /** @brief Return the signing digest by value. */
    [[nodiscard]] auto signingDigest() const noexcept -> SigningDigest;

    /** @brief Return an independent owning copy of the canonical unsigned bytes. */
    [[nodiscard]] auto preimage() const -> transaction::Preimage;

private:
    struct State final {
        core::UInt256 chainId;
        core::Address expectedSigner;
        SigningDigest signingDigest;
        transaction::Preimage preimage;
    };

    explicit PreparedTransaction(std::shared_ptr<const State> state) noexcept;

    std::shared_ptr<const State> m_state;
};

/**
 * @brief Prepare and hash the exact unsigned type-2 preimage with a caller-selected provider.
 * @param expectedChainId Explicit expected chain, not independent network evidence.
 * @param fields Borrowed unsigned fields; calldata is not retained.
 * @param provider Explicitly trusted Ethereum Keccak-256 implementation.
 * @return The owning digest, or the original preparation/provider error.
 * @note Invalid fields never reach the provider. No signer, approval, network or submission
 * is involved. Allocation and exceptional provider failures may throw.
 */
[[nodiscard]] auto deriveSigningDigest(
    const core::UInt256& expectedChainId,
    const transaction::Fields& fields,
    const crypto::KeccakProvider& provider) -> std::expected<SigningDigest, DigestError>;

}
