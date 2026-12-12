module;

#include <QByteArray>

#include <cstdint>
#include <expected>
#include <functional>

export module onchain.adapters.qt.signer;

import onchain.crypto;
import onchain.evm.transaction.signing;

export namespace onchain::adapters::qt::signer {

namespace signing = onchain::evm::transaction::signing;

/**
 * @brief Owning binary view of the exact approved capture for an external Qt integration.
 * @note All arrays contain raw bytes, not hex or text. Chain and digest are 32 bytes;
 * sender is 20 bytes, blockHash is 32 bytes. Block evidence is caller-attested.
 */
struct Request final {
    QByteArray preimage;
    QByteArray digest;
    QByteArray chain;
    QByteArray sender;
    std::uint64_t blockNumber{};
    QByteArray blockHash;
};

/** @brief External compact r || s (64 bytes) and recovery parity (0 or 1). */
struct Reply final {
    QByteArray compact;
    int parity{};
};

using Callback = std::move_only_function<
    std::expected<Reply, signing::SignerError>(Request)>;

/**
 * @brief Optional synchronous Qt boundary for a caller-owned signing implementation.
 * @note No key storage, signing algorithm, network, retries or event-loop scheduling.
 * Serialize calls on the callback's required thread; no recursive calls. The callback
 * receives owned values and must independently enforce custody and authorization.
 * Return owning compact data, not QByteArray::fromRawData over expired storage.
 * Exceptions from the callback propagate; an ambiguous outcome must be reconciled.
 * Use VerifiedSignature::request for current-block and recovered-address verification.
 */
class ExternalSigner final : public signing::Signer {
public:
    explicit ExternalSigner(Callback callback);

    [[nodiscard]] auto sign(const signing::ApprovedTransaction& approved)
        -> std::expected<crypto::Signature, signing::SignerError> override;

private:
    Callback m_callback;
};

}
