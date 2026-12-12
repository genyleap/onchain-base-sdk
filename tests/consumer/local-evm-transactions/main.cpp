#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <expected>
#include <memory>
#include <optional>
#include <print>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <variant>

import onchain.core;
import onchain.crypto;
import onchain.crypto.keccak;
import onchain.crypto.secp256k1;
import onchain.evm.events.rpc;
import onchain.evm.transaction;
import onchain.evm.transaction.signing;
import onchain.evm.transaction.journal;
import onchain.evm.transaction.rpc;
import onchain.rpc.client;
import onchain.rpc.codec;
import onchain.transport;

#include "../../support/local_evm_bridge.hpp"

namespace {

namespace core = onchain::core;
namespace crypto = onchain::crypto;
namespace tx = onchain::evm::transaction;
namespace signing = tx::signing;
namespace journal = tx::journal;
namespace lifecycle = tx::rpc;
namespace events = onchain::evm::events::rpc;
namespace rpc = onchain::rpc::client;
namespace codec = onchain::rpc::codec;
namespace transport = onchain::transport;
using onchain::test::local_evm::Bridge;
using onchain::test::local_evm::exchange;

constexpr std::array<std::uint8_t, 4> input{0x00, 0x12, 0xab, 0xff};

void require(bool condition, const char* message)
{
    if (!condition) {
        throw std::runtime_error{message};
    }
}

auto controls() -> transport::Options
{
    return {.deadline = transport::Clock::now() + std::chrono::seconds{20}};
}

auto query(rpc::Client& client, Bridge& bridge, std::string_view method, std::string_view params)
    -> codec::Success
{
    auto reply = std::make_shared<std::optional<rpc::Result>>();
    const auto accepted =
        client.submit(method, params, controls(), [reply](rpc::Result result) noexcept {
            reply->emplace(std::move(result));
        });
    require(accepted.has_value(), "RPC dispatch failed");
    bridge.poll();
    require(reply->has_value() && (**reply).has_value(), "RPC failed");
    const auto* success = std::get_if<codec::Success>(&***reply);
    require(success != nullptr, "Remote error");
    return *success;
}

auto latest(rpc::Client& client, Bridge& bridge, const core::UInt256& chain)
    -> signing::BlockObservation
{
    const auto reply = query(client, bridge, "eth_getBlockByNumber", R"(["latest",false])");
    const auto decoded = events::decodeHeader(chain, reply);
    require(decoded.has_value(), "Invalid latest header");
    return {chain, decoded->position.number, decoded->position.hash};
}

template <typename Session>
auto drive(Session& session, Bridge& bridge)
{
    for (unsigned step{}; step < 12; ++step) {
        auto result = session.advance();
        if (!result || *result) {
            return result;
        }
        bridge.poll();
    }
    throw std::runtime_error{"Session failed to terminate"};
}

class ExternalTestSigner final : public signing::Signer {
public:
    auto sign(const signing::ApprovedTransaction& approved)
        -> std::expected<crypto::Signature, signing::SignerError> override
    {
        ++m_calls;
        const auto reply = exchange("SIGN " + approved.prepared().signingDigest().value.toHex());
        if (!reply || reply->size() != 132 || !reply->starts_with("0x")) {
            return std::unexpected{signing::SignerError::Failed};
        }
        const auto r = core::Hash256::fromHex(reply->substr(0, 66));
        const auto s = core::Hash256::fromHex("0x" + reply->substr(66, 64));
        const auto suffix = reply->substr(130);
        if (!r || !s || (suffix != "1b" && suffix != "1c")) {
            return std::unexpected{signing::SignerError::Failed};
        }
        crypto::Signature::Bytes bytes{};
        std::ranges::copy(r->bytes(), bytes.begin());
        std::ranges::copy(s->bytes(), bytes.begin() + 32);
        const auto signature = crypto::Signature::fromCompact(
            bytes, suffix == "1b" ? std::uint8_t{0} : std::uint8_t{1});
        if (!signature) {
            return std::unexpected{signing::SignerError::Failed};
        }
        return *signature;
    }

    unsigned calls() const noexcept
    {
        return m_calls;
    }

private:
    unsigned m_calls{};
};

void blockedDuplicate(
    rpc::Client& client,
    const signing::SignedTransaction& signedTx,
    signing::AttemptJournal& store,
    const signing::BlockObservation& approval)
{
    signing::SubmissionTracker duplicate{signedTx};
    lifecycle::JournaledSubmissionSession retry{client, duplicate, store, controls()};
    const auto result = retry.advance(approval, signing::SubmissionDecision::Authorize);
    const auto* error = result ? nullptr : std::get_if<signing::JournalError>(&result.error());
    require(
        error && *error == signing::JournalError::AlreadyReserved &&
            duplicate.state() == signing::SubmissionState::Ready,
        "Duplicate attempt was not blocked by journal");
}

int run(std::string_view path, bool unknown)
{
    const auto chain = core::UInt256::fromQuantity("0x7a69");
    const auto sender = core::Address::fromHex("0x7e5f4552091a69125d5dfcb7b8c2659029395bdf");
    const auto destination = core::Address::fromHex("0x0000000000000000000000000000000000000004");
    const auto priority = core::UInt256::fromQuantity("0x3b9aca00");
    const auto fee = core::UInt256::fromQuantity("0x77359400");
    require(chain && sender && destination && priority && fee, "Invalid fixture constants");

    Bridge bridge;
    rpc::Client client{bridge};
    const auto initial = latest(client, bridge, *chain);
    const crypto::EthashKeccak keccak;
    const crypto::Secp256k1Recovery recovery;
    const tx::Fields fields{
        .chainId = *chain,
        .nonce = 0,
        .maxPriorityFeePerGas = *priority,
        .maxFeePerGas = *fee,
        .gasLimit = 100000,
        .destination = *destination,
        .calldata = input};
    const auto prepared = signing::PreparedTransaction::capture(*chain, fields, *sender, keccak);
    require(prepared.has_value(), "Prepare failed");
    auto simulation = lifecycle::SimulationSession::create(client, *prepared, initial, controls());
    require(simulation.has_value(), "Simulation creation failed");
    const auto simulated = drive(**simulation, bridge);
    require(
        simulated && *simulated && std::ranges::equal((**simulated).output, input) &&
            (**simulated).evidence.prepared().sameCapture(*prepared),
        "Simulation failed");
    const auto current = latest(client, bridge, *chain);
    require(current == initial, "Approval block changed");
    const auto approved = signing::ApprovedTransaction::approve(
        *prepared, (**simulated).evidence, current, signing::ApprovalDecision::Approve);
    require(approved.has_value(), "Approval failed");
    ExternalTestSigner signer;
    const auto verified =
        signing::VerifiedSignature::request(*approved, current, signer, keccak, recovery);
    require(verified && signer.calls() == 1, "Signature recovery failed");
    const auto signedTx = signing::SignedTransaction::assemble(*verified, keccak);
    require(signedTx.has_value(), "Signed envelope failed");
    const auto dispatchBlock = latest(client, bridge, *chain);
    require(dispatchBlock == current, "Submission block changed");
    auto opened = journal::FileJournal::open(path, keccak);
    require(opened.has_value(), "Journal open failed");
    signing::SubmissionTracker tracker{*signedTx};
    {
        lifecycle::JournaledSubmissionSession session{client, tracker, **opened, controls()};
        bool completed{};
        for (unsigned step{}; step < 8; ++step) {
            const auto result =
                session.advance(dispatchBlock, signing::SubmissionDecision::Authorize);
            if (!result) {
                require(
                    unknown && tracker.state() == signing::SubmissionState::Unknown,
                    "Unexpected submission failure");
                completed = true;
                break;
            }
            if (*result) {
                require(
                    !unknown && (**result).value == signedTx->hash().value &&
                        tracker.state() == signing::SubmissionState::Acknowledged,
                    "Unexpected acknowledgement");
                completed = true;
                break;
            }
            bridge.poll();
        }
        require(completed, "Submission did not finish");
    }
    // Reopen the actual native journal before observing the result.
    opened->reset();
    auto reopened = journal::FileJournal::open(path, keccak);
    require(reopened.has_value(), "Journal reopen failed");
    const auto record = (*reopened)->load(*chain, *sender, 0);
    require(
        record && *record &&
            (**record).identity() == signing::RecoveryRecord::capture(*signedTx).identity(),
        "Reserved identity missing or changed");
    blockedDuplicate(client, *signedTx, **reopened, current);

    const auto mined = exchange("MINE");
    require(mined && *mined == signedTx->hash().value.toHex(), "Mined unexpected transaction");
    const auto includedBlock = latest(client, bridge, *chain);
    lifecycle::RecoveryObservationSession restart{client, **record, includedBlock, controls()};
    const auto observed = drive(restart, bridge);
    require(
        observed && *observed && (**observed).receipt &&
            (**observed).receipt->outcome == signing::ReceiptOutcome::Succeeded &&
            (**observed).receipt->block == includedBlock && (**observed).accountNonce == 1,
        "Receipt/nonce observation failed");
    const auto assessment = lifecycle::applyReconciliation(tracker, **observed);
    require(
        assessment && assessment->state == signing::SubmissionState::IncludedSuccess &&
            assessment->nonceRelation == lifecycle::NonceRelation::AboveTransaction,
        "Inclusion reconciliation failed");

    const auto reorg = exchange("REORG");
    require(reorg && *reorg == "OK", "Reorg failed");
    const auto replacement = latest(client, bridge, *chain);
    require(
        replacement.number == includedBlock.number && replacement.hash != includedBlock.hash,
        "Replacement block identity invalid");
    lifecycle::ReconciliationSession reconcile{client, *signedTx, replacement, controls()};
    const auto absent = drive(reconcile, bridge);
    require(
        absent && *absent && !(**absent).receipt && (**absent).accountNonce == 0,
        "Missing receipt and restored nonce not observed");
    const auto withoutReplacement = lifecycle::applyReconciliation(tracker, **absent);
    require(
        withoutReplacement &&
            withoutReplacement->state == signing::SubmissionState::IncludedSuccess,
        "Absent receipt improperly cleared inclusion");
    const auto rolledBack = lifecycle::applyReconciliation(tracker, **absent, replacement);
    require(
        rolledBack && rolledBack->state == signing::SubmissionState::Reorged &&
            rolledBack->nonceRelation == lifecycle::NonceRelation::EqualToTransaction &&
            !tracker.receipt(),
        "Reorg reconciliation failed");
    blockedDuplicate(client, *signedTx, **reopened, current);
    std::println(
        stderr,
        "local transaction mode={} digest={} hash={} included={} replacement={} nonce=1->0 duplicate=blocked",
        unknown ? "unknown" : "acknowledged",
        prepared->signingDigest().value.toHex(),
        signedTx->hash().value.toHex(),
        includedBlock.hash.toHex(),
        replacement.hash.toHex());
    return 0;
}

}

int main(int argc, char** argv)
{
    if (argc != 3) {
        return 1;
    }
    const std::string_view mode{argv[2]};
    if (mode != "unknown" && mode != "acknowledged") {
        return 2;
    }
    try {
        return run(argv[1], mode == "unknown");
    } catch (const std::exception& error) {
        std::println(stderr, "Transaction fixture: {}", error.what());
        return 3;
    }
}
