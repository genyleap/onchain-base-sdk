#include <array>
#include <cstddef>
#include <expected>
#include <algorithm>
#include <cstdint>
#include <vector>
#include <optional>
#include <span>
#include <stdexcept>
#include <string_view>
#include <type_traits>
#include <variant>

import onchain.core;
import onchain.crypto;
import onchain.crypto.keccak;
import onchain.crypto.secp256k1;
import onchain.evm.transaction;
import onchain.evm.transaction.signing;

namespace {

namespace core = onchain::core;
namespace crypto = onchain::crypto;
namespace tx = onchain::evm::transaction;
namespace signing = tx::signing;
using signing::AsyncError;
using signing::AsyncPhase;
using signing::SignerError;

static_assert(!std::is_copy_constructible_v<signing::AsyncSession>);
static_assert(!std::is_move_constructible_v<signing::AsyncSession>);

class BadDigest final : public crypto::KeccakProvider {
public:
    explicit BadDigest(bool throws) noexcept : m_throws{throws}
    {
    }

    auto digest(std::span<const std::byte>) const -> std::expected<core::Hash256, crypto::Error> override
    {
        if (m_throws) {
            throw std::runtime_error{"fixture digest exception"};
        }
        return core::Hash256{core::Hash256::Bytes{}};
    }

private:
    bool m_throws;
};

using Result = std::expected<signing::VerifiedSignature, signing::AsyncFailure>;

template <typename T, typename Error>
bool failed(const std::expected<T, signing::AsyncFailure>& result, Error expected)
{
    if (result) {
        return false;
    }
    if constexpr (std::is_same_v<Error, AsyncError>) {
        const auto* error = std::get_if<AsyncError>(&result.error());
        return error && *error == expected;
    } else {
        const auto* signingError = std::get_if<signing::SigningError>(&result.error());
        const auto* error = signingError ? std::get_if<Error>(signingError) : nullptr;
        return error && *error == expected;
    }
}

int run(std::string_view test)
{
    const crypto::EthashKeccak keccak{};
    const crypto::Secp256k1Recovery recovery{};
    const auto chain = core::UInt256::fromQuantity("0x1");
    const auto sender =
        core::Address::fromHex(test == "wrong-signer" ? "0x0000000000000000000000000000000000000001"
                                                      : "0x7e5f4552091a69125d5dfcb7b8c2659029395bdf");
    if (!chain || !sender) {
        return 1;
    }
    // Non-executable public fixture, no signing key or network.
    const tx::Fields fields{.chainId = *chain, .gasLimit = 1};
    const auto prepared = signing::PreparedTransaction::capture(*chain, fields, *sender, keccak);
    const signing::BlockObservation block{
        .chainId = *chain, .number = 42, .hash = core::Hash256{core::Hash256::Bytes{}}};
    if (!prepared) {
        return 2;
    }
    const auto evidence =
        signing::SimulationEvidence::record(*prepared, block, signing::SimulationOutcome::Succeeded);
    if (!evidence) {
        return 3;
    }
    const auto approved = signing::ApprovedTransaction::approve(
        *prepared, *evidence, block, signing::ApprovalDecision::Approve);
    if (!approved) {
        return 4;
    }
    const signing::AttemptId id{{1}};
    const signing::AttemptId other{{2}};
    signing::AsyncSession session{*approved, test == "null-id" ? signing::AttemptId{} : id};
    const std::vector<std::uint8_t> compact{0x79, 0xbe, 0x66, 0x7e, 0xf9, 0xdc, 0xbb, 0xac, 0x55, 0xa0, 0x62,
        0x95, 0xce, 0x87, 0x0b, 0x07, 0x02, 0x9b, 0xfc, 0xdb, 0x2d, 0xce, 0x28, 0xd9, 0x59, 0xf2, 0x81, 0x5b,
        0x16, 0xf8, 0x17, 0x98, 0x4a, 0xce, 0xbb, 0x98, 0xef, 0x49, 0x13, 0x92, 0x93, 0x78, 0x53, 0x55, 0x42,
        0xc6, 0xf8, 0xab, 0xcb, 0x44, 0xd3, 0x59, 0x1b, 0xfc, 0x50, 0xbf, 0xeb, 0x88, 0x9c, 0xea, 0x1d, 0xe0,
        0xa3, 0x69};
    signing::AsyncReply reply{.id = id, .result = signing::SignerReply{.compact = compact, .parity = 0}};
    if (session.phase() != AsyncPhase::Ready) {
        return 5;
    }
    if (test == "cancel-before") {
        session.cancel();
        return session.phase() == AsyncPhase::CancelledBeforeDispatch &&
                       failed(session.begin(block, keccak), AsyncError::InvalidState) &&
                       failed(session.complete(reply, block, keccak, recovery), AsyncError::InvalidState)
                   ? 0
                   : 6;
    }
    if (test == "early-reply" &&
        (!failed(session.complete(reply, block, keccak, recovery), AsyncError::InvalidState) ||
            session.phase() != AsyncPhase::Ready)) {
        return 7;
    }
    auto stale = block;
    ++stale.number;
    if (test == "stale-before" || test == "null-id" || test == "digest-before") {
        const BadDigest bad{false};
        const auto request = session.begin(test == "stale-before" ? stale : block,
            test == "digest-before" ? static_cast<const crypto::KeccakProvider&>(bad) : keccak);
        const bool correct = test == "stale-before" ? failed(request, signing::ApprovalError::BlockChanged)
                             : test == "null-id"
                                 ? failed(request, AsyncError::InvalidRequestId)
                                 : failed(request, signing::SignatureVerificationError::DigestMismatch);
        return correct && session.phase() == AsyncPhase::NotDispatched &&
                       failed(session.begin(block, keccak), AsyncError::InvalidState)
                   ? 0
                   : 8;
    }
    if (test == "exception-before") {
        const BadDigest bad{true};
        try {
            const auto request = session.begin(block, bad);
            return request ? 9 : 10;
        } catch (const std::runtime_error&) {
            return session.phase() == AsyncPhase::NotDispatched &&
                           failed(session.begin(block, keccak), AsyncError::InvalidState)
                       ? 0
                       : 11;
        }
    }
    auto request = session.begin(block, keccak);
    if (!request || request->id != id || session.phase() != AsyncPhase::AwaitingReply ||
        request->request.digest.value != prepared->signingDigest().value ||
        request->request.sender != *sender || request->request.block != block ||
        request->request.preimage != prepared->preimage() ||
        !failed(session.begin(block, keccak), AsyncError::InvalidState)) {
        return 12;
    }
    // Caller may modify its owning request, but cannot mutate the retained approval.
    request->request.preimage.clear();
    request->request.digest.value = core::Hash256{core::Hash256::Bytes{}};
    if (test == "cancel-after") {
        session.cancel();
        session.cancel();
        return session.phase() == AsyncPhase::RequiresReconciliation &&
                       failed(session.complete(reply, block, keccak, recovery), AsyncError::InvalidState) &&
                       failed(session.begin(block, keccak), AsyncError::InvalidState)
                   ? 0
                   : 13;
    }
    if (test == "exception-after") {
        const BadDigest bad{true};
        try {
            const auto result = session.complete(reply, block, bad, recovery);
            return result ? 14 : 15;
        } catch (const std::runtime_error&) {
            return session.phase() == AsyncPhase::RequiresReconciliation &&
                           failed(session.complete(reply, block, keccak, recovery), AsyncError::InvalidState)
                       ? 0
                       : 16;
        }
    }
    if (test == "wrong-id") {
        reply.id = other;
    } else if (test == "rejected") {
        reply.result = std::unexpected{SignerError::Rejected};
    } else if (test == "unavailable") {
        reply.result = std::unexpected{SignerError::Unavailable};
    } else if (test == "unknown") {
        reply.result = std::unexpected{SignerError::UnknownOutcome};
    } else if (test == "malformed") {
        reply.result = signing::SignerReply{.compact = std::vector<std::uint8_t>(63, 0), .parity = 0};
    }
    const BadDigest bad{false};
    // Delivery is a separate caller action; no framework or executor is required.
    const std::optional<Result> result{session.complete(reply, test == "stale-after" ? stale : block,
        test == "digest-after" ? static_cast<const crypto::KeccakProvider&>(bad) : keccak, recovery)};
    if (!result || !failed(session.complete(reply, block, keccak, recovery), AsyncError::InvalidState) ||
        !failed(session.begin(block, keccak), AsyncError::InvalidState)) {
        return 17;
    }
    session.cancel();
    if (test == "success" || test == "early-reply") {
        if (!*result || session.phase() != AsyncPhase::Verified ||
            !(*result)->approval().prepared().sameCapture(*prepared)) {
            return 18;
        }
        const auto envelope = signing::SignedTransaction::assemble(**result, keccak);
        const auto hash =
            core::Hash256::fromHex("0x927cbb060347db26c7ec07073f613e42e0aaa3c105b6ccfcc0f24bacfffe37e1");
        return envelope && hash && envelope->hash().value == *hash ? 0 : 19;
    }
    if (test == "rejected") {
        return session.phase() == AsyncPhase::Rejected && failed(*result, SignerError::Rejected) ? 0 : 20;
    }
    if (session.phase() != AsyncPhase::RequiresReconciliation) {
        return 21;
    }
    const bool correct =
        test == "wrong-id"       ? failed(*result, AsyncError::CorrelationMismatch)
        : test == "stale-after"  ? failed(*result, signing::ApprovalError::BlockChanged)
        : test == "wrong-signer" ? failed(*result, signing::SignatureVerificationError::SignerMismatch)
        : test == "digest-after" ? failed(*result, signing::SignatureVerificationError::DigestMismatch)
        : test == "unavailable"  ? failed(*result, SignerError::Unavailable)
        : test == "unknown"      ? failed(*result, SignerError::UnknownOutcome)
                                 : test == "malformed" && failed(*result, SignerError::Failed);
    return correct ? 0 : 22;
}

}

int main(int argc, char** argv)
{
    return argc == 2 ? run(argv[1]) : 100;
}
