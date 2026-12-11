module;

#include <expected>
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
