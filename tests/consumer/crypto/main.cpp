#include <algorithm>
#include <array>
#include <expected>
#include <span>

import onchain.core;
import onchain.crypto;
import onchain.crypto.secp256k1;
import onchain.crypto.keccak;
import onchain.evm.transaction;
import onchain.evm.transaction.signing;

namespace {

namespace crypto = onchain::crypto;

namespace signing = onchain::evm::transaction::signing;

class FixtureSigner final : public signing::Signer {
public:
    explicit FixtureSigner(crypto::Signature signature) noexcept : m_signature{signature}
    {
    }

    [[nodiscard]] std::expected<crypto::Signature, signing::SignerError> sign(const signing::ApprovedTransaction&) override
    {
        return m_signature;
    }

private:
    crypto::Signature m_signature;
};

}

int main()
{
    namespace crypto = onchain::crypto;

    using onchain::core::Address;

    using onchain::core::Hash256;

    const crypto::EthashKeccak keccak{};
    const crypto::Secp256k1Recovery recovery{};
    // clang-format off: preserve byte-table rows.
    constexpr crypto::Signature::Bytes compact {
        0x79, 0xBE, 0x66, 0x7E, 0xF9, 0xDC, 0xBB, 0xAC,
        0x55, 0xA0, 0x62, 0x95, 0xCE, 0x87, 0x0B, 0x07,
        0x02, 0x9B, 0xFC, 0xDB, 0x2D, 0xCE, 0x28, 0xD9,
        0x59, 0xF2, 0x81, 0x5B, 0x16, 0xF8, 0x17, 0x98,
        0x79, 0xBE, 0x66, 0x7E, 0xF9, 0xDC, 0xBB, 0xAC,
        0x55, 0xA0, 0x62, 0x95, 0xCE, 0x87, 0x0B, 0x07,
        0x02, 0x9B, 0xFC, 0xDB, 0x2D, 0xCE, 0x28, 0xD9,
        0x59, 0xF2, 0x81, 0x5B, 0x16, 0xF8, 0x17, 0x98,
    };
    // clang-format on
    const auto signature = crypto::Signature::fromCompact(compact, 0);
    const auto expected = Address::fromHex("0x7e5f4552091a69125d5dfcb7b8c2659029395bdf");
    if (!signature || !expected) {
        return 1;
    }
    const auto actual = crypto::recoverAddress(recovery, keccak, Hash256{Hash256::Bytes{}}, *signature);
    const auto selector = crypto::deriveFunctionSelector(keccak, "transfer(address,uint256)");
    if (!actual || *actual != *expected || !selector ||
        *selector != crypto::Selector{0xa9, 0x05, 0x9c, 0xbb}) {
        return 2;
    }

    namespace tx = onchain::evm::transaction;
    const auto chain = onchain::core::UInt256::fromQuantity("0x1");
    const auto expectedDigest =
        Hash256::fromHex("0xd1105519f56c57e63dd7f0bf743feda38357b3649d76c82251687a1bd71ecd12");
    if (!chain || !expectedDigest) {
        return 3;
    }
    // Public deterministic fixture, intrinsically insufficient gas; never broadcast.
    const tx::Fields fields{.chainId = *chain, .gasLimit = 1};
    const auto prepared = signing::PreparedTransaction::capture(*chain, fields, *expected, keccak);
    if (!prepared || prepared->signingDigest().value != *expectedDigest) {
        return 4;
    }
    const signing::BlockObservation block{.chainId = *chain, .number = 42, .hash = Hash256{Hash256::Bytes{}}};
    const auto evidence =
        signing::SimulationEvidence::record(*prepared, block, signing::SimulationOutcome::Succeeded);
    if (!evidence) {
        return 5;
    }
    const auto approved = signing::ApprovedTransaction::approve(
        *prepared, *evidence, block, signing::ApprovalDecision::Approve);
    if (!approved) {
        return 6;
    }
    // clang-format off: preserve byte-table rows.
    constexpr crypto::Signature::Bytes fixture {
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
    const auto fixtureSignature = crypto::Signature::fromCompact(fixture, 0);
    if (!fixtureSignature) {
        return 7;
    }
    FixtureSigner signer{*fixtureSignature};
    const auto verified = signing::VerifiedSignature::request(*approved, block, signer, keccak, recovery);
    if (!verified || verified->signature() != *fixtureSignature ||
        !verified->approval().prepared().sameCapture(*prepared)) {
        return 8;
    }
    const auto envelope = signing::SignedTransaction::assemble(*verified, keccak);
    const auto expectedHash =
        Hash256::fromHex("0x927cbb060347db26c7ec07073f613e42e0aaa3c105b6ccfcc0f24bacfffe37e1");
    if (!envelope || !expectedHash || envelope->hash().value != *expectedHash || envelope->nonce() != 0 ||
        envelope->wire().size() != 79) {
        return 9;
    }
    const auto record = signing::RecoveryRecord::capture(*envelope);
    const auto encoded = record.encode(keccak);
    const auto checksum =
        Hash256::fromHex("0x90edaf083f026fdd71919fabe4e90eb1835c274df8e4060ac780d5a563e31e61");
    if (!encoded || !checksum || !std::ranges::equal(std::span{*encoded}.last<32>(), checksum->bytes())) {
        return 10;
    }
    const auto decoded = signing::RecoveryRecord::decode(*encoded, keccak);
    if (!decoded || decoded->identity() != record.identity() ||
        decoded->identity().hash.value != *expectedHash) {
        return 11;
    }
    auto corrupted = *encoded;
    corrupted[57] ^= 1;
    if (signing::RecoveryRecord::decode(corrupted, keccak)) {
        return 12;
    }
    return 0;
}
