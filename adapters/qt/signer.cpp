module;

#include <QByteArray>
#include <QUuid>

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

auto makeRequest(const signing::ApprovedTransaction& approved) -> Request
{
    const auto prepared = approved.prepared();
    const auto preimage = prepared.preimage();
    const auto block = approved.evidence().block();
    return {
        .preimage = copyBytes(preimage),
        .digest = copyBytes(prepared.signingDigest().value.bytes()),
        .chain = copyBytes(prepared.chainId().bytes()),
        .sender = copyBytes(prepared.expectedSigner().bytes()),
        .blockNumber = block.number,
        .blockHash = copyBytes(block.hash.bytes())};
}

auto decodeReply(const Reply& reply) -> std::expected<crypto::Signature, signing::SignerError>
{
    using signing::SignerError;
    crypto::Signature::Bytes compact{};
    if (reply.compact.size() != static_cast<qsizetype>(compact.size()) ||
        (reply.parity != 0 && reply.parity != 1)) {
        return std::unexpected{SignerError::Failed};
    }
    std::memcpy(compact.data(), reply.compact.constData(), compact.size());
    const auto signature = crypto::Signature::fromCompact(
        compact, static_cast<std::uint8_t>(reply.parity));
    if (!signature) {
        return std::unexpected{SignerError::Failed};
    }
    return *signature;
}

// This adapter only returns a previously received signature; no external action.
class ReceivedSigner final : public signing::Signer {
public:
    explicit ReceivedSigner(crypto::Signature signature) noexcept : m_signature{signature} {}

    auto sign(const signing::ApprovedTransaction&)
        -> std::expected<crypto::Signature, signing::SignerError> override
    {
        return m_signature;
    }

private:
    crypto::Signature m_signature;
};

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
    const auto response = m_callback(makeRequest(approved));
    if (!response) {
        return std::unexpected{response.error()};
    }
    return decodeReply(*response);
}

AsyncSession::AsyncSession(signing::ApprovedTransaction approved, QUuid id) noexcept
    : m_approved{approved}, m_id{id}
{
}

auto AsyncSession::begin(
    signing::BlockObservation current, const crypto::KeccakProvider& keccak)
    -> std::expected<AsyncRequest, AsyncFailure>
{
    if (m_phase != AsyncPhase::Ready) {
        return std::unexpected{AsyncFailure{AsyncError::InvalidState}};
    }
    m_phase = AsyncPhase::NotDispatched;
    if (m_id.isNull()) {
        return std::unexpected{AsyncFailure{AsyncError::InvalidRequestId}};
    }
    if (const auto checked = m_approved.checkCurrent(current); !checked) {
        return std::unexpected{AsyncFailure{signing::SigningError{checked.error()}}};
    }
    const auto prepared = m_approved.prepared();
    const auto preimage = prepared.preimage();
    const auto digest = keccak.digest(std::as_bytes(std::span{preimage}));
    if (!digest) {
        return std::unexpected{AsyncFailure{signing::SigningError{
            signing::DigestProviderError{digest.error()}}}};
    }
    if (*digest != prepared.signingDigest().value) {
        return std::unexpected{AsyncFailure{signing::SigningError{
            signing::SignatureVerificationError::DigestMismatch}}};
    }
    AsyncRequest request{.id = m_id, .request = makeRequest(m_approved)};
    m_phase = AsyncPhase::AwaitingReply;
    return request;
}

auto AsyncSession::complete(
    const AsyncReply& reply, signing::BlockObservation current,
    const crypto::KeccakProvider& keccak, const crypto::RecoveryProvider& recovery)
    -> std::expected<signing::VerifiedSignature, AsyncFailure>
{
    if (m_phase != AsyncPhase::AwaitingReply) {
        return std::unexpected{AsyncFailure{AsyncError::InvalidState}};
    }
    // Commit the conservative state before any potentially throwing provider call.
    m_phase = AsyncPhase::RequiresReconciliation;
    if (reply.id != m_id) {
        return std::unexpected{AsyncFailure{AsyncError::CorrelationMismatch}};
    }
    if (!reply.result) {
        if (reply.result.error() == signing::SignerError::Rejected) {
            m_phase = AsyncPhase::Rejected;
        }
        return std::unexpected{AsyncFailure{signing::SigningError{reply.result.error()}}};
    }
    const auto signature = decodeReply(*reply.result);
    if (!signature) {
        return std::unexpected{AsyncFailure{signing::SigningError{signature.error()}}};
    }
    ReceivedSigner signer{*signature};
    const auto verified = signing::VerifiedSignature::request(
        m_approved, current, signer, keccak, recovery);
    if (!verified) {
        return std::unexpected{AsyncFailure{verified.error()}};
    }
    m_phase = AsyncPhase::Verified;
    return *verified;
}

void AsyncSession::cancel() noexcept
{
    if (m_phase == AsyncPhase::Ready) {
        m_phase = AsyncPhase::CancelledBeforeDispatch;
    } else if (m_phase == AsyncPhase::AwaitingReply) {
        m_phase = AsyncPhase::RequiresReconciliation;
    }
}

auto AsyncSession::phase() const noexcept -> AsyncPhase
{
    return m_phase;
}

}
