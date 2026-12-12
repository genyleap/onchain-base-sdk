#include <QByteArray>

#include <expected>
#include <optional>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <variant>

import onchain.adapters.qt.signer;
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
namespace qt = onchain::adapters::qt::signer;

int run(std::string_view test)
{
    using signing::SignerError;
    const crypto::EthashKeccak keccak{};
    const crypto::Secp256k1Recovery recovery{};
    const auto chain = core::UInt256::fromQuantity("0x1");
    const auto sender = core::Address::fromHex(
        test == "wrong-signer" ? "0x0000000000000000000000000000000000000001"
                               : "0x7e5f4552091a69125d5dfcb7b8c2659029395bdf");
    if (!chain || !sender) {
        return 1;
    }
    // Public deterministic non-executable fixture (gas 1), no private key or broadcast.
    const tx::Fields fields{.chainId = *chain, .gasLimit = 1};
    const auto prepared = signing::PreparedTransaction::capture(*chain, fields, *sender, keccak);
    const signing::BlockObservation block{
        .chainId = *chain, .number = 42, .hash = core::Hash256{core::Hash256::Bytes{}}};
    if (!prepared) {
        return 2;
    }
    const auto evidence = signing::SimulationEvidence::record(
        *prepared, block, signing::SimulationOutcome::Succeeded);
    if (!evidence) {
        return 3;
    }
    const auto approved = signing::ApprovedTransaction::approve(
        *prepared, *evidence, block, signing::ApprovalDecision::Approve);
    if (!approved) {
        return 4;
    }
    const auto compact = QByteArray::fromHex(
        "79be667ef9dcbbac55a06295ce870b07029bfcdb2dce28d959f2815b16f81798"
        "4acebb98ef4913929378535542c6f8abcb44d3591bfc50bfeb889cea1de0a369");
    unsigned calls{};
    std::optional<qt::Request> captured{};
    qt::Callback callback{};
    if (test != "unavailable") {
        callback = [&](qt::Request request) -> std::expected<qt::Reply, SignerError> {
            ++calls;
            captured.emplace(std::move(request));
            if (test == "rejected") {
                return std::unexpected{SignerError::Rejected};
            }
            if (test == "unknown") {
                return std::unexpected{SignerError::UnknownOutcome};
            }
            if (test == "malformed" || test == "oversized") {
                return qt::Reply{.compact = QByteArray(test == "malformed" ? 63 : 65, '\0'),
                                 .parity = 0};
            }
            if (test == "parity") {
                return qt::Reply{.compact = compact, .parity = 27};
            }
            if (test == "scalar") {
                return qt::Reply{.compact = QByteArray(64, '\0'), .parity = 0};
            }
            if (test == "high-s") {
                auto high = compact;
                high.replace(32, 32, QByteArray::fromHex(
                    "fffffffffffffffffffffffffffffffebaaedce6af48a03bbfd25e8cd0364140"));
                return qt::Reply{.compact = std::move(high), .parity = 0};
            }
            if (test == "exception") {
                throw std::runtime_error{"fixture callback failure"};
            }
            return qt::Reply{.compact = compact, .parity = 0};
        };
    }
    qt::ExternalSigner signer{std::move(callback)};
    auto current = block;
    if (test == "stale") {
        ++current.number;
    }
    if (test == "exception") {
        try {
            const auto result = signing::VerifiedSignature::request(
                *approved, current, signer, keccak, recovery);
            return result ? 13 : 14;
        } catch (const std::runtime_error&) {
            return calls == 1 && captured.has_value() ? 0 : 15;
        }
    }
    const auto result = signing::VerifiedSignature::request(
        *approved, current, signer, keccak, recovery);
    if (test == "stale") {
        const auto* failure = result ? nullptr : std::get_if<signing::ApprovalError>(&result.error());
        return failure && calls == 0 && *failure == signing::ApprovalError::BlockChanged ? 0 : 5;
    }
    if (test == "unavailable") {
        const auto* failure = result ? nullptr : std::get_if<SignerError>(&result.error());
        return failure && calls == 0 && *failure == SignerError::Unavailable ? 0 : 6;
    }
    if (calls != 1 || !captured ||
        captured->digest.toHex() != "d1105519f56c57e63dd7f0bf743feda38357b3649d76c82251687a1bd71ecd12" ||
        captured->chain.size() != 32 || captured->chain.back() != '\1' ||
        captured->sender.toHex() != QByteArray::fromStdString(sender->toHex().substr(2)) ||
        captured->blockNumber != 42 || captured->blockHash != QByteArray(32, '\0') ||
        captured->preimage.isEmpty()) {
        return 7;
    }
    const auto original = prepared->preimage();
    if (captured->preimage != QByteArray(
            reinterpret_cast<const char*>(original.data()), static_cast<qsizetype>(original.size()))) {
        return 8;
    }
    if (test == "wrong-signer") {
        const auto* failure = result ? nullptr :
            std::get_if<signing::SignatureVerificationError>(&result.error());
        return failure && *failure == signing::SignatureVerificationError::SignerMismatch ? 0 : 9;
    }
    if (test == "malformed" || test == "oversized" || test == "parity" ||
        test == "scalar" || test == "high-s" || test == "rejected" || test == "unknown") {
        const auto expected = test == "rejected" ? SignerError::Rejected :
            test == "unknown" ? SignerError::UnknownOutcome : SignerError::Failed;
        const auto* failure = result ? nullptr : std::get_if<SignerError>(&result.error());
        return failure && *failure == expected ? 0 : 10;
    }
    if (!result || !result->approval().prepared().sameCapture(*prepared)) {
        return 11;
    }
    const auto signedTx = signing::SignedTransaction::assemble(*result, keccak);
    const auto expectedHash = core::Hash256::fromHex(
        "0x927cbb060347db26c7ec07073f613e42e0aaa3c105b6ccfcc0f24bacfffe37e1");
    return signedTx && expectedHash && signedTx->hash().value == *expectedHash ? 0 : 12;
}

}

int main(int argc, char** argv)
{
    return argc == 2 ? run(argv[1]) : 100;
}
