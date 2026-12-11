module;

#include <expected>
#include <span>

module onchain.evm.transaction.signing;

import onchain.core;
import onchain.crypto;
import onchain.evm.transaction;

namespace onchain::evm::transaction::signing {

auto deriveSigningDigest(
    const core::UInt256& expectedChainId,
    const transaction::Fields& fields,
    const crypto::KeccakProvider& provider) -> std::expected<SigningDigest, DigestError>
{
    const auto preimage = transaction::prepare(expectedChainId, fields);
    if (!preimage) {
        return std::unexpected{DigestError{preimage.error()}};
    }
    const auto hash = provider.digest(std::as_bytes(std::span{*preimage}));
    if (!hash) {
        return std::unexpected{DigestError{hash.error()}};
    }
    return SigningDigest{.value = *hash};
}

}
