module;

#include <algorithm>
#include <charconv>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>
#include <variant>

module onchain.payment.x402.settlement;

import onchain.core;
import onchain.encoding.json;
import onchain.evm.events;
import onchain.base.finality;
import onchain.payment.x402;
import onchain.payment.x402.authorization;
import onchain.payment.x402.approval;
import onchain.payment.x402.verification;
import onchain.payment.x402.json;

namespace onchain::payment::x402::settlement {

namespace {

namespace tree = encoding::json;
using tree::Kind;
using tree::Node;

auto text(const Node& node, std::string_view key) -> std::optional<std::string_view>
{
    const auto* value = tree::field(node, key);
    if (!value || value->kind != Kind::String) {
        return std::nullopt;
    }
    return value->text;
}

auto quantity(const Node& node, std::string_view key) -> std::optional<std::uint64_t>
{
    const auto value = text(node, key);
    if (!value || !core::UInt256::fromQuantity(*value)) {
        return std::nullopt;
    }
    std::uint64_t number{};
    const auto* end = value->data() + value->size();
    const auto [ptr, error] = std::from_chars(value->data() + 2, end, number, 16);
    if (error != std::errc{} || ptr != end) {
        return std::nullopt;
    }
    return number;
}

auto hash(const Node& node, std::string_view key) -> std::optional<core::Hash256>
{
    const auto value = text(node, key);
    if (!value) {
        return std::nullopt;
    }
    const auto parsed = core::Hash256::fromHex(*value);
    return parsed ? std::optional{*parsed} : std::nullopt;
}

auto addressWord(const core::Hash256& word) -> std::optional<core::Address>
{
    const auto bytes = word.bytes();
    if (!std::ranges::all_of(std::span{bytes}.first(12), [](auto byte) { return byte == 0; })) {
        return std::nullopt;
    }
    core::Address::Bytes address{};
    std::ranges::copy(std::span{bytes}.subspan(12), address.begin());
    return core::Address{address};
}

bool hexData(std::string_view value)
{
    return value.starts_with("0x") && value.size() % 2 == 0 &&
           std::ranges::all_of(value.substr(2), [](char c) {
               return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') ||
                      (c >= 'A' && c <= 'F');
           });
}

}

auto ReceiptObservation::view() const & noexcept -> Receipt
{
    return {block, transaction, blockUnixSeconds, succeeded, events};
}

auto decodeReceipt(
    std::string_view receiptJson, std::string_view blockJson,
    const core::UInt256& chainId, const core::Hash256& expectedTransaction,
    const core::Address& token)
    -> std::expected<std::optional<ReceiptObservation>, DecodeFailure>
{
    constexpr core::Hash256 zeroHash{core::Hash256::Bytes{}};
    constexpr core::Address zeroAddress{core::Address::Bytes{}};
    if ((chainId != *core::UInt256::fromDecimal("8453") &&
         chainId != *core::UInt256::fromDecimal("84532")) ||
        expectedTransaction == zeroHash || token == zeroAddress) {
        return std::unexpected{DecodeFailure{DecodeError::InvalidExpectation}};
    }
    const auto receipt = tree::parse(receiptJson);
    if (!receipt) {
        return std::unexpected{DecodeFailure{receipt.error()}};
    }
    if (receipt->kind == Kind::Null) {
        return std::nullopt;
    }
    const auto tx = hash(*receipt, "transactionHash");
    const auto blockHash = hash(*receipt, "blockHash");
    const auto number = quantity(*receipt, "blockNumber");
    const auto status = quantity(*receipt, "status");
    const auto* logs = tree::field(*receipt, "logs");
    if (!tx || !blockHash || *blockHash == zeroHash || !number || !status ||
        *status > 1 || !logs || logs->kind != Kind::Array ||
        (*status == 0 && !logs->children.empty())) {
        return std::unexpected{DecodeFailure{DecodeError::InvalidReceipt}};
    }
    if (*tx != expectedTransaction) {
        return std::unexpected{DecodeFailure{DecodeError::IdentityMismatch}};
    }
    if (logs->children.size() > maximumObservations) {
        return std::unexpected{DecodeFailure{DecodeError::LogLimit}};
    }
    const auto block = tree::parse(blockJson);
    if (!block) {
        return std::unexpected{DecodeFailure{block.error()}};
    }
    const auto independentHash = hash(*block, "hash");
    const auto independentNumber = quantity(*block, "number");
    const auto timestamp = quantity(*block, "timestamp");
    if (!independentHash || *independentHash == zeroHash || !independentNumber ||
        !timestamp || *timestamp == 0) {
        return std::unexpected{DecodeFailure{DecodeError::InvalidBlock}};
    }
    if (*blockHash != *independentHash || *number != *independentNumber) {
        return std::unexpected{DecodeFailure{DecodeError::IdentityMismatch}};
    }
    ReceiptObservation result{{chainId, *number, *blockHash}, *tx, *timestamp, *status == 1, {}};
    result.events.reserve(logs->children.size());
    const auto transferTopic = *core::Hash256::fromHex(
        "0xddf252ad1be2c89b69c2b068fc378daa952ba7f163c4a11628f55a4df523b3ef");
    const auto usedTopic = *core::Hash256::fromHex(
        "0x98de503528ee59b575ef0c0a2576a82497bfc029a5685b209e9ec333479b10a5");
    std::optional<std::uint64_t> previous;
    for (const auto& log : logs->children) {
        const auto emitterText = text(log, "address");
        const auto emitter = core::Address::fromHex(emitterText.value_or(std::string_view{}));
        const auto logTx = hash(log, "transactionHash");
        const auto logBlock = hash(log, "blockHash");
        const auto height = quantity(log, "blockNumber");
        const auto index = quantity(log, "logIndex");
        const auto* removed = tree::field(log, "removed");
        const auto* topics = tree::field(log, "topics");
        const auto data = text(log, "data");
        if (!emitter || *emitter == zeroAddress || !logTx || *logTx != *tx ||
            !logBlock || *logBlock != *blockHash || !height || *height != *number ||
            !index || (previous && *index <= *previous) ||
            (removed && (removed->kind != Kind::Bool || removed->text != "false")) ||
            !topics || topics->kind != Kind::Array || topics->children.size() > 4 ||
            !data || !hexData(*data)) {
            return std::unexpected{DecodeFailure{DecodeError::InvalidLog}};
        }
        previous = *index;
        std::vector<core::Hash256> words;
        words.reserve(topics->children.size());
        for (const auto& topic : topics->children) {
            if (topic.kind != Kind::String) {
                return std::unexpected{DecodeFailure{DecodeError::InvalidLog}};
            }
            const auto word = core::Hash256::fromHex(topic.text);
            if (!word) {
                return std::unexpected{DecodeFailure{DecodeError::InvalidLog}};
            }
            words.push_back(*word);
        }
        if (*emitter != token || words.empty() ||
            (words.front() != transferTopic && words.front() != usedTopic)) {
            continue;
        }
        if (words.size() != 3) {
            return std::unexpected{DecodeFailure{DecodeError::InvalidEvent}};
        }
        const auto from = addressWord(words[1]);
        if (!from) {
            return std::unexpected{DecodeFailure{DecodeError::InvalidEvent}};
        }
        const evm::events::LogPosition position{result.block, *tx, *index};
        if (words.front() == transferTopic) {
            const auto to = addressWord(words[2]);
            const auto amount = core::Hash256::fromHex(*data);
            if (!to || !amount) {
                return std::unexpected{DecodeFailure{DecodeError::InvalidEvent}};
            }
            result.events.push_back({position, *emitter, Transfer{*from, *to, core::UInt256{amount->bytes()}}});
        } else {
            if (*data != "0x") {
                return std::unexpected{DecodeFailure{DecodeError::InvalidEvent}};
            }
            result.events.push_back({position, *emitter, AuthorizationUsed{*from, words[2]}});
        }
    }
    return result;
}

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
