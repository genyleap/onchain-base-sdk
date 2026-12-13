#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <variant>

import onchain.core;
import onchain.crypto;
import onchain.payment.x402;
import onchain.payment.x402.authorization;
import onchain.payment.x402.digest;
import onchain.payment.x402.approval;
import onchain.payment.x402.verification;
import onchain.payment.x402.settlement;
import onchain.evm.events;
import onchain.base.finality;
import onchain.payment.x402.json;

namespace {

namespace core = onchain::core;
namespace crypto = onchain::crypto;
namespace x402 = onchain::payment::x402;
namespace auth = x402::authorization;
namespace approval = x402::approval;
namespace verification = x402::verification;
namespace settlement = x402::settlement;
namespace finality = onchain::base::finality;
namespace events = onchain::evm::events;
namespace wire = x402::json;

auto hash(std::uint8_t value) -> core::Hash256
{
    core::Hash256::Bytes bytes{};
    bytes.fill(value);
    return core::Hash256{bytes};
}

// Synthetic provider for testing the approval contract only.
class Provider final : public crypto::KeccakProvider {
public:
    auto digest(std::span<const std::byte>) const
        -> std::expected<core::Hash256, crypto::Error> override
    {
        ++calls;
        if (fail) {
            return std::unexpected{crypto::Error::ProviderFailure};
        }
        return hash(7);
    }

    mutable std::size_t calls{};
    bool fail{};
};

auto policy() -> approval::Policy
{
    return {.authorization = {
        .requirement = {
            .chainId = *core::UInt256::fromDecimal("84532"),
            .asset = *core::Address::fromHex("0x0000000000000000000000000000000000000011"),
            .recipient = *core::Address::fromHex("0x0000000000000000000000000000000000000022"),
            .maximumAmount = *core::UInt256::fromDecimal("100"),
            .maximumTimeoutSeconds = 60,
            .resource = "https://example.invalid/fixture",
            .domainName = "Fixture",
            .domainVersion = "1"},
        .expectedPayer = *core::Address::fromHex("0x0000000000000000000000000000000000000033"),
        .nowUnixSeconds = 1000,
        .maximumBackdateSeconds = 40},
        .maximumObservationAgeSeconds = 10};
}

auto prepared() -> std::expected<auth::PreparedAuthorization, auth::Failure>
{
    const auto p = policy().authorization;
    const auto& r = p.requirement;
    return auth::PreparedAuthorization::capture({
        .chainId = r.chainId, .asset = r.asset, .recipient = r.recipient,
        .amount = r.maximumAmount, .maxTimeoutSeconds = r.maximumTimeoutSeconds,
        .resource = std::string{r.resource}, .domainName = std::string{r.domainName},
        .domainVersion = std::string{r.domainVersion}}, {
        .payer = p.expectedPayer, .nonce = hash(1),
        .validAfter = 980, .validBefore = 1060}, p);
}

auto observation() -> approval::Observation
{
    const auto p = policy().authorization;
    return {.chainId = p.requirement.chainId,
            .blockNumber = 42, .blockHash = hash(2), .blockUnixSeconds = 998,
            .asset = p.requirement.asset, .payer = p.expectedPayer,
            .nonce = hash(1), .domainSeparator = hash(7),
            .nonceState = approval::NonceState::Unused};
}

class VerificationHash final : public crypto::KeccakProvider {
public:
    auto digest(std::span<const std::byte> bytes) const
        -> std::expected<core::Hash256, crypto::Error> override
    {
        ++calls;
        if (calls == failAt) {
            return std::unexpected{crypto::Error::ProviderFailure};
        }
        if (bytes.size() == 64) {
            core::Hash256::Bytes addressHash{};
            addressHash.back() = wrongPayer ? 0x34 : 0x33;
            return core::Hash256{addressHash};
        }
        return hash(wrongDigest ? 8 : 7);
    }

    mutable std::size_t calls{};
    std::size_t failAt{};
    bool wrongPayer{};
    bool wrongDigest{};
};

class Recovery final : public crypto::RecoveryProvider {
public:
    auto recover(const core::Hash256& value, const crypto::Signature& signature) const
        -> std::expected<crypto::PublicKey, crypto::Error> override
    {
        ++calls;
        if (fail || value != hash(7) || signature.parity() != 1 ||
            signature.bytes()[31] != 1 || signature.bytes()[63] != 2) {
            return std::unexpected{crypto::Error::InvalidSignature};
        }
        // Test double only; not a curve-validated key.
        crypto::PublicKey::Bytes key{};
        key.front() = 4;
        return crypto::PublicKey::fromUncompressed(key);
    }

    mutable std::size_t calls{};
    bool fail{};
};


int run(std::string_view scenario)
{
    const auto input = prepared();
    const auto constraints = policy();
    const auto observed = observation();
    const Provider provider;
    if (!input) {
        return 1;
    }
    const auto review = approval::Review::capture(*input, observed, constraints, provider);
    if (!review) {
        return 2;
    }
    const auto approved = approval::ApprovedAuthorization::approve(
        *review, observed, constraints, approval::Decision::Approve);
    crypto::Signature::Bytes compact{};
    compact[31] = 1;
    compact[63] = 2;
    const auto signature = crypto::Signature::fromCompact(compact, 1);
    if (!approved || !signature) {
        return 3;
    }
    const VerificationHash keccak;
    const Recovery recovery;
    const auto verified = verification::VerifiedAuthorization::verify(
        *approved, observed, constraints, *signature, keccak, recovery);
    if (!verified) {
        return 4;
    }
    const auto requirement = input->requirement();
    const auto fields = input->fields();
    const auto block = events::BlockPosition{requirement.chainId, 43, hash(3)};
    const auto tx = hash(4);
    const finality::Heads heads{
        {requirement.chainId, 46, hash(6)},
        {requirement.chainId, 45, hash(5)},
        block};
    const wire::SettlementReport report{
        .status = wire::SettlementStatus::ReportedSuccess,
        .chainId = requirement.chainId,
        .transaction = tx, .payer = fields.payer, .amount = requirement.amount};
    std::array logs{
        settlement::Event{{block, tx, 0}, requirement.asset,
                          settlement::AuthorizationUsed{fields.payer, fields.nonce}},
        settlement::Event{{block, tx, 1}, requirement.asset,
                          settlement::Transfer{fields.payer, requirement.recipient, requirement.amount}}};
    const settlement::Receipt receipt{block, tx, 1001, true, logs};
    const auto reconcile = [&](const wire::SettlementReport& remote,
                               const std::optional<settlement::Receipt>& evidence) {
        return settlement::reconcile(*verified, remote, evidence, heads);
    };
    const auto result = reconcile(report, receipt);
    if (!result || result->evidence != settlement::EvidenceStatus::Matched ||
        result->finality != finality::Status::Finalized) {
        return 5;
    }
    if (scenario == "states") {
        const auto absent = reconcile(report, std::nullopt);
        if (!absent || absent->evidence != settlement::EvidenceStatus::Unobserved ||
            absent->finality != finality::Status::Unknown) {
            return 6;
        }
        auto observedReceipt = receipt;
        observedReceipt.events = {};
        observedReceipt.succeeded = false;
        const auto reverted = reconcile(report, observedReceipt);
        if (!reverted || reverted->evidence != settlement::EvidenceStatus::Reverted ||
            reverted->reported != wire::SettlementStatus::ReportedSuccess) {
            return 7;
        }
        observedReceipt.succeeded = true;
        observedReceipt.events = std::span{logs}.first(1);
        const auto incomplete = reconcile(report, observedReceipt);
        if (!incomplete || incomplete->evidence != settlement::EvidenceStatus::Incomplete) {
            return 8;
        }
        auto failedReport = report;
        failedReport.status = wire::SettlementStatus::ReportedFailure;
        const auto contradicted = reconcile(failedReport, receipt);
        return contradicted && contradicted->evidence == settlement::EvidenceStatus::Matched &&
            contradicted->reported == wire::SettlementStatus::ReportedFailure ? 0 : 9;
    }
    if (scenario == "identity") {
        const auto rejects = [&](const wire::SettlementReport& remote,
                                 const settlement::Receipt& evidence, settlement::Error error) {
            const auto invalid = reconcile(remote, evidence);
            return !invalid && invalid.error() == settlement::Failure{error};
        };
        auto changed = receipt;
        changed.transaction = hash(8);
        if (!rejects(report, changed, settlement::Error::ReceiptMismatch)) {
            return 10;
        }
        changed = receipt;
        changed.blockUnixSeconds = fields.validBefore;
        if (!rejects(report, changed, settlement::Error::InvalidReceipt)) {
            return 11;
        }
        auto badReport = report;
        badReport.amount = core::UInt256{};
        if (!rejects(badReport, receipt, settlement::Error::ReportMismatch)) {
            return 12;
        }
        logs[1].position.logIndex = 0;
        if (!rejects(report, receipt, settlement::Error::InvalidEvent)) {
            return 13;
        }
        logs[1].position.logIndex = 1;
        std::get<settlement::Transfer>(logs[1].value).amount = core::UInt256{};
        if (!rejects(report, receipt, settlement::Error::TransferMismatch)) {
            return 14;
        }
        std::get<settlement::Transfer>(logs[1].value).amount = requirement.amount;
        std::get<settlement::AuthorizationUsed>(logs[0].value).nonce = hash(8);
        return rejects(report, receipt, settlement::Error::AuthorizationMismatch) ? 0 : 15;
    }
    if (scenario == "finality") {
        auto view = heads;
        view.finalized = {requirement.chainId, 42, hash(2)};
        const auto unknown = settlement::reconcile(*verified, report, receipt, view);
        const auto safe = settlement::reconcile(*verified, report, receipt, view, block);
        const auto fork = settlement::reconcile(*verified, report, receipt, view,
            events::BlockPosition{requirement.chainId, 43, hash(9)});
        return unknown && unknown->finality == finality::Status::Unknown &&
            safe && safe->finality == finality::Status::Safe &&
            fork && fork->finality == finality::Status::Noncanonical &&
            fork->evidence == settlement::EvidenceStatus::Matched ? 0 : 16;
    }
    return 17;
}

}

int main(int argc, char** argv)
{
    return argc == 2 ? run(argv[1]) : 2;
}
