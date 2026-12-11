module;

#include <expected>

export module onchain.crypto.secp256k1;

import onchain.core;
import onchain.crypto;

export namespace onchain::crypto {

/**
 * @brief Experimental recovery adapter for the explicitly selected libsecp256k1 0.8.0.
 * @note No private keys or signing. Source provenance and security review remain pending.
 * Calls are synchronous; instances hold no mutable state. The provider's one-time
 * self-test can abort on a library/platform failure.
 */
class Secp256k1Recovery final : public RecoveryProvider {
public:
    /** @brief Recover and verify an uncompressed public key using the supplied parity. */
    [[nodiscard]] auto recover(const core::Hash256& digest, const Signature& signature) const
        -> std::expected<PublicKey, Error> override;
};

}
