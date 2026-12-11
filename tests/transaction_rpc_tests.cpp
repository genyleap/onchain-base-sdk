#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <limits>
#include <memory>
#include <optional>
#include <span>
#include <stop_token>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

import onchain.core;
import onchain.crypto;
import onchain.evm.transaction;
import onchain.evm.transaction.signing;
import onchain.evm.transaction.rpc;
import onchain.rpc.client;
import onchain.rpc.codec;
import onchain.transport;

namespace {

namespace crypto = onchain::crypto;
namespace tx = onchain::evm::transaction;
namespace signing = tx::signing;
namespace simulation = tx::rpc;
namespace client = onchain::rpc::client;
namespace codec = onchain::rpc::codec;
namespace transport = onchain::transport;

using onchain::core::Address;
using onchain::core::Hash256;
using onchain::core::UInt256;

class FixtureHash final : public onchain::crypto::KeccakProvider {
public:
    [[nodiscard]] auto digest(std::span<const std::byte>) const
        -> std::expected<Hash256, onchain::crypto::Error> override
    {
        return Hash256{Hash256::Bytes{}};
    }
};

class FixtureSigner final : public signing::Signer {
public:
    [[nodiscard]] auto sign(const signing::ApprovedTransaction&)
        -> std::expected<crypto::Signature, signing::SignerError> override
    {
        ++calls;
        crypto::Signature::Bytes bytes{};
        bytes[31] = 1;
        bytes[63] = 1;
        const auto signature = crypto::Signature::fromCompact(bytes, 0);
        if (!signature) {
            return std::unexpected{signing::SignerError::Failed};
        }
        return *signature;
    }

    int calls{};
};

class FixtureRecovery final : public crypto::RecoveryProvider {
public:
    [[nodiscard]] auto recover(const Hash256&, const crypto::Signature&) const
        -> std::expected<crypto::PublicKey, crypto::Error> override
    {
        crypto::PublicKey::Bytes bytes{};
        bytes.front() = 0x04;
        return crypto::PublicKey::fromUncompressed(bytes);
    }
};

class ScriptedTransport final : public transport::Transport {
public:
    [[nodiscard]] auto submit(transport::Request request, transport::Completion completion)
        -> std::expected<void, transport::Error> override
    {
        if (reject || pending || !completion) {
            return std::unexpected{transport::Error::Unavailable};
        }
        if (const auto valid = request.check(transport::Clock::now()); !valid) {
            return std::unexpected{valid.error()};
        }
        requests.emplace_back(request.payload());
        if (inlineReply) {
            auto result = std::move(*inlineReply);
            inlineReply.reset();
            completion(std::move(result));
        } else {
            pending.emplace(std::move(completion));
        }
        return {};
    }

    bool finish(transport::Result result)
    {
        if (!pending) {
            return false;
        }
        auto callback = std::move(*pending);
        pending.reset();
        callback(std::move(result));
        return true;
    }

    bool reject{};
    std::vector<std::string> requests;
    std::optional<transport::Completion> pending;
    std::optional<transport::Result> inlineReply;
};

auto response(std::uint64_t id, std::string_view value) -> std::string
{
    return std::string{R"({"jsonrpc":"2.0","id":")"} + std::to_string(id) + R"(","result":)" +
           std::string{value} + "}";
}

auto controls() -> transport::Options
{
    return {.deadline = transport::Clock::now() + std::chrono::seconds{30}};
}

bool error(
    const std::expected<std::optional<simulation::SimulationResult>, simulation::Failure>& result,
    simulation::Error expected)
{
    return !result && std::holds_alternative<simulation::Error>(result.error()) &&
           std::get<simulation::Error>(result.error()) == expected;
}

int submissionTest(
    const UInt256& chain,
    const UInt256& wrongChain,
    const signing::BlockObservation& block)
{
    using signing::SubmissionDecision;
    using signing::SubmissionError;
    using signing::SubmissionState;
    using simulation::SubmissionPhase;
    using simulation::SubmissionRpcError;
    using simulation::SubmissionSession;

    static_assert(!std::is_copy_constructible_v<SubmissionSession>);
    static_assert(!std::is_move_constructible_v<SubmissionSession>);

    // Synthetic digest/recovery and gas=1 make this an offline-only fixture.
    const FixtureHash hash;
    const FixtureRecovery recovery;
    FixtureSigner signer;
    const tx::Fields fields{.chainId = chain, .gasLimit = 1};
    const auto prepared =
        signing::PreparedTransaction::capture(chain, fields, Address{Address::Bytes{}}, hash);
    if (!prepared) {
        return 30;
    }
    const auto evidence = signing::SimulationEvidence::record(
        *prepared, block, signing::SimulationOutcome::Succeeded);
    if (!evidence) {
        return 31;
    }
    const auto approved = signing::ApprovedTransaction::approve(
        *prepared, *evidence, block, signing::ApprovalDecision::Approve);
    if (!approved) {
        return 32;
    }
    const auto verified =
        signing::VerifiedSignature::request(*approved, block, signer, hash, recovery);
    if (!verified) {
        return 33;
    }
    const auto envelope = signing::SignedTransaction::assemble(*verified, hash);
    if (!envelope || signer.calls != 1) {
        return 34;
    }

    const auto hasError = [](const auto& result, auto cause) {
        return !result && std::holds_alternative<decltype(cause)>(result.error()) &&
               std::get<decltype(cause)>(result.error()) == cause;
    };
    const auto ack =
        response(2, R"("0x0000000000000000000000000000000000000000000000000000000000000000")");
    const auto expectedWire =
        R"({"jsonrpc":"2.0","id":"2","method":"eth_sendRawTransaction","params":["0x02cf83014a3480808001808080c0800101"]})";
    const auto chainReply = response(1, R"("0x14a34")");
    const auto attempt = [&](auto test) {
        ScriptedTransport backend;
        client::Client rpc{backend};
        signing::SubmissionTracker tracker{*envelope};
        SubmissionSession session{rpc, tracker, controls()};
        return test(backend, tracker, session);
    };
    auto wrongBlock = block;
    wrongBlock.chainId = wrongChain;
    auto nextBlock = block;
    ++nextBlock.number;
    if (!attempt([&](auto& backend, auto& tracker, auto& session) {
            const auto denied = session.advance(block, SubmissionDecision::Reject);
            return hasError(denied, SubmissionError::NotAuthorized) &&
                   tracker.state() == SubmissionState::Ready && backend.requests.empty();
        }) ||
        !attempt([&](auto& backend, auto& tracker, auto& session) {
            const auto wrong = session.advance(wrongBlock, SubmissionDecision::Authorize);
            return hasError(wrong, signing::ApprovalError::ChainMismatch) &&
                   tracker.state() == SubmissionState::Ready && backend.requests.empty();
        })) {
        return 35;
    }
    if (!attempt([&](auto& backend, auto& tracker, auto& session) {
            return session.advance(block, SubmissionDecision::Authorize) &&
                   backend.finish(response(1, R"("0x2105")")) &&
                   hasError(
                       session.advance(block, SubmissionDecision::Authorize),
                       SubmissionRpcError::ChainMismatch) &&
                   tracker.state() == SubmissionState::NotSent && backend.requests.size() == 1;
        }) ||
        !attempt([&](auto& backend, auto& tracker, auto& session) {
            return session.advance(block, SubmissionDecision::Authorize) &&
                   backend.finish(chainReply) &&
                   hasError(
                       session.advance(nextBlock, SubmissionDecision::Authorize),
                       signing::ApprovalError::BlockChanged) &&
                   tracker.state() == SubmissionState::NotSent && backend.requests.size() == 1;
        }) ||
        !attempt([&](auto& backend, auto& tracker, auto& session) {
            return session.advance(block, SubmissionDecision::Authorize) &&
                   backend.finish(chainReply) &&
                   hasError(
                       session.advance(block, SubmissionDecision::Reject),
                       SubmissionError::NotAuthorized) &&
                   tracker.state() == SubmissionState::NotSent && backend.requests.size() == 1;
        })) {
        return 36;
    }
    if (!attempt([&](auto& backend, auto& tracker, auto& session) {
            const auto started = session.advance(block, SubmissionDecision::Authorize);
            const auto pending = session.advance(block, SubmissionDecision::Authorize);
            if (!started || *started || !pending || *pending ||
                session.phase() != SubmissionPhase::ChainPending ||
                tracker.state() != SubmissionState::AwaitingOutcome ||
                backend.requests.size() != 1 || !backend.finish(chainReply) ||
                !session.advance(block, SubmissionDecision::Authorize) ||
                session.phase() != SubmissionPhase::SubmissionPending ||
                backend.requests.size() != 2 || backend.requests[1] != expectedWire ||
                !backend.finish(ack)) {
                return false;
            }
            // Once sent, consume the known acknowledgement even if approval has
            // since changed; reconciliation is not a second write authorization.
            const auto accepted = session.advance(nextBlock, SubmissionDecision::Reject);
            return accepted && *accepted && (**accepted).value == envelope->hash().value &&
                   tracker.state() == SubmissionState::Acknowledged &&
                   session.phase() == SubmissionPhase::Complete &&
                   hasError(
                       session.advance(block, SubmissionDecision::Authorize),
                       SubmissionRpcError::InvalidState) &&
                   tracker.transaction().wire() == envelope->wire() && backend.requests.size() == 2;
        })) {
        return 37;
    }
    if (!attempt([&](auto& backend, auto& tracker, auto& session) {
            return session.advance(block, SubmissionDecision::Authorize) &&
                   backend.finish(chainReply) &&
                   session.advance(block, SubmissionDecision::Authorize) &&
                   backend.finish(response(
                       2,
                       R"("0xaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa")")) &&
                   hasError(
                       session.advance(block, SubmissionDecision::Authorize),
                       SubmissionError::HashMismatch) &&
                   tracker.state() == SubmissionState::Unknown && backend.requests.size() == 2 &&
                   !tracker.begin(block, SubmissionDecision::Authorize);
        }) ||
        !attempt([&](auto& backend, auto& tracker, auto& session) {
            return session.advance(block, SubmissionDecision::Authorize) &&
                   backend.finish(chainReply) &&
                   session.advance(block, SubmissionDecision::Authorize) &&
                   backend.finish(response(2, "null")) &&
                   hasError(
                       session.advance(block, SubmissionDecision::Authorize),
                       SubmissionRpcError::InvalidAcknowledgement) &&
                   tracker.state() == SubmissionState::Unknown;
        })) {
        return 38;
    }
    if (!attempt([&](auto& backend, auto& tracker, auto& session) {
            if (!session.advance(block, SubmissionDecision::Authorize) ||
                !backend.finish(chainReply) ||
                !session.advance(block, SubmissionDecision::Authorize) ||
                !backend.finish(
                    R"({"jsonrpc":"2.0","id":"2","error":{"code":-32000,"message":"already known"}})")) {
                return false;
            }
            const auto result = session.advance(block, SubmissionDecision::Authorize);
            return !result && std::holds_alternative<codec::RemoteError>(result.error()) &&
                   std::get<codec::RemoteError>(result.error()).code == -32000 &&
                   tracker.state() == SubmissionState::Unknown;
        })) {
        return 39;
    }
    for (const auto delivery :
         {transport::Delivery::Unknown,
          transport::Delivery::NotSent,
          transport::Delivery::ReplyReceived}) {
        if (!attempt([&](auto& backend, auto& tracker, auto& session) {
                if (!session.advance(block, SubmissionDecision::Authorize) ||
                    !backend.finish(chainReply) ||
                    !session.advance(block, SubmissionDecision::Authorize) ||
                    !backend.finish(std::unexpected{transport::Failure{
                        .code = transport::Error::IoFailure, .delivery = delivery}})) {
                    return false;
                }
                const auto result = session.advance(block, SubmissionDecision::Authorize);
                const auto* failure =
                    result ? nullptr : std::get_if<client::Failure>(&result.error());
                const auto expectedState = delivery == transport::Delivery::NotSent
                                               ? SubmissionState::NotSent
                                               : SubmissionState::Unknown;
                return failure && failure->delivery == delivery &&
                       tracker.state() == expectedState && backend.requests.size() == 2 &&
                       !tracker.begin(block, SubmissionDecision::Authorize);
            })) {
            return 40;
        }
    }
    if (!attempt([&](auto& backend, auto& tracker, auto& session) {
            if (!session.advance(block, SubmissionDecision::Authorize) ||
                !backend.finish(chainReply)) {
                return false;
            }
            backend.reject = true;
            const auto result = session.advance(block, SubmissionDecision::Authorize);
            return !result && std::holds_alternative<client::Failure>(result.error()) &&
                   tracker.state() == SubmissionState::NotSent && backend.requests.size() == 1;
        }) ||
        !attempt([&](auto& backend, auto& tracker, auto& session) {
            return session.advance(block, SubmissionDecision::Authorize) &&
                   backend.finish(chainReply) &&
                   session.advance(block, SubmissionDecision::Authorize) &&
                   backend.finish(response(99, R"("0x00")")) &&
                   !session.advance(block, SubmissionDecision::Authorize) &&
                   tracker.state() == SubmissionState::Unknown;
        })) {
        return 41;
    }
    // The callback owns its result independently of either abandoned session.
    for (const bool writePending : {false, true}) {
        ScriptedTransport backend;
        client::Client rpc{backend};
        signing::SubmissionTracker tracker{*envelope};
        {
            SubmissionSession session{rpc, tracker, controls()};
            if (!session.advance(block, SubmissionDecision::Authorize)) {
                return 42;
            }
            if (writePending && (!backend.finish(chainReply) ||
                                 !session.advance(block, SubmissionDecision::Authorize))) {
                return 43;
            }
        }
        if (tracker.state() !=
                (writePending ? SubmissionState::Unknown : SubmissionState::NotSent) ||
            !backend.finish(writePending ? ack : chainReply) ||
            tracker.transaction().hash().value != envelope->hash().value) {
            return 44;
        }
    }
    if (!attempt([&](auto& backend, auto& tracker, auto& session) {
            return session.advance(block, SubmissionDecision::Authorize) &&
                   backend.finish(response(1, R"("0x014a34")")) &&
                   hasError(
                       session.advance(block, SubmissionDecision::Authorize),
                       SubmissionRpcError::InvalidChainReply) &&
                   tracker.state() == SubmissionState::NotSent && backend.requests.size() == 1;
        })) {
        return 46;
    }
    {
        ScriptedTransport backend;
        client::Client rpc{backend};
        signing::SubmissionTracker tracker{*envelope};
        std::stop_source cancellation;
        auto options = controls();
        options.cancellation = cancellation.get_token();
        SubmissionSession session{rpc, tracker, options};
        if (!session.advance(block, SubmissionDecision::Authorize) || !backend.finish(chainReply)) {
            return 47;
        }
        cancellation.request_stop();
        const auto result = session.advance(block, SubmissionDecision::Authorize);
        const auto* failure = result ? nullptr : std::get_if<client::Failure>(&result.error());
        if (!failure || failure->delivery != transport::Delivery::NotSent ||
            !std::holds_alternative<transport::Error>(failure->cause) ||
            std::get<transport::Error>(failure->cause) != transport::Error::Cancelled ||
            tracker.state() != SubmissionState::NotSent || backend.requests.size() != 1) {
            return 48;
        }
    }
    if (!attempt([&](auto& backend, auto& tracker, auto& session) {
            backend.inlineReply.emplace(chainReply);
            if (!session.advance(block, SubmissionDecision::Authorize) || backend.pending) {
                return false;
            }
            backend.inlineReply.emplace(ack);
            if (!session.advance(block, SubmissionDecision::Authorize) || backend.pending) {
                return false;
            }
            const auto result = session.advance(block, SubmissionDecision::Authorize);
            return result && *result && tracker.state() == SubmissionState::Acknowledged &&
                   backend.requests.size() == 2;
        }) ||
        signer.calls != 1) {
        return 45;
    }
    using signing::JournalError;
    using simulation::JournaledSubmissionSession;

    // Single-entry in-memory journal double. It models commit and duplicate
    // results, not filesystem durability or cross-process exclusion.
    class FixtureJournal final : public signing::AttemptJournal {
    public:
        [[nodiscard]] auto reserve(const signing::RecoveryRecord& record)
            -> std::expected<void, JournalError> override
        {
            ++calls;
            if (throwOnReserve) {
                throw std::runtime_error{"journal fixture failure"};
            }
            if (stored) {
                return std::unexpected{JournalError::AlreadyReserved};
            }
            if (!failure || *failure == JournalError::UnknownCommit) {
                stored = record.identity();
            }
            if (failure) {
                return std::unexpected{*failure};
            }
            return {};
        }

        int calls{};
        bool throwOnReserve{};
        std::optional<JournalError> failure{};
        std::optional<signing::RecoveryIdentity> stored{};
    };

    const auto journalError = [](const auto& result, JournalError cause) {
        return !result && std::holds_alternative<JournalError>(result.error()) &&
               std::get<JournalError>(result.error()) == cause;
    };
    const auto rpcError = [](const auto& result, auto cause) {
        if (result) {
            return false;
        }
        const auto* nested = std::get_if<simulation::SubmissionRpcFailure>(&result.error());
        return nested && std::holds_alternative<decltype(cause)>(*nested) &&
               std::get<decltype(cause)>(*nested) == cause;
    };
    for (const auto journalFailure :
         {JournalError::Unavailable, JournalError::UnknownCommit, JournalError::InvalidRecord}) {
        ScriptedTransport backend;
        client::Client rpc{backend};
        signing::SubmissionTracker tracker{*envelope};
        FixtureJournal journal;
        journal.failure = journalFailure;
        {
            JournaledSubmissionSession session{rpc, tracker, journal, controls()};
            if (!journalError(
                    session.advance(block, SubmissionDecision::Authorize), journalFailure) ||
                !rpcError(
                    session.advance(block, SubmissionDecision::Authorize),
                    SubmissionRpcError::InvalidState) ||
                journal.calls != 1 || !backend.requests.empty() ||
                tracker.state() != SubmissionState::Ready ||
                session.phase() != SubmissionPhase::Failed) {
                return 80;
            }
        }
        if (journalFailure == JournalError::UnknownCommit) {
            journal.failure.reset();
            signing::SubmissionTracker restarted{*envelope};
            JournaledSubmissionSession duplicate{rpc, restarted, journal, controls()};
            if (!journalError(
                    duplicate.advance(block, SubmissionDecision::Authorize),
                    JournalError::AlreadyReserved) ||
                !backend.requests.empty() || journal.calls != 2) {
                return 81;
            }
        }
    }
    {
        ScriptedTransport backend;
        client::Client rpc{backend};
        signing::SubmissionTracker tracker{*envelope};
        FixtureJournal journal;
        {
            JournaledSubmissionSession denied{rpc, tracker, journal, controls()};
            if (!rpcError(
                    denied.advance(block, SubmissionDecision::Reject),
                    SubmissionError::NotAuthorized) ||
                journal.calls != 0 || !backend.requests.empty()) {
                return 82;
            }
        }
        {
            JournaledSubmissionSession stale{rpc, tracker, journal, controls()};
            if (!rpcError(
                    stale.advance(nextBlock, SubmissionDecision::Authorize),
                    signing::ApprovalError::BlockChanged) ||
                journal.calls != 0 || !backend.requests.empty()) {
                return 82;
            }
        }
        journal.throwOnReserve = true;
        JournaledSubmissionSession throwing{rpc, tracker, journal, controls()};
        try {
            static_cast<void>(throwing.advance(block, SubmissionDecision::Authorize));
            return 83;
        } catch (const std::runtime_error&) {
            if (throwing.phase() != SubmissionPhase::Failed ||
                !rpcError(
                    throwing.advance(block, SubmissionDecision::Authorize),
                    SubmissionRpcError::InvalidState) ||
                journal.calls != 1 || !backend.requests.empty()) {
                return 84;
            }
        }
    }
    {
        ScriptedTransport backend;
        client::Client rpc{backend};
        signing::SubmissionTracker tracker{*envelope};
        FixtureJournal journal;
        JournaledSubmissionSession expired{
            rpc, tracker, journal, {.deadline = transport::Clock::now()}};
        const auto result = expired.advance(block, SubmissionDecision::Authorize);
        const auto* nested =
            result ? nullptr : std::get_if<simulation::SubmissionRpcFailure>(&result.error());
        const auto* failure = nested ? std::get_if<client::Failure>(nested) : nullptr;
        if (!failure || failure->delivery != transport::Delivery::NotSent ||
            std::get<transport::Error>(failure->cause) != transport::Error::DeadlineExceeded ||
            journal.calls != 0 || !backend.requests.empty()) {
            return 85;
        }
    }
    {
        ScriptedTransport backend;
        client::Client rpc{backend};
        signing::SubmissionTracker tracker{*envelope};
        FixtureJournal journal;
        {
            JournaledSubmissionSession session{rpc, tracker, journal, controls()};
            if (!session.advance(block, SubmissionDecision::Authorize) || !journal.stored ||
                *journal.stored != signing::RecoveryRecord::capture(*envelope).identity() ||
                journal.calls != 1 || backend.requests.size() != 1 || !backend.finish(chainReply) ||
                !session.advance(block, SubmissionDecision::Authorize) ||
                backend.requests.size() != 2 || backend.requests[1] != expectedWire ||
                journal.calls != 1) {
                return 86;
            }
            // Abandon after write dispatch without consuming any outcome.
        }
        if (tracker.state() != SubmissionState::Unknown || !backend.finish(ack)) {
            return 87;
        }
        signing::SubmissionTracker restarted{*envelope};
        JournaledSubmissionSession duplicate{rpc, restarted, journal, controls()};
        if (!journalError(
                duplicate.advance(block, SubmissionDecision::Authorize),
                JournalError::AlreadyReserved) ||
            restarted.state() != SubmissionState::Ready || backend.requests.size() != 2 ||
            journal.calls != 2) {
            return 88;
        }
    }
    {
        ScriptedTransport backend;
        client::Client rpc{backend};
        signing::SubmissionTracker tracker{*envelope};
        FixtureJournal journal;
        JournaledSubmissionSession session{rpc, tracker, journal, controls()};
        if (!session.advance(block, SubmissionDecision::Authorize) || !backend.finish(chainReply) ||
            !rpcError(
                session.advance(block, SubmissionDecision::Reject),
                SubmissionError::NotAuthorized) ||
            tracker.state() != SubmissionState::NotSent || !journal.stored || journal.calls != 1 ||
            backend.requests.size() != 1) {
            return 89;
        }
    }
    {
        ScriptedTransport backend;
        client::Client rpc{backend};
        signing::SubmissionTracker tracker{*envelope};
        FixtureJournal journal;
        JournaledSubmissionSession session{rpc, tracker, journal, controls()};
        if (!session.advance(block, SubmissionDecision::Authorize) || !backend.finish(chainReply) ||
            !session.advance(block, SubmissionDecision::Authorize) || !backend.finish(ack)) {
            return 91;
        }
        const auto result = session.advance(nextBlock, SubmissionDecision::Reject);
        if (!result || !*result || (**result).value != envelope->hash().value ||
            session.phase() != SubmissionPhase::Complete ||
            tracker.state() != SubmissionState::Acknowledged || journal.calls != 1 ||
            backend.requests.size() != 2) {
            return 92;
        }
    }
    return signer.calls == 1 ? 0 : 90;
}

int observationsTest(
    const UInt256& chain,
    const UInt256& wrongChain,
    const signing::BlockObservation& block)
{
    using simulation::ObservationError;
    using simulation::ObservationPhase;
    using simulation::ReconciliationSession;

    const FixtureHash hash;
    const FixtureRecovery recovery;
    FixtureSigner signer;
    const tx::Fields fields{.chainId = chain, .nonce = 7, .gasLimit = 1};
    const auto prepared =
        signing::PreparedTransaction::capture(chain, fields, Address{Address::Bytes{}}, hash);
    if (!prepared) {
        return 50;
    }
    const auto evidence = signing::SimulationEvidence::record(
        *prepared, block, signing::SimulationOutcome::Succeeded);
    if (!evidence) {
        return 51;
    }
    const auto approved = signing::ApprovedTransaction::approve(
        *prepared, *evidence, block, signing::ApprovalDecision::Approve);
    if (!approved) {
        return 52;
    }
    const auto verified =
        signing::VerifiedSignature::request(*approved, block, signer, hash, recovery);
    if (!verified) {
        return 53;
    }
    const auto envelope = signing::SignedTransaction::assemble(*verified, hash);
    if (!envelope || signer.calls != 1) {
        return 54;
    }
    const auto hasError = [](const auto& result, auto cause) {
        return !result && std::holds_alternative<decltype(cause)>(result.error()) &&
               std::get<decltype(cause)>(result.error()) == cause;
    };
    const auto attempt = [&](auto test) {
        ScriptedTransport backend;
        client::Client rpc{backend};
        ReconciliationSession session{rpc, *envelope, block, controls()};
        return test(backend, session);
    };
    const auto receiptHash =
        Hash256::fromHex("0xbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb");
    if (!receiptHash) {
        return 55;
    }
    const auto makeReceipt = [&](std::string_view status,
                                 std::string_view sender,
                                 std::string_view txHash) {
        return std::string{R"({"transactionHash":")"} + std::string{txHash} + R"(","from":")" +
               std::string{sender} + R"(","blockNumber":"0x29","blockHash":")" +
               receiptHash->toHex() + R"(","status":")" + std::string{status} + R"(","logs":[]})";
    };
    const auto expectedHash = envelope->hash().value.toHex();
    const auto expectedSender = prepared->expectedSigner().toHex();
    const auto receipt = makeReceipt("0x1", expectedSender, expectedHash);
    const auto nonceBlock =
        std::string{R"({"number":"0x2a","hash":")"} + block.hash.toHex() + "\"}";
    const auto receiptBlock =
        std::string{R"({"number":"0x29","hash":")"} + receiptHash->toHex() + "\"}";
    const auto start = [&](auto& backend, auto& session) {
        const auto first = session.advance();
        const auto waiting = session.advance();
        return first && !*first && waiting && !*waiting &&
               session.phase() == ObservationPhase::ChainPending && backend.requests.size() == 1 &&
               backend.requests[0] ==
                   R"({"jsonrpc":"2.0","id":"1","method":"eth_chainId","params":[]})" &&
               backend.finish(response(1, R"("0x14a34")")) && session.advance() &&
               backend.requests.size() == 2 &&
               backend.requests[1] ==
                   std::string{
                       R"({"jsonrpc":"2.0","id":"2","method":"eth_getTransactionReceipt","params":[")"} +
                       expectedHash + R"("]})";
    };
    const auto expectedNonceRequest = [&](std::string_view id) {
        return std::string{R"({"jsonrpc":"2.0","id":")"} + std::string{id} +
               R"(","method":"eth_getTransactionCount","params":[")" + expectedSender +
               R"(",{"blockHash":")" + block.hash.toHex() + R"(","requireCanonical":true}]})";
    };
    if (!attempt([&](auto& backend, auto& session) {
            if (!start(backend, session) || !backend.finish(response(2, "null")) ||
                !session.advance() ||
                backend.requests[2] !=
                    R"({"jsonrpc":"2.0","id":"3","method":"eth_getBlockByNumber","params":["0x2a",false]})" ||
                !backend.finish(response(3, nonceBlock)) || !session.advance() ||
                backend.requests[3] != expectedNonceRequest("4") ||
                !backend.finish(response(4, R"("0xffffffffffffffff")"))) {
                return false;
            }
            const auto result = session.advance();
            return result && *result && !(**result).receipt &&
                   (**result).accountNonce == std::numeric_limits<std::uint64_t>::max() &&
                   (**result).transactionNonce == 7 &&
                   (**result).sender == prepared->expectedSigner() &&
                   (**result).hash.value == envelope->hash().value &&
                   (**result).nonceBlock == block && backend.requests.size() == 4 &&
                   session.phase() == ObservationPhase::Complete &&
                   hasError(session.advance(), ObservationError::InvalidState);
        })) {
        return 56;
    }
    for (const auto status : {std::string_view{"0x0"}, std::string_view{"0x1"}}) {
        if (!attempt([&](auto& backend, auto& session) {
                if (!start(backend, session) ||
                    !backend.finish(
                        response(2, makeReceipt(status, expectedSender, expectedHash))) ||
                    !session.advance() ||
                    backend.requests[2] !=
                        R"({"jsonrpc":"2.0","id":"3","method":"eth_getBlockByNumber","params":["0x29",false]})" ||
                    !backend.finish(response(3, receiptBlock)) || !session.advance() ||
                    !backend.finish(response(4, nonceBlock)) || !session.advance() ||
                    backend.requests[4] != expectedNonceRequest("5") ||
                    !backend.finish(response(5, R"("0x8")"))) {
                    return false;
                }
                const auto result = session.advance();
                const auto outcome = status == "0x1" ? signing::ReceiptOutcome::Succeeded
                                                     : signing::ReceiptOutcome::Reverted;
                if (!result || !*result || !(**result).receipt ||
                    (**result).receipt->hash.value != envelope->hash().value ||
                    (**result).receipt->block.hash != *receiptHash ||
                    (**result).receipt->block.number != 41 ||
                    (**result).receipt->outcome != outcome || (**result).accountNonce != 8 ||
                    backend.requests.size() != 5) {
                    return false;
                }
                signing::SubmissionTracker tracker{*envelope};
                if (!tracker.begin(block, signing::SubmissionDecision::Authorize) ||
                    !tracker.recordDelivery(signing::UnknownDelivery{})) {
                    return false;
                }
                const auto applied = simulation::applyReconciliation(tracker, **result);
                const auto expectedState = status == "0x1"
                                               ? signing::SubmissionState::IncludedSuccess
                                               : signing::SubmissionState::IncludedRevert;
                return applied && applied->state == expectedState &&
                       applied->nonceRelation == simulation::NonceRelation::AboveTransaction &&
                       tracker.receipt() && tracker.receipt()->block == (**result).receipt->block &&
                       !tracker.begin(block, signing::SubmissionDecision::Authorize) &&
                       backend.requests.size() == 5;
            })) {
            return 57;
        }
    }
    const auto badReceipt = [&](std::string_view json, auto cause) {
        return attempt([&](auto& backend, auto& session) {
            return start(backend, session) && backend.finish(response(2, json)) &&
                   hasError(session.advance(), cause) && backend.requests.size() == 2 &&
                   session.phase() == ObservationPhase::Failed;
        });
    };
    if (!badReceipt(
            makeReceipt("0x2", expectedSender, expectedHash), ObservationError::InvalidReceipt) ||
        !badReceipt(
            makeReceipt("0x1", expectedSender, receiptHash->toHex()),
            ObservationError::HashMismatch) ||
        !badReceipt(
            makeReceipt("0x1", "0x1111111111111111111111111111111111111111", expectedHash),
            ObservationError::SenderMismatch) ||
        !badReceipt("{}", codec::Error::InvalidResult)) {
        return 58;
    }
    if (!attempt([&](auto& backend, auto& session) {
            return start(backend, session) && backend.finish(response(2, receipt)) &&
                   session.advance() && backend.finish(response(3, nonceBlock)) &&
                   hasError(session.advance(), ObservationError::NoncanonicalReceipt) &&
                   backend.requests.size() == 3;
        }) ||
        !attempt([&](auto& backend, auto& session) {
            return start(backend, session) && backend.finish(response(2, "null")) &&
                   session.advance() && backend.finish(response(3, receiptBlock)) &&
                   hasError(session.advance(), ObservationError::InvalidBlockReply) &&
                   backend.requests.size() == 3;
        })) {
        return 59;
    }
    for (const auto invalid : {R"("0x10000000000000000")", R"("0x00")", "null"}) {
        if (!attempt([&](auto& backend, auto& session) {
                return start(backend, session) && backend.finish(response(2, "null")) &&
                       session.advance() && backend.finish(response(3, nonceBlock)) &&
                       session.advance() && backend.finish(response(4, invalid)) &&
                       hasError(session.advance(), ObservationError::InvalidNonce);
            })) {
            return 60;
        }
    }
    if (!attempt([&](auto& backend, auto& session) {
            return session.advance() && backend.finish(response(1, R"("0x2105")")) &&
                   hasError(session.advance(), ObservationError::ChainMismatch) &&
                   backend.requests.size() == 1;
        })) {
        return 61;
    }
    {
        ScriptedTransport backend;
        client::Client rpc{backend};
        auto wrongBlock = block;
        wrongBlock.chainId = wrongChain;
        ReconciliationSession session{rpc, *envelope, wrongBlock, controls()};
        if (!hasError(session.advance(), ObservationError::ChainMismatch) ||
            !backend.requests.empty()) {
            return 62;
        }
    }
    {
        ScriptedTransport backend;
        client::Client rpc{backend};
        std::stop_source cancel;
        auto options = controls();
        options.cancellation = cancel.get_token();
        ReconciliationSession session{rpc, *envelope, block, options};
        if (!start(backend, session) || !backend.finish(response(2, "null")) ||
            !session.advance() || !backend.finish(response(3, nonceBlock)) || !session.advance() ||
            !backend.finish(response(4, R"("0x7")"))) {
            return 63;
        }
        cancel.request_stop();
        const auto result = session.advance();
        const auto* failure = result ? nullptr : std::get_if<client::Failure>(&result.error());
        if (!failure || failure->delivery != transport::Delivery::ReplyReceived ||
            !std::holds_alternative<transport::Error>(failure->cause) ||
            std::get<transport::Error>(failure->cause) != transport::Error::Cancelled) {
            return 64;
        }
    }
    {
        ScriptedTransport backend;
        client::Client rpc{backend};
        {
            ReconciliationSession session{rpc, *envelope, block, controls()};
            if (!session.advance()) {
                return 65;
            }
        }
        if (!backend.finish(response(1, R"("0x14a34")")) || backend.requests.size() != 1) {
            return 66;
        }
    }
    using signing::SubmissionError;
    using signing::SubmissionState;
    using simulation::applyReconciliation;
    using simulation::NonceRelation;
    signing::SubmissionTracker tracker{*envelope};
    const signing::BlockObservation includedBlock{
        .chainId = chain, .number = 41, .hash = *receiptHash};
    simulation::ReconciliationObservation observation{
        .hash = envelope->hash(),
        .sender = prepared->expectedSigner(),
        .transactionNonce = 7,
        .receipt = std::nullopt,
        .nonceBlock = block,
        .accountNonce = 6};
    if (!hasError(applyReconciliation(tracker, observation), SubmissionError::InvalidState) ||
        !tracker.begin(block, signing::SubmissionDecision::Authorize) ||
        !hasError(applyReconciliation(tracker, observation), SubmissionError::InvalidState) ||
        !tracker.recordDelivery(signing::UnknownDelivery{})) {
        return 68;
    }
    for (const auto [nonce, relation] :
         {std::pair{std::uint64_t{6}, NonceRelation::BelowTransaction},
          std::pair{std::uint64_t{7}, NonceRelation::EqualToTransaction},
          std::pair{std::numeric_limits<std::uint64_t>::max(), NonceRelation::AboveTransaction}}) {
        observation.accountNonce = nonce;
        const auto assessment = applyReconciliation(tracker, observation);
        if (!assessment || assessment->state != SubmissionState::Unknown ||
            assessment->nonceRelation != relation || tracker.receipt() ||
            tracker.begin(block, signing::SubmissionDecision::Authorize)) {
            return 69;
        }
    }
    auto wrong = observation;
    wrong.hash = signing::TransactionHash{*receiptHash};
    if (!hasError(applyReconciliation(tracker, wrong), ObservationError::HashMismatch)) {
        return 70;
    }
    wrong = observation;
    Address::Bytes wrongSender{};
    wrongSender.back() = 1;
    wrong.sender = Address{wrongSender};
    if (!hasError(applyReconciliation(tracker, wrong), ObservationError::SenderMismatch)) {
        return 71;
    }
    wrong = observation;
    ++wrong.transactionNonce;
    if (!hasError(applyReconciliation(tracker, wrong), ObservationError::NonceMismatch)) {
        return 72;
    }
    wrong = observation;
    wrong.nonceBlock.chainId = wrongChain;
    if (!hasError(applyReconciliation(tracker, wrong), ObservationError::ChainMismatch) ||
        tracker.state() != SubmissionState::Unknown) {
        return 73;
    }
    observation.receipt = signing::ReceiptObservation{
        .hash = envelope->hash(),
        .block = includedBlock,
        .outcome = signing::ReceiptOutcome::Succeeded};
    if (!applyReconciliation(tracker, observation) || !applyReconciliation(tracker, observation) ||
        tracker.state() != SubmissionState::IncludedSuccess || !tracker.receipt()) {
        return 74;
    }
    auto absent = observation;
    absent.receipt.reset();
    if (!applyReconciliation(tracker, absent) ||
        tracker.state() != SubmissionState::IncludedSuccess || !tracker.receipt()) {
        return 75;
    }
    auto replacement = includedBlock;
    replacement.hash = block.hash;
    auto conflict = observation;
    conflict.receipt->block = replacement;
    conflict.receipt->outcome = signing::ReceiptOutcome::Reverted;
    if (!hasError(applyReconciliation(tracker, conflict), SubmissionError::ConflictingReceipt) ||
        !hasError(
            applyReconciliation(tracker, observation, replacement),
            SubmissionError::ConflictingReceipt) ||
        tracker.state() != SubmissionState::IncludedSuccess || !tracker.receipt() ||
        tracker.receipt()->block != includedBlock) {
        return 76;
    }
    auto invalid = conflict;
    invalid.receipt->hash = signing::TransactionHash{*receiptHash};
    if (!hasError(
            applyReconciliation(tracker, invalid, replacement), SubmissionError::HashMismatch) ||
        tracker.state() != SubmissionState::IncludedSuccess || !tracker.receipt() ||
        tracker.receipt()->block != includedBlock) {
        return 77;
    }
    if (!applyReconciliation(tracker, absent, replacement) ||
        tracker.state() != SubmissionState::Reorged || tracker.receipt() ||
        !hasError(applyReconciliation(tracker, observation), SubmissionError::ConflictingReceipt) ||
        !applyReconciliation(tracker, conflict) ||
        tracker.state() != SubmissionState::IncludedRevert || !tracker.receipt() ||
        tracker.receipt()->block != replacement) {
        return 78;
    }
    signing::SubmissionTracker atomic{*envelope};
    if (!atomic.begin(block, signing::SubmissionDecision::Authorize) ||
        !atomic.recordDelivery(signing::Acknowledged{envelope->hash()}) ||
        !applyReconciliation(atomic, observation) ||
        !applyReconciliation(atomic, conflict, replacement) ||
        atomic.state() != SubmissionState::IncludedRevert || !atomic.receipt() ||
        atomic.receipt()->block != replacement ||
        atomic.begin(block, signing::SubmissionDecision::Authorize)) {
        return 79;
    }
    return signer.calls == 1 ? 0 : 67;
}

int restartTest(
    const UInt256& chain,
    const UInt256& wrongChain,
    const Address& sender,
    const signing::BlockObservation& block)
{
    using simulation::ObservationError;
    using simulation::ObservationPhase;
    using simulation::RecoveryObservationSession;
    static_assert(!std::is_copy_constructible_v<RecoveryObservationSession>);
    static_assert(!std::is_constructible_v<signing::SignedTransaction, signing::RecoveryRecord>);
    // Standalone persisted v1 bytes, with a synthetic checksum provider.
    // No signer, approval, prepared transaction or signed envelope in this path.
    signing::RecoveryRecord::Bytes bytes{};
    constexpr std::array<std::uint8_t, 5> header{0x4f, 0x42, 0x54, 0x58, 1};
    std::ranges::copy(header, bytes.begin());
    std::ranges::copy(chain.bytes(), bytes.begin() + 5);
    std::ranges::copy(sender.bytes(), bytes.begin() + 37);
    bytes[64] = 7;
    std::ranges::copy(block.hash.bytes(), bytes.begin() + 65);
    const FixtureHash checksum;
    auto decoded = signing::RecoveryRecord::decode(bytes, checksum);
    if (!decoded) {
        return 100;
    }
    const auto identity = decoded->identity();
    const auto expectedHash = identity.hash.value.toHex();
    const auto expectedSender = identity.sender.toHex();
    const auto nonceBlockReply =
        std::string{R"({"number":"0x2a","hash":")"} + block.hash.toHex() + "\"}";
    const auto receiptReply =
        std::string{R"({"transactionHash":")"} + expectedHash + R"(","from":")" + expectedSender +
        R"(","blockNumber":"0x2a","blockHash":")" + block.hash.toHex() + R"(","status":"0x1"})";
    const auto nonceRequest = [&](std::string_view id) {
        return std::string{R"({"jsonrpc":"2.0","id":")"} + std::string{id} +
               R"(","method":"eth_getTransactionCount","params":[")" + expectedSender +
               R"(",{"blockHash":")" + block.hash.toHex() + R"(","requireCanonical":true}]})";
    };
    const auto hasError = [](const auto& result, auto error) {
        return !result && std::holds_alternative<decltype(error)>(result.error()) &&
               std::get<decltype(error)>(result.error()) == error;
    };
    for (const bool included : {false, true}) {
        ScriptedTransport backend;
        client::Client rpc{backend};
        // The session owns its identity independently of record lifetime.
        const auto makeSession = [&] {
            const auto record = signing::RecoveryRecord::decode(bytes, checksum);
            return std::make_unique<RecoveryObservationSession>(rpc, *record, block, controls());
        };
        const auto session = makeSession();
        if (!session->advance() || !backend.finish(response(1, R"("0x14a34")")) ||
            !session->advance() || backend.requests.size() != 2 ||
            backend.requests[1] !=
                std::string{
                    R"({"jsonrpc":"2.0","id":"2","method":"eth_getTransactionReceipt","params":[")"} +
                    expectedHash + R"("]})" ||
            !backend.finish(response(2, included ? receiptReply : "null")) || !session->advance() ||
            !backend.finish(response(3, nonceBlockReply)) || !session->advance()) {
            return 101;
        }
        if (included && (!backend.finish(response(4, nonceBlockReply)) || !session->advance())) {
            return 102;
        }
        const auto id = included ? 5U : 4U;
        if (backend.requests.size() != id ||
            backend.requests.back() != nonceRequest(included ? "5" : "4") ||
            !backend.finish(response(id, R"("0x8")"))) {
            return 103;
        }
        const auto result = session->advance();
        if (!result || !*result || (**result).hash.value != identity.hash.value ||
            (**result).sender != sender || (**result).transactionNonce != 7 ||
            (**result).accountNonce != 8 || (**result).nonceBlock != block ||
            (**result).receipt.has_value() != included ||
            (included && ((**result).receipt->block != block ||
                          (**result).receipt->outcome != signing::ReceiptOutcome::Succeeded)) ||
            session->phase() != ObservationPhase::Complete ||
            !hasError(session->advance(), ObservationError::InvalidState)) {
            return 104;
        }
        for (const auto& request : backend.requests) {
            if (request.find("eth_send") != std::string::npos) {
                return 105;
            }
        }
    }
    {
        ScriptedTransport backend;
        client::Client rpc{backend};
        auto wrongBlock = block;
        wrongBlock.chainId = wrongChain;
        RecoveryObservationSession session{rpc, *decoded, wrongBlock, controls()};
        if (!hasError(session.advance(), ObservationError::ChainMismatch) ||
            !backend.requests.empty()) {
            return 106;
        }
    }
    {
        ScriptedTransport backend;
        client::Client rpc{backend};
        RecoveryObservationSession session{rpc, *decoded, block, controls()};
        if (!session.advance() || !backend.finish(response(1, R"("0x2105")")) ||
            !hasError(session.advance(), ObservationError::ChainMismatch) ||
            backend.requests.size() != 1) {
            return 107;
        }
    }
    {
        ScriptedTransport backend;
        client::Client rpc{backend};
        {
            RecoveryObservationSession session{rpc, *decoded, block, controls()};
            if (!session.advance()) {
                return 108;
            }
        }
        if (!backend.finish(response(1, R"("0x14a34")")) || backend.requests.size() != 1) {
            return 109;
        }
    }
    return 0;
}

}

int main(int argc, char** argv)
{
    const auto chain = UInt256::fromQuantity("0x14a34");
    const auto wrongChain = UInt256::fromQuantity("0x2105");
    const auto sender = Address::fromHex("0x1111111111111111111111111111111111111111");
    const auto destination = Address::fromHex("0x2222222222222222222222222222222222222222");
    const auto hash =
        Hash256::fromHex("0xaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa");
    if (!chain || !wrongChain || !sender || !destination || !hash) {
        return 1;
    }
    if (argc == 2 && std::string_view{argv[1]} == "--submission") {
        const signing::BlockObservation block{.chainId = *chain, .number = 42, .hash = *hash};
        return submissionTest(*chain, *wrongChain, block);
    }
    if (argc == 2 && std::string_view{argv[1]} == "--observations") {
        const signing::BlockObservation block{.chainId = *chain, .number = 42, .hash = *hash};
        return observationsTest(*chain, *wrongChain, block);
    }
    if (argc == 2 && std::string_view{argv[1]} == "--restart") {
        const signing::BlockObservation block{.chainId = *chain, .number = 42, .hash = *hash};
        return restartTest(*chain, *wrongChain, *sender, block);
    }
    if (argc != 1) {
        return 49;
    }
    const auto priority = UInt256::fromQuantity("0x2");
    const auto fee = UInt256::fromQuantity("0x3");
    const auto value = UInt256::fromQuantity("0x20000000000001");
    if (!priority || !fee || !value) {
        return 2;
    }
    std::array<std::uint8_t, 2> calldata{0xab, 0xcd};
    const FixtureHash keccak;
    const tx::Fields fields{
        .chainId = *chain,
        .nonce = 7,
        .maxPriorityFeePerGas = *priority,
        .maxFeePerGas = *fee,
        .gasLimit = 21000,
        .destination = *destination,
        .value = *value,
        .calldata = calldata};
    const auto prepared = signing::PreparedTransaction::capture(*chain, fields, *sender, keccak);
    if (!prepared) {
        return 3;
    }
    calldata[0] = 0;
    const signing::BlockObservation block{.chainId = *chain, .number = 42, .hash = *hash};
    ScriptedTransport backend;
    client::Client client{backend};
    const auto session =
        simulation::SimulationSession::create(client, *prepared, block, controls());
    if (!session || (*session)->state() != simulation::State::Ready || !(*session)->advance() ||
        (*session)->state() != simulation::State::ChainPending || backend.requests.size() != 1 ||
        backend.requests[0] != R"({"jsonrpc":"2.0","id":"1","method":"eth_chainId","params":[]})") {
        return 4;
    }
    const auto pending = (*session)->advance();
    if (!pending || *pending || backend.requests.size() != 1 ||
        !backend.finish(response(1, R"("0x14a34")")) || !(*session)->advance() ||
        (*session)->state() != simulation::State::CallPending || backend.requests.size() != 2) {
        return 5;
    }
    const std::string expectedWire =
        R"({"jsonrpc":"2.0","id":"2","method":"eth_call","params":[{"type":"0x2","chainId":"0x14a34","from":"0x1111111111111111111111111111111111111111","nonce":"0x7","maxPriorityFeePerGas":"0x2","maxFeePerGas":"0x3","gas":"0x5208","to":"0x2222222222222222222222222222222222222222","value":"0x20000000000001","input":"0xabcd","accessList":[]},{"blockHash":"0xaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa","requireCanonical":true}]})";
    if (backend.requests[1] != expectedWire || !backend.finish(response(2, R"("0x002a")"))) {
        return 6;
    }
    const auto completed = (*session)->advance();
    if (!completed || !*completed || (**completed).output != std::vector<std::uint8_t>{0, 42} ||
        !(**completed).evidence.prepared().sameCapture(*prepared) ||
        (**completed).evidence.block() != block ||
        (*session)->state() != simulation::State::Complete ||
        !error((*session)->advance(), simulation::Error::InvalidState)) {
        return 7;
    }

    auto invalidBlock = block;
    invalidBlock.chainId = *wrongChain;
    const auto wrongBlock =
        simulation::SimulationSession::create(client, *prepared, invalidBlock, controls());
    if (wrongBlock || wrongBlock.error() != simulation::Error::ChainMismatch) {
        return 8;
    }
    const auto mismatch =
        simulation::SimulationSession::create(client, *prepared, block, controls());
    if (!mismatch || !(*mismatch)->advance() || !backend.finish(response(3, R"("0x2105")")) ||
        !error((*mismatch)->advance(), simulation::Error::ChainMismatch) ||
        (*mismatch)->state() != simulation::State::Failed || backend.requests.size() != 3) {
        return 9;
    }
    const auto malformed =
        simulation::SimulationSession::create(client, *prepared, block, controls());
    if (!malformed || !(*malformed)->advance() || !backend.finish(response(4, R"("0x014a34")")) ||
        !error((*malformed)->advance(), simulation::Error::InvalidChainReply) ||
        backend.requests.size() != 4) {
        return 10;
    }

    const auto revert = simulation::SimulationSession::create(client, *prepared, block, controls());
    if (!revert || !(*revert)->advance() || !backend.finish(response(5, R"("0x14a34")")) ||
        !(*revert)->advance() ||
        !backend.finish(
            R"({"jsonrpc":"2.0","id":"6","error":{"code":3,"message":"execution reverted","data":"0x"}})")) {
        return 11;
    }
    const auto failure = (*revert)->advance();
    if (failure || !std::holds_alternative<codec::RemoteError>(failure.error()) ||
        std::get<codec::RemoteError>(failure.error()).code != 3 ||
        (*revert)->state() != simulation::State::Failed || backend.requests.size() != 6) {
        return 12;
    }
    const auto invalidOutput =
        simulation::SimulationSession::create(client, *prepared, block, controls());
    if (!invalidOutput || !(*invalidOutput)->advance() ||
        !backend.finish(response(7, R"("0x14a34")")) || !(*invalidOutput)->advance() ||
        !backend.finish(response(8, R"("0x0")")) ||
        !error((*invalidOutput)->advance(), simulation::Error::InvalidCallReply)) {
        return 13;
    }
    auto abandoned = simulation::SimulationSession::create(client, *prepared, block, controls());
    if (!abandoned || !(*abandoned)->advance()) {
        return 14;
    }
    // Destruction does not invalidate the outstanding callback's own state.
    // Move the unique owner out of expected, then destroy it before completion.
    auto owner = std::move(*abandoned);
    owner.reset();
    if (!backend.finish(response(9, R"("0x14a34")"))) {
        return 15;
    }
    const auto rpcFailure = [](const auto& result, auto cause, transport::Delivery delivery) {
        if (result) {
            return false;
        }
        const auto* failure = std::get_if<client::Failure>(&result.error());
        return failure && failure->delivery == delivery &&
               std::holds_alternative<decltype(cause)>(failure->cause) &&
               std::get<decltype(cause)>(failure->cause) == cause;
    };
    const auto expired = simulation::SimulationSession::create(
        client, *prepared, block, {.deadline = transport::Clock::now()});
    if (!expired ||
        !rpcFailure(
            (*expired)->advance(),
            transport::Error::DeadlineExceeded,
            transport::Delivery::NotSent) ||
        backend.requests.size() != 9) {
        return 16;
    }
    std::stop_source cancellation;
    auto options = controls();
    options.cancellation = cancellation.get_token();
    const auto cancelled = simulation::SimulationSession::create(client, *prepared, block, options);
    if (!cancelled || !(*cancelled)->advance() || !backend.finish(response(10, R"("0x14a34")"))) {
        return 17;
    }
    cancellation.request_stop();
    if (!rpcFailure(
            (*cancelled)->advance(), transport::Error::Cancelled, transport::Delivery::NotSent) ||
        backend.requests.size() != 10) {
        return 18;
    }
    std::stop_source afterReply;
    options = controls();
    options.cancellation = afterReply.get_token();
    const auto late = simulation::SimulationSession::create(client, *prepared, block, options);
    if (!late || !(*late)->advance() || !backend.finish(response(11, R"("0x14a34")")) ||
        !(*late)->advance() || !backend.finish(response(12, R"("0x")"))) {
        return 19;
    }
    afterReply.request_stop();
    if (!rpcFailure(
            (*late)->advance(), transport::Error::Cancelled, transport::Delivery::ReplyReceived) ||
        (*late)->state() != simulation::State::Failed) {
        return 20;
    }
    const auto wrongId =
        simulation::SimulationSession::create(client, *prepared, block, controls());
    if (!wrongId || !(*wrongId)->advance() || !backend.finish(response(99, R"("0x14a34")")) ||
        !rpcFailure(
            (*wrongId)->advance(),
            codec::Error::CorrelationMismatch,
            transport::Delivery::ReplyReceived) ||
        backend.requests.size() != 13) {
        return 21;
    }
    const auto inlineSession =
        simulation::SimulationSession::create(client, *prepared, block, controls());
    backend.inlineReply.emplace(response(14, R"("0x14a34")"));
    if (!inlineSession || !(*inlineSession)->advance() || backend.pending) {
        return 22;
    }
    backend.inlineReply.emplace(response(15, R"("0x")"));
    if (!(*inlineSession)->advance() || backend.pending) {
        return 23;
    }
    const auto inlineResult = (*inlineSession)->advance();
    if (!inlineResult || !*inlineResult || !(**inlineResult).output.empty()) {
        return 24;
    }
    const auto oversized =
        simulation::SimulationSession::create(client, *prepared, block, controls());
    if (!oversized || !(*oversized)->advance() || !backend.finish(response(16, R"("0x14a34")")) ||
        !(*oversized)->advance() ||
        !backend.finish(response(
            17, "\"0x" + std::string(2 * (simulation::maximumReturnDataSize + 1), 'a') + "\"")) ||
        !error((*oversized)->advance(), simulation::Error::InvalidCallReply)) {
        return 25;
    }
    return 0;
}
