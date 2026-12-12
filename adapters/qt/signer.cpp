module;

#include <QByteArray>

#include <cstdint>
#include <cstring>
#include <expected>
#include <span>
#include <utility>

module onchain.adapters.qt.signer;

import onchain.core;
import onchain.crypto;
import onchain.evm.transaction.signing;

namespace onchain::adapters::qt::signer {

namespace {

auto copyBytes(std::span<const std::uint8_t> bytes) -> QByteArray
{
    // The SDK's fixed values and bounded preimage are representable by qsizetype.
    // QByteArray copies the binary contents; it does not retain the input pointer.
    return QByteArray{reinterpret_cast<const char*>(bytes.data()),
                      static_cast<qsizetype>(bytes.size())};
}

}

ExternalSigner::ExternalSigner(Callback callback) : m_callback{std::move(callback)}
{
}

auto ExternalSigner::sign(const signing::ApprovedTransaction& approved)
    -> std::expected<crypto::Signature, signing::SignerError>
{
    using signing::SignerError;
    if (!m_callback) {
        return std::unexpected{SignerError::Unavailable};
    }
    const auto prepared = approved.prepared();
    const auto preimage = prepared.preimage();
    const auto block = approved.evidence().block();
    const auto response = m_callback({
        .preimage = copyBytes(preimage),
        .digest = copyBytes(prepared.signingDigest().value.bytes()),
        .chain = copyBytes(prepared.chainId().bytes()),
        .sender = copyBytes(prepared.expectedSigner().bytes()),
        .blockNumber = block.number,
        .blockHash = copyBytes(block.hash.bytes())});
    if (!response) {
        return std::unexpected{response.error()};
    }
    crypto::Signature::Bytes compact{};
    if (response->compact.size() != static_cast<qsizetype>(compact.size()) ||
        (response->parity != 0 && response->parity != 1)) {
        return std::unexpected{SignerError::Failed};
    }
    std::memcpy(compact.data(), response->compact.constData(), compact.size());
    const auto signature = crypto::Signature::fromCompact(
        compact, static_cast<std::uint8_t>(response->parity));
    if (!signature) {
        return std::unexpected{SignerError::Failed};
    }
    return *signature;
}

}
