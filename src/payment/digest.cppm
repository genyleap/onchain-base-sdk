module;

#include <expected>

export module onchain.payment.x402.digest;

import onchain.core;
import onchain.crypto;
import onchain.payment.x402.authorization;

export namespace onchain::payment::x402::digest {

/** @brief Passive EIP-712 hashes for the exact EIP-3009 authorization.
 * @note These values are not approval, a signature, or chain evidence.
 */
struct AuthorizationDigest final {
    core::Hash256 domainSeparator;
    core::Hash256 structHash;
    core::Hash256 value;
};

/** @brief Compute the unsigned TransferWithAuthorization typed-data digest.
 * @note Uses an explicitly trusted synchronous Ethereum Keccak-256 provider.
 * Only the four-field token domain is supported. Resource identity is not
 * signed by EIP-3009. Does not check current policy, time, deployed domain,
 * nonce freshness, or approval. Provider errors propagate; exceptions may
 * propagate. No signing, network I/O or payment.
 */
[[nodiscard]] auto derive(const authorization::PreparedAuthorization& prepared,
                          const crypto::KeccakProvider& provider)
    -> std::expected<AuthorizationDigest, crypto::Error>;

}
