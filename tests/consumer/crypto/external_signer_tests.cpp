#include <array>
#include <expected>
#include <algorithm>
#include <cstdint>
#include <vector>
#include <optional>
#include <stdexcept>
#include <string_view>
#include <utility>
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

int run(std::string_view test)
{
    using signing::SignerError;
    const crypto::EthashKeccak keccak{};
    const crypto::Secp256k1Recovery recovery{};
    const auto chain = core::UInt256::fromQuantity("0x1");
    const auto sender =
        core::Address::fromHex(test == "wrong-signer" ? "0x0000000000000000000000000000000000000001"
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
    // clang-format off: preserve byte-table rows.
    const std::vector<std::uint8_t> compact {
        0x79, 0xBE, 0x66, 0x7E, 0xF9, 0xDC, 0xBB, 0xAC,
        0x55, 0xA0, 0x62, 0x95, 0xCE, 0x87, 0x0B, 0x07,
        0x02, 0x9B, 0xFC, 0xDB, 0x2D, 0xCE, 0x28, 0xD9,
        0x59, 0xF2, 0x81, 0x5B, 0x16, 0xF8, 0x17, 0x98,
        0x4A, 0xCE, 0xBB, 0x98, 0xEF, 0x49, 0x13, 0x92,
        0x93, 0x78, 0x53, 0x55, 0x42, 0xC6, 0xF8, 0xAB,
        0xCB, 0x44, 0xD3, 0x59, 0x1B, 0xFC, 0x50, 0xBF,
        0xEB, 0x88, 0x9C, 0xEA, 0x1D, 0xE0, 0xA3, 0x69,
    };
    // clang-format on
    unsigned calls{};
    std::optional<signing::SignerRequest> captured{};
    signing::SignerCallback callback{};
    if (test != "unavailable") {
        callback = [&](signing::SignerRequest request) -> std::expected<signing::SignerReply, SignerError> {
            ++calls;
            captured.emplace(std::move(request));
            if (test == "rejected") {
                return std::unexpected{SignerError::Rejected};
            }
            if (test == "unknown") {
                return std::unexpected{SignerError::UnknownOutcome};
            }
            if (test == "malformed" || test == "oversized") {
                return signing::SignerReply{
                    .compact = std::vector<std::uint8_t>(test == "malformed" ? 63 : 65, 0), .parity = 0};
            }
            if (test == "parity") {
                return signing::SignerReply{.compact = compact, .parity = 27};
            }
            if (test == "scalar") {
                return signing::SignerReply{.compact = std::vector<std::uint8_t>(64, 0), .parity = 0};
            }
            if (test == "high-s") {
                auto high = compact;
                // clang-format off: preserve byte-table rows.
                const std::array<std::uint8_t, 32> highScalar {
                    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFE,
                    0xBA, 0xAE, 0xDC, 0xE6, 0xAF, 0x48, 0xA0, 0x3B,
                    0xBF, 0xD2, 0x5E, 0x8C, 0xD0, 0x36, 0x41, 0x40,
                };
                // clang-format on
                std::ranges::copy(highScalar, high.begin() + 32);
                return signing::SignerReply{.compact = std::move(high), .parity = 0};
            }
            if (test == "exception") {
                throw std::runtime_error{"fixture callback failure"};
            }
            return signing::SignerReply{.compact = compact, .parity = 0};
        };
    }
    signing::CallbackSigner signer{std::move(callback)};
    auto current = block;
    if (test == "stale") {
        ++current.number;
    }
    if (test == "exception") {
        try {
            const auto result =
                signing::VerifiedSignature::request(*approved, current, signer, keccak, recovery);
            return result ? 13 : 14;
        } catch (const std::runtime_error&) {
            return calls == 1 && captured.has_value() ? 0 : 15;
        }
    }
    const auto result = signing::VerifiedSignature::request(*approved, current, signer, keccak, recovery);
    if (test == "stale") {
        const auto* failure = result ? nullptr : std::get_if<signing::ApprovalError>(&result.error());
        return failure && calls == 0 && *failure == signing::ApprovalError::BlockChanged ? 0 : 5;
    }
    if (test == "unavailable") {
        const auto* failure = result ? nullptr : std::get_if<SignerError>(&result.error());
        return failure && calls == 0 && *failure == SignerError::Unavailable ? 0 : 6;
    }
    if (calls != 1 || !captured || captured->digest.value != prepared->signingDigest().value ||
        captured->sender != *sender || captured->block != block || captured->preimage.empty()) {
        return 7;
    }
    const auto original = prepared->preimage();
    if (captured->preimage != original) {
        return 8;
    }
    if (test == "wrong-signer") {
        const auto* failure =
            result ? nullptr : std::get_if<signing::SignatureVerificationError>(&result.error());
        return failure && *failure == signing::SignatureVerificationError::SignerMismatch ? 0 : 9;
    }
    if (test == "malformed" || test == "oversized" || test == "parity" || test == "scalar" ||
        test == "high-s" || test == "rejected" || test == "unknown") {
        const auto expected = test == "rejected"  ? SignerError::Rejected
                              : test == "unknown" ? SignerError::UnknownOutcome
                                                  : SignerError::Failed;
        const auto* failure = result ? nullptr : std::get_if<SignerError>(&result.error());
        return failure && *failure == expected ? 0 : 10;
    }
    if (!result || !result->approval().prepared().sameCapture(*prepared)) {
        return 11;
    }
    const auto signedTx = signing::SignedTransaction::assemble(*result, keccak);
    const auto expectedHash =
        core::Hash256::fromHex("0x927cbb060347db26c7ec07073f613e42e0aaa3c105b6ccfcc0f24bacfffe37e1");
    return signedTx && expectedHash && signedTx->hash().value == *expectedHash ? 0 : 12;
}

}

int main(int argc, char** argv)
{
    return argc == 2 ? run(argv[1]) : 100;
}
