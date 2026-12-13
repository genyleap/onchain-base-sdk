#include <array>
#include <charconv>
#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <variant>

import onchain.core;
import onchain.crypto;
import onchain.crypto.keccak;
import onchain.crypto.secp256k1;
import onchain.payment.x402;
import onchain.payment.x402.authorization;
import onchain.payment.x402.digest;
import onchain.payment.x402.approval;
import onchain.payment.x402.verification;
import onchain.payment.x402.json;
import onchain.payment.x402.settlement;
import onchain.evm.events;
import onchain.base.finality;

namespace {

namespace core = onchain::core;
namespace crypto = onchain::crypto;
namespace x402 = onchain::payment::x402;
namespace auth = x402::authorization;
namespace approval = x402::approval;
namespace verification = x402::verification;
namespace settlement = x402::settlement;
namespace wire = x402::json;
namespace finality = onchain::base::finality;

#include "../../support/x402_crypto_fixture.hpp"

int run(std::string_view reviewedNumber, std::string_view reviewedHash,
        std::string_view receiptJson, std::string_view blockJson,
        std::string_view transaction, std::string_view scenario)
{
    const auto constraints = policy();
    const auto blockHash = core::Hash256::fromHex(reviewedHash);
    std::uint64_t height{};
    const auto* end = reviewedNumber.data() + reviewedNumber.size();
    const auto [ptr, error] = std::from_chars(reviewedNumber.data(), end, height);
    if (!blockHash || ptr != end || error != std::errc{}) {
        return 1;
    }
    auto observed = observation(constraints);
    observed.blockNumber = height;
    observed.blockHash = *blockHash;
    const crypto::EthashKeccak keccak{};
    const crypto::Secp256k1Recovery recovery{};
    const auto review = reviewed(constraints, observed, keccak,
                                 constraints.authorization.requirement.maximumAmount);
    if (!review) {
        return 2;
    }
    const auto approved = approval::ApprovedAuthorization::approve(
        *review, observed, constraints, approval::Decision::Approve);
    const auto signature = crypto::Signature::fromCompact(compact, 0);
    if (!approved || !signature) {
        return 3;
    }
    const auto verified = verification::VerifiedAuthorization::verify(
        *approved, observed, constraints, *signature, keccak, recovery);
    if (!verified) {
        return 4;
    }
    if (scenario == "preflight") {
        return 0;
    }
    const auto tx = core::Hash256::fromHex(transaction);
    if (!tx || (scenario != "matched" && scenario != "reverted")) {
        return 8;
    }
    const auto& requirement = constraints.authorization.requirement;
    const auto receipt = settlement::decodeReceipt(receiptJson, blockJson,
        requirement.chainId, *tx, requirement.asset);
    if (!receipt || !*receipt) {
        return 5;
    }
    const auto success = scenario == "matched";
    const wire::SettlementReport report{
        .status = success ? wire::SettlementStatus::ReportedSuccess
                          : wire::SettlementStatus::ReportedFailure,
        .chainId = requirement.chainId, .transaction = *tx,
        .payer = constraints.authorization.expectedPayer,
        .amount = requirement.maximumAmount};
    // Conservative fixture-only head view: the known earlier reviewed block
    // bounds both safe and finalized. This is not a Base consensus claim.
    const finality::BlockPosition earlier{requirement.chainId, height, *blockHash};
    const finality::Heads heads{(**receipt).block, earlier, earlier};
    const auto result = settlement::reconcile(*verified, report, (**receipt).view(), heads);
    if (!result || result->transaction != *tx || result->block != (**receipt).block ||
        result->evidence != (success ? settlement::EvidenceStatus::Matched
                                     : settlement::EvidenceStatus::Reverted)) {
        return 6;
    }
    return result->finality == finality::Status::Unsafe ? 0 : 7;
}

}

int main(int argc, char** argv)
{
    return argc == 7 ? run(argv[1], argv[2], argv[3], argv[4], argv[5], argv[6]) : 2;
}
