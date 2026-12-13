module;

#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <variant>

module onchain.payment.x402.settlement;

import onchain.core;
import onchain.evm.events;
import onchain.base.finality;
import onchain.payment.x402;
import onchain.payment.x402.authorization;
import onchain.payment.x402.approval;
import onchain.payment.x402.verification;
import onchain.payment.x402.json;

namespace onchain::payment::x402::settlement {

auto reconcile(
    const verification::VerifiedAuthorization& verified,
    const json::SettlementReport& report, const std::optional<Receipt>& receipt,
    const base::finality::Heads& heads,
    const std::optional<evm::events::BlockPosition>& canonicalAtHeight)
    -> std::expected<Result, Failure>
{
    constexpr core::Hash256 zeroHash{core::Hash256::Bytes{}};
    constexpr core::Address zeroAddress{core::Address::Bytes{}};
    const auto review = verified.approved().review();
    const auto prepared = review.prepared();
    const auto requirement = prepared.requirement();
    const auto fields = prepared.fields();
    const auto observed = review.observation();

    if (report.chainId != requirement.chainId ||
        (report.payer && *report.payer != fields.payer) ||
        (report.amount && *report.amount != requirement.amount) ||
        (report.transaction && *report.transaction == zeroHash) ||
        (report.status != json::SettlementStatus::ReportedFailure &&
         report.status != json::SettlementStatus::ReportedSuccess &&
         report.status != json::SettlementStatus::Pending) ||
        (report.status != json::SettlementStatus::ReportedFailure && !report.transaction)) {
        return std::unexpected{Failure{Error::ReportMismatch}};
    }
    Result result{.reported = report.status,
                  .chainId = requirement.chainId,
                  .transaction = report.transaction};
    if (!receipt) {
        return result;
    }
    if (!report.transaction || receipt->transaction != *report.transaction ||
        receipt->block.chainId != requirement.chainId) {
        return std::unexpected{Failure{Error::ReceiptMismatch}};
    }
    if (receipt->block.hash == zeroHash || receipt->block.number <= observed.blockNumber ||
        receipt->blockUnixSeconds < observed.blockUnixSeconds ||
        (!receipt->succeeded && !receipt->events.empty())) {
        return std::unexpected{Failure{Error::InvalidReceipt}};
    }
    if (receipt->events.size() > maximumObservations) {
        return std::unexpected{Failure{Error::EventLimit}};
    }
    const auto finality = base::finality::classify(heads, receipt->block, canonicalAtHeight);
    if (!finality) {
        return std::unexpected{Failure{finality.error()}};
    }
    result.block = receipt->block;
    result.finality = *finality;
    if (!receipt->succeeded) {
        result.evidence = EvidenceStatus::Reverted;
        return result;
    }
    if (receipt->blockUnixSeconds <= fields.validAfter ||
        receipt->blockUnixSeconds >= fields.validBefore) {
        return std::unexpected{Failure{Error::InvalidReceipt}};
    }
    std::optional<std::uint64_t> previous;
    bool transferSeen{};
    bool authorizationSeen{};
    for (const auto& event : receipt->events) {
        if (event.position.block != receipt->block ||
            event.position.transactionHash != receipt->transaction ||
            event.emitter == zeroAddress ||
            (previous && event.position.logIndex <= *previous) ||
            event.value.valueless_by_exception()) {
            return std::unexpected{Failure{Error::InvalidEvent}};
        }
        previous = event.position.logIndex;
        if (event.emitter != requirement.asset) {
            continue;
        }
        if (const auto* transfer = std::get_if<Transfer>(&event.value)) {
            if (transferSeen) {
                return std::unexpected{Failure{Error::AmbiguousEvents}};
            }
            if (transfer->from != fields.payer || transfer->to != requirement.recipient ||
                transfer->amount != requirement.amount) {
                return std::unexpected{Failure{Error::TransferMismatch}};
            }
            transferSeen = true;
        } else {
            if (authorizationSeen) {
                return std::unexpected{Failure{Error::AmbiguousEvents}};
            }
            const auto& used = std::get<AuthorizationUsed>(event.value);
            if (used.authorizer != fields.payer || used.nonce != fields.nonce) {
                return std::unexpected{Failure{Error::AuthorizationMismatch}};
            }
            authorizationSeen = true;
        }
    }
    result.evidence = transferSeen && authorizationSeen ? EvidenceStatus::Matched
                                                        : EvidenceStatus::Incomplete;
    return result;
}

}
