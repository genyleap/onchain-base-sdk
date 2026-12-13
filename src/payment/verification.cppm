module;

#include <expected>
#include <variant>

export module onchain.payment.x402.verification;

import onchain.crypto;
import onchain.payment.x402.approval;

export namespace onchain::payment::x402::verification {

/** @brief Local signature verification failures. */
enum class Error {
    DigestMismatch,
    PayerMismatch
};

/** @brief Preserve the approval and cryptographic provider failures. */
using Failure = std::variant<approval::Failure, crypto::Error, Error>;

/** @brief Owning record of a signature verified against an exact approved review.
 * @note EOA-only recovery; not proof of current account type, chain state,
 * resource delivery, nonce consumption or settlement. No signer is invoked.
 * Copies preserve the original approval and signature.
 */
class VerifiedAuthorization final {
public:
    /** @brief Check current policy and observation, rederive the approved
     * hashes, and verify a caller-supplied canonical signature against the payer.
     * @note Inputs are borrowed synchronously except the copied signature.
     * Caller trusts both providers, authenticates evidence and serializes access.
     * Time is the supplied observation of time, not measured after the call.
     * Allocation and provider exceptions may propagate. No I/O or signing.
     */
    [[nodiscard]] static auto verify(
        const approval::ApprovedAuthorization& approved,
        const approval::Observation& current, const approval::Policy& policy,
        crypto::Signature signature, const crypto::KeccakProvider& keccak,
        const crypto::RecoveryProvider& recovery)
        -> std::expected<VerifiedAuthorization, Failure>;

    VerifiedAuthorization(const VerifiedAuthorization&) = default;
    auto operator=(const VerifiedAuthorization&) -> VerifiedAuthorization& = delete;

    /** @brief Return an independent copy of the original approved review. */
    [[nodiscard]] auto approved() const -> approval::ApprovedAuthorization;

    /** @brief Return the exact canonical signature by value. */
    [[nodiscard]] auto signature() const noexcept -> crypto::Signature;

private:
    VerifiedAuthorization(const approval::ApprovedAuthorization& approved,
                          crypto::Signature signature);

    approval::ApprovedAuthorization m_approved;
    crypto::Signature m_signature;
};

}
