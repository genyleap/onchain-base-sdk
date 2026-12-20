#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

import onchain.core;
import onchain.rpc.codec;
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
namespace codec = onchain::rpc::codec;

auto hash(std::uint8_t value) -> core::Hash256
{
    core::Hash256::Bytes bytes{};
    bytes.fill(value);
    return core::Hash256{bytes};
}

// Synthetic provider for testing the approval contract only.
class Provider final : public crypto::KeccakProvider {
public:
    auto digest(std::span<const std::byte>) const -> std::expected<core::Hash256, crypto::Error> override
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
    return {
        .authorization = {.requirement = {.chainId = *core::UInt256::fromDecimal("84532"),
                              .asset = *core::Address::fromHex("0x0000000000000000000000000000000000000011"),
                              .recipient =
                                  *core::Address::fromHex("0x0000000000000000000000000000000000000022"),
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
    return auth::PreparedAuthorization::capture({.chainId = r.chainId,
                                                    .asset = r.asset,
                                                    .recipient = r.recipient,
                                                    .amount = r.maximumAmount,
                                                    .maxTimeoutSeconds = r.maximumTimeoutSeconds,
                                                    .resource = std::string{r.resource},
                                                    .domainName = std::string{r.domainName},
                                                    .domainVersion = std::string{r.domainVersion}},
        {.payer = p.expectedPayer, .nonce = hash(1), .validAfter = 980, .validBefore = 1060}, p);
}

auto observation() -> approval::Observation
{
    const auto p = policy().authorization;
    return {.chainId = p.requirement.chainId,
        .blockNumber = 42,
        .blockHash = hash(2),
        .blockUnixSeconds = 998,
        .asset = p.requirement.asset,
        .payer = p.expectedPayer,
        .nonce = hash(1),
        .domainSeparator = hash(7),
        .nonceState = approval::NonceState::Unused};
}

class VerificationHash final : public crypto::KeccakProvider {
public:
    auto digest(std::span<const std::byte> bytes) const -> std::expected<core::Hash256, crypto::Error> override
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
    auto recover(const core::Hash256& value,
        const crypto::Signature& signature) const -> std::expected<crypto::PublicKey, crypto::Error> override
    {
        ++calls;
        if (fail || value != hash(7) || signature.parity() != 1 || signature.bytes()[31] != 1 ||
            signature.bytes()[63] != 2) {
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
    const auto approved =
        approval::ApprovedAuthorization::approve(*review, observed, constraints, approval::Decision::Approve);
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
    const finality::Heads heads{{requirement.chainId, 46, hash(6)}, {requirement.chainId, 45, hash(5)}, block};
    const wire::SettlementReport report{.status = wire::SettlementStatus::ReportedSuccess,
        .chainId = requirement.chainId,
        .transaction = tx,
        .payer = fields.payer,
        .amount = requirement.amount};
    std::array logs{settlement::Event{{block, tx, 0}, requirement.asset,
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
        result->finality != finality::Status::Finalized || result->chainId != requirement.chainId ||
        result->transaction != tx || result->block != block) {
        return 5;
    }
    if (scenario == "states") {
        const auto absent = reconcile(report, std::nullopt);
        if (!absent || absent->evidence != settlement::EvidenceStatus::Unobserved ||
            absent->finality != finality::Status::Unknown || absent->block || absent->transaction != tx ||
            absent->chainId != requirement.chainId) {
            return 6;
        }
        auto observedReceipt = receipt;
        observedReceipt.events = {};
        observedReceipt.succeeded = false;
        const auto reverted = reconcile(report, observedReceipt);
        if (!reverted || reverted->evidence != settlement::EvidenceStatus::Reverted ||
            reverted->reported != wire::SettlementStatus::ReportedSuccess || reverted->transaction != tx ||
            reverted->block != block) {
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
        if (!contradicted || contradicted->evidence != settlement::EvidenceStatus::Matched ||
            contradicted->reported != wire::SettlementStatus::ReportedFailure ||
            contradicted->transaction != tx || contradicted->block != block) {
            return 9;
        }
        failedReport.transaction.reset();
        const auto noIdentity = reconcile(failedReport, std::nullopt);
        return noIdentity && !noIdentity->transaction && !noIdentity->block &&
                       noIdentity->chainId == requirement.chainId
                   ? 0
                   : 18;
    }
    if (scenario == "identity") {
        const auto rejects = [&](const wire::SettlementReport& remote, const settlement::Receipt& evidence,
                                 settlement::Error error) {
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
        const auto fork = settlement::reconcile(
            *verified, report, receipt, view, events::BlockPosition{requirement.chainId, 43, hash(9)});
        return unknown && unknown->finality == finality::Status::Unknown && safe &&
                       safe->finality == finality::Status::Safe && fork &&
                       fork->finality == finality::Status::Noncanonical &&
                       fork->evidence == settlement::EvidenceStatus::Matched && fork->block == block &&
                       fork->transaction == tx
                   ? 0
                   : 16;
    }
    if (scenario == "bounds") {
        const auto rejects = [&](const settlement::Receipt& evidence, settlement::Error error) {
            const auto invalid = reconcile(report, evidence);
            return !invalid && invalid.error() == settlement::Failure{error};
        };
        const auto otherToken = *core::Address::fromHex("0x0000000000000000000000000000000000000044");
        std::vector<settlement::Event> batch(settlement::maximumObservations + 1, logs[1]);
        batch[0] = logs[0];
        batch[1] = logs[1];
        for (std::size_t i{2}; i < batch.size(); ++i) {
            batch[i] = {{block, tx, i}, otherToken, logs[1].value};
        }
        auto bounded = receipt;
        bounded.events = std::span{batch}.first(settlement::maximumObservations);
        const auto atLimit = reconcile(report, bounded);
        if (!atLimit || atLimit->evidence != settlement::EvidenceStatus::Matched || atLimit->block != block ||
            atLimit->transaction != tx) {
            return 19;
        }
        bounded.events = batch;
        if (!rejects(bounded, settlement::Error::EventLimit)) {
            return 20;
        }
        bounded.events = std::span{batch}.first(3);
        batch[2].emitter = requirement.asset;
        if (!rejects(bounded, settlement::Error::AmbiguousEvents)) {
            return 21;
        }
        batch[2].value = logs[0].value;
        if (!rejects(bounded, settlement::Error::AmbiguousEvents)) {
            return 22;
        }
        batch[2].emitter = otherToken;
        batch[2].position.transactionHash = hash(9);
        if (!rejects(bounded, settlement::Error::InvalidEvent)) {
            return 23;
        }
        batch[2].position.transactionHash = tx;
        batch[2].position.block.hash = hash(9);
        if (!rejects(bounded, settlement::Error::InvalidEvent)) {
            return 24;
        }
        batch[2].position.block = block;
        batch[2].emitter = core::Address{core::Address::Bytes{}};
        return rejects(bounded, settlement::Error::InvalidEvent) ? 0 : 25;
    }

    if (scenario == "decoder" || scenario == "decoder-invalid" || scenario == "decoder-bounds" ||
        scenario == "rpc-correlation") {
        const std::string_view receiptJson{
            R"({"transactionHash":"0x0404040404040404040404040404040404040404040404040404040404040404","blockHash":"0x0303030303030303030303030303030303030303030303030303030303030303","blockNumber":"0x2b","status":"0x1","logs":[{"address":"0x0000000000000000000000000000000000000011","transactionHash":"0x0404040404040404040404040404040404040404040404040404040404040404","blockHash":"0x0303030303030303030303030303030303030303030303030303030303030303","blockNumber":"0x2b","removed":false,"logIndex":"0x0","topics":["0x98de503528ee59b575ef0c0a2576a82497bfc029a5685b209e9ec333479b10a5","0x0000000000000000000000000000000000000000000000000000000000000033","0x0101010101010101010101010101010101010101010101010101010101010101"],"data":"0x"},{"address":"0x0000000000000000000000000000000000000011","transactionHash":"0x0404040404040404040404040404040404040404040404040404040404040404","blockHash":"0x0303030303030303030303030303030303030303030303030303030303030303","blockNumber":"0x2b","removed":false,"logIndex":"0x1","topics":["0xddf252ad1be2c89b69c2b068fc378daa952ba7f163c4a11628f55a4df523b3ef","0x0000000000000000000000000000000000000000000000000000000000000033","0x0000000000000000000000000000000000000000000000000000000000000022"],"data":"0x0000000000000000000000000000000000000000000000000000000000000064"}]})"};
        const std::string_view blockJson{
            R"({"hash":"0x0303030303030303030303030303030303030303030303030303030303030303","number":"0x2b","timestamp":"0x3e9"})"};
        const auto decode = [&](std::string_view raw, std::string_view header) {
            return settlement::decodeReceipt(raw, header, requirement.chainId, tx, requirement.asset);
        };
        auto raw = std::string{receiptJson};
        const auto decoded = decode(raw, blockJson);
        raw.clear();
        if (!decoded || !*decoded || (**decoded).events.size() != 2 || (**decoded).blockUnixSeconds != 1001 ||
            (**decoded).transaction != tx || (**decoded).block != block) {
            return 26;
        }
        const auto matched = reconcile(report, (**decoded).view());
        if (!matched || matched->evidence != settlement::EvidenceStatus::Matched ||
            matched->finality != finality::Status::Finalized) {
            return 27;
        }
        if (scenario == "decoder") {
            const auto absent = decode(" null ", "not JSON");
            if (!absent || *absent) {
                return 28;
            }
            const auto reverted = decode(
                R"({"transactionHash":"0x0404040404040404040404040404040404040404040404040404040404040404","blockHash":"0x0303030303030303030303030303030303030303030303030303030303030303","blockNumber":"0x2b","status":"0x0","logs":[]})",
                blockJson);
            return reverted && *reverted && !(**reverted).succeeded && (**reverted).events.empty() ? 0 : 29;
        }
        const auto replace = [](std::string_view input, std::string_view before, std::string_view after) {
            std::string changed{input};
            const auto pos = changed.find(before);
            if (pos != std::string::npos) {
                changed.replace(pos, before.size(), after);
            }
            return changed;
        };
        const auto rejects = [&](std::string_view raw, std::string_view header,
                                 settlement::DecodeError error) {
            const auto invalid = decode(raw, header);
            return !invalid && invalid.error() == settlement::DecodeFailure{error};
        };
        if (scenario == "rpc-correlation") {
            const auto envelope = [](std::string_view id, std::string_view result) {
                return std::string{R"({"jsonrpc":"2.0","id":")"} + std::string{id} + R"(","result":)" +
                       std::string{result} + "}";
            };
            const auto received = codec::decodeResponse({11}, envelope("11", receiptJson));
            const auto header = codec::decodeResponse({12}, envelope("12", blockJson));
            if (!received || !header || !std::holds_alternative<codec::Success>(*received) ||
                !std::holds_alternative<codec::Success>(*header)) {
                return 31;
            }
            const auto observed =
                decode(std::get<codec::Success>(*received).json, std::get<codec::Success>(*header).json);
            if (!observed || !*observed) {
                return 32;
            }
            const auto reconciled = reconcile(report, (**observed).view());
            if (!reconciled || reconciled->evidence != settlement::EvidenceStatus::Matched ||
                reconciled->finality != finality::Status::Finalized) {
                return 33;
            }
            const auto wrongId = codec::decodeResponse({11}, envelope("12", receiptJson));
            const auto remoteError = codec::decodeResponse(
                {11}, R"({"jsonrpc":"2.0","id":"11","error":{"code":-32000,"message":"fixture error"}})");
            const auto missing = codec::decodeResponse({11}, envelope("11", "null"));
            if (wrongId || wrongId.error() != codec::Error::CorrelationMismatch || !remoteError ||
                !std::holds_alternative<codec::RemoteError>(*remoteError) || !missing ||
                !std::holds_alternative<codec::Success>(*missing)) {
                return 34;
            }
            const auto unobserved = decode(std::get<codec::Success>(*missing).json, "");
            return unobserved && !*unobserved ? 0 : 35;
        }
        if (scenario == "decoder-bounds") {
            const auto token = requirement.asset.toHex();
            const auto other = core::Address::fromHex("0x0000000000000000000000000000000000000044")->toHex();
            const auto makeLog = [&](std::size_t index, std::string_view emitter) {
                return std::string{R"({"address":")"} + std::string{emitter} + R"(","transactionHash":")" +
                       tx.toHex() + R"(","blockHash":")" + block.hash.toHex() +
                       R"(","blockNumber":"0x2b","logIndex":")" +
                       core::UInt256::fromDecimal(std::to_string(index))->toQuantity() +
                       R"(","topics":[],"data":"0x"})";
            };
            // Preserve both selected-token observations. Unrelated and unknown
            // events count toward the raw receipt budget even if filtered out.
            auto batch = std::string{receiptJson.substr(0, receiptJson.size() - 2)};
            for (std::size_t i{2}; i < settlement::maximumObservations; ++i) {
                batch += ",";
                batch += makeLog(i, i % 2 == 0 ? other : token);
            }
            const auto atLimit = decode(batch + "]}", blockJson);
            if (!atLimit || !*atLimit || (**atLimit).events.size() != 2) {
                return 36;
            }
            const auto bounded = reconcile(report, (**atLimit).view());
            if (!bounded || bounded->evidence != settlement::EvidenceStatus::Matched) {
                return 37;
            }
            if (!rejects(batch + "," + makeLog(settlement::maximumObservations, other) + "]}", blockJson,
                    settlement::DecodeError::LogLimit)) {
                return 38;
            }
            const auto ignored = decode(replace(receiptJson, token, other), blockJson);
            if (!ignored || !*ignored || (**ignored).events.size() != 1) {
                return 39;
            }
            const auto incomplete = reconcile(report, (**ignored).view());
            if (!incomplete || incomplete->evidence != settlement::EvidenceStatus::Incomplete) {
                return 40;
            }
            const auto unrelated = makeLog(2, other);
            const auto tail = std::string{receiptJson.substr(0, receiptJson.size() - 2)} + ",";
            if (!rejects(tail + replace(unrelated, tx.toHex(), hash(9).toHex()) + "]}", blockJson,
                    settlement::DecodeError::InvalidLog) ||
                !rejects(tail + replace(unrelated, block.hash.toHex(), hash(9).toHex()) + "]}", blockJson,
                    settlement::DecodeError::InvalidLog) ||
                !rejects(tail + replace(unrelated, R"("data":"0x")", R"("data":"0xz1")") + "]}", blockJson,
                    settlement::DecodeError::InvalidLog) ||
                !rejects(tail + replace(unrelated, R"("topics":[])", R"("topics":[false])") + "]}", blockJson,
                    settlement::DecodeError::InvalidLog) ||
                !rejects(
                    tail + replace(unrelated, R"("logIndex":"0x2")", R"("logIndex":"0x10000000000000000")") +
                        "]}",
                    blockJson, settlement::DecodeError::InvalidLog)) {
                return 41;
            }
            const auto invalidExpectation =
                settlement::decodeReceipt("null", "", core::UInt256{}, tx, requirement.asset);
            return !invalidExpectation &&
                           invalidExpectation.error() ==
                               settlement::DecodeFailure{settlement::DecodeError::InvalidExpectation}
                       ? 0
                       : 42;
        }
        if (!rejects(
                receiptJson, replace(blockJson, "0x2b", "0x2c"), settlement::DecodeError::IdentityMismatch) ||
            !rejects(
                receiptJson, replace(blockJson, "0x3e9", "0x03e9"), settlement::DecodeError::InvalidBlock) ||
            !rejects(replace(receiptJson, R"("status":"0x1")", R"("status":"0x0")"), blockJson,
                settlement::DecodeError::InvalidReceipt) ||
            !rejects(replace(receiptJson, R"("removed":false)", R"("removed":true)"), blockJson,
                settlement::DecodeError::InvalidLog) ||
            !rejects(replace(receiptJson, R"("logIndex":"0x1")", R"("logIndex":"0x0")"), blockJson,
                settlement::DecodeError::InvalidLog) ||
            !rejects(replace(receiptJson, "0x0000000000000000000000000000000000000000000000000000000000000033",
                         "0x1000000000000000000000000000000000000000000000000000000000000033"),
                blockJson, settlement::DecodeError::InvalidEvent) ||
            !rejects(replace(receiptJson,
                         "0x0000000000000000000000000000000000000000000000000000000000000064", "0x64"),
                blockJson, settlement::DecodeError::InvalidEvent) ||
            !rejects(replace(receiptJson, R"("data":"0x")", R"("data":"0x00")"), blockJson,
                settlement::DecodeError::InvalidEvent) ||
            decode(replace(receiptJson, R"("status":"0x1")", R"("status":"0x1","status":"0x1")"), blockJson)) {
            return 30;
        }
        return 0;
    }
    return 17;
}

}

int main(int argc, char** argv)
{
    return argc == 2 ? run(argv[1]) : 2;
}
