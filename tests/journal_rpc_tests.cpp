#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <csignal>
#include <cstdlib>
#include <filesystem>
#include <functional>
#include <system_error>

#include <sys/wait.h>
#include <unistd.h>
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
import onchain.evm.transaction.journal;
import onchain.evm.account.bundler;
import onchain.evm.account.operation;
import onchain.rpc.client;
import onchain.rpc.codec;
import onchain.transport;

namespace {

namespace crypto = onchain::crypto;
namespace tx = onchain::evm::transaction;
namespace signing = tx::signing;
namespace simulation = tx::rpc;
namespace bundler = onchain::evm::account::bundler;
namespace operation = onchain::evm::account::operation;
namespace fs = std::filesystem;
using tx::journal::FileJournal;
namespace client = onchain::rpc::client;
namespace codec = onchain::rpc::codec;
namespace transport = onchain::transport;

using onchain::core::Address;
using onchain::core::Hash256;
using onchain::core::UInt256;

class FixtureHash final : public onchain::crypto::KeccakProvider {
public:
    [[nodiscard]] auto digest(std::span<const std::byte> bytes) const
        -> std::expected<Hash256, onchain::crypto::Error> override
    {
        Hash256::Bytes hash{};
        if (bytes.size() == 97 || bytes.size() == 161) {
            for (std::size_t i{}; i < bytes.size(); ++i) {
                hash[i % hash.size()] ^= std::to_integer<std::uint8_t>(bytes[i]);
            }
        }
        return Hash256{hash};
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

class OperationHash final : public crypto::KeccakProvider {
public:
    [[nodiscard]] auto digest(std::span<const std::byte>) const
        -> std::expected<Hash256, crypto::Error> override
    {
        Hash256::Bytes bytes{};
        bytes.fill(0x5a);
        return Hash256{bytes};
    }
};

class OperationSigner final : public bundler::AccountSigner {
public:
    [[nodiscard]] auto sign(const bundler::ApprovedOperation&)
        -> std::expected<std::vector<std::uint8_t>, bundler::SignatureProviderError> override
    {
        std::vector<std::uint8_t> signature(65);
        signature[31] = 1;
        signature[63] = 1;
        signature.back() = 27;
        return signature;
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

struct TempDirectory final {
    fs::path path;

    ~TempDirectory()
    {
        std::error_code error;
        fs::remove_all(path, error);
    }
};

int recover(const signing::RecoveryRecord& record, const signing::BlockObservation& block)
{
    // This code has no SignedTransaction, approval, or signer parameter.
    ScriptedTransport backend;
    client::Client rpc{backend};
    simulation::RecoveryObservationSession session{rpc, record, block, controls()};
    const auto identity = record.identity();
    const auto receipt = std::string{R"({"transactionHash":")"} + identity.hash.value.toHex() +
                         R"(","from":")" + identity.sender.toHex() +
                         R"(","blockNumber":"0x2a","blockHash":")" + block.hash.toHex() +
                         R"(","status":"0x1"})";
    const auto observed = std::string{R"({"number":"0x2a","hash":")"} + block.hash.toHex() + "\"}";
    if (!session.advance() || !backend.finish(response(1, R"("0x14a34")")) || !session.advance() ||
        !backend.finish(response(2, receipt)) || !session.advance() ||
        !backend.finish(response(3, observed)) || !session.advance() ||
        !backend.finish(response(4, observed)) || !session.advance() ||
        !backend.finish(response(5, R"("0x8")"))) {
        return 20;
    }
    const auto result = session.advance();
    if (!result || !*result || !(**result).receipt ||
        (**result).hash.value != identity.hash.value || (**result).sender != identity.sender ||
        (**result).transactionNonce != identity.nonce || (**result).accountNonce != 8 ||
        (**result).receipt->block != block ||
        (**result).receipt->outcome != signing::ReceiptOutcome::Succeeded ||
        backend.requests.size() != 5 ||
        std::ranges::any_of(backend.requests, [](const auto& request) {
            return request.find("eth_send") != std::string::npos;
        })) {
        return 21;
    }
    return 0;
}

}

int main()
{
    std::array<char, 40> pattern{"/tmp/onchain-restart-XXXXXX"};
    const auto* root = ::mkdtemp(pattern.data());
    if (!root) {
        return 1;
    }
    const TempDirectory temporary{root};
    const FixtureHash hash;
    const FixtureRecovery recovery;
    FixtureSigner signer;
    const auto chain = UInt256::fromQuantity("0x14a34");
    const auto blockHash =
        Hash256::fromHex("0xaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa");
    const Address sender{Address::Bytes{}};
    if (!chain || !blockHash) {
        return 2;
    }
    const signing::BlockObservation block{.chainId = *chain, .number = 42, .hash = *blockHash};
    const tx::Fields fields{.chainId = *chain, .nonce = 7, .gasLimit = 1};
    const auto prepared = signing::PreparedTransaction::capture(*chain, fields, sender, hash);
    if (!prepared) {
        return 3;
    }
    const auto evidence = signing::SimulationEvidence::record(
        *prepared, block, signing::SimulationOutcome::Succeeded);
    if (!evidence) {
        return 4;
    }
    const auto approved = signing::ApprovedTransaction::approve(
        *prepared, *evidence, block, signing::ApprovalDecision::Approve);
    if (!approved) {
        return 5;
    }
    const auto verified =
        signing::VerifiedSignature::request(*approved, block, signer, hash, recovery);
    if (!verified) {
        return 6;
    }
    const auto envelope = signing::SignedTransaction::assemble(*verified, hash);
    if (!envelope || signer.calls != 1) {
        return 7;
    }
    // This subprocess uses a real journal but only synthetic RPC and crypto.
    // SIGKILL after accepted mock dispatch ensures no session/descriptor destructor runs.
    const auto child = ::fork();
    if (child == 0) {
        const auto journal = FileJournal::open(temporary.path.string(), hash);
        if (!journal) {
            ::_exit(8);
        }
        ScriptedTransport backend;
        client::Client rpc{backend};
        signing::SubmissionTracker tracker{*envelope};
        simulation::JournaledSubmissionSession session{rpc, tracker, **journal, controls()};
        if (!session.advance(block, signing::SubmissionDecision::Authorize)) {
            ::_exit(9);
        }
        const auto stored = (*journal)->load(*chain, sender, 7);
        if (!stored || !*stored ||
            (**stored).identity() != signing::RecoveryRecord::capture(*envelope).identity() ||
            backend.requests.size() != 1 || !backend.finish(response(1, R"("0x14a34")")) ||
            !session.advance(block, signing::SubmissionDecision::Authorize) ||
            session.phase() != simulation::SubmissionPhase::SubmissionPending ||
            backend.requests.size() != 2 ||
            backend.requests.back().find("eth_sendRawTransaction") == std::string::npos) {
            ::_exit(10);
        }
        static_cast<void>(::raise(SIGKILL));
        ::_exit(11);
    }
    int status{};
    if (child <= 0 || ::waitpid(child, &status, 0) != child || !WIFSIGNALED(status) ||
        WTERMSIG(status) != SIGKILL) {
        return 12;
    }
    const auto reopened = FileJournal::open(temporary.path.string(), hash);
    if (!reopened) {
        return 13;
    }
    const auto stored = (*reopened)->load(*chain, sender, 7);
    if (!stored || !*stored ||
        (**stored).identity() != signing::RecoveryRecord::capture(*envelope).identity()) {
        return 14;
    }
    if (const auto result = recover(**stored, block); result != 0) {
        return result;
    }
    ScriptedTransport backend;
    client::Client rpc{backend};
    signing::SubmissionTracker restarted{*envelope};
    simulation::JournaledSubmissionSession duplicate{rpc, restarted, **reopened, controls()};
    const auto result = duplicate.advance(block, signing::SubmissionDecision::Authorize);
    if (result || !std::holds_alternative<signing::JournalError>(result.error()) ||
        std::get<signing::JournalError>(result.error()) != signing::JournalError::AlreadyReserved ||
        !backend.requests.empty() || signer.calls != 1) {
        return 15;
    }

    // Passive user-operation recovery using the same native journal.
    // All providers and operation fields here are synthetic, with no dispatch.
    const OperationHash operationHash;
    OperationSigner operationSigner;
    Address::Bytes accountBytes{};
    accountBytes.fill(0x33);
    const Address account{accountBytes};
    Address::Bytes entryBytes{};
    entryBytes.fill(0x22);
    const Address entry{entryBytes};
    Address::Bytes ownerBytes{};
    ownerBytes.fill(0x5a);
    const Address owner{ownerBytes};
    Address::Bytes sponsorBytes{};
    sponsorBytes.fill(0x44);
    const Address sponsor{sponsorBytes};
    const auto nonce = UInt256::fromQuantity("0x10000000000000007").value();
    const auto sponsorData = operation::packPaymaster(sponsor, UInt256{}, UInt256{}, {});
    if (!sponsorData) {
        return 30;
    }
    const bundler::Domain domain{*chain, entry, bundler::Version::V09};
    const bundler::BlockObservation operationBlock{*chain,
        UInt256::fromQuantity("0x2a").value(), *blockHash};
    const operation::PackedOperation input{account, nonce, {}, {}, {}, {}, {}, {}, {}, *sponsorData};
    const auto captured = bundler::PreparedOperation::capture(domain, input, {}, operationHash);
    if (!captured) {
        return 31;
    }
    const auto simulated = bundler::SimulationEvidence::record(*captured, operationBlock,
        bundler::SimulationOutcome::Succeeded);
    if (!simulated) {
        return 32;
    }
    const auto authorized = bundler::ApprovedOperation::approve(*captured, *simulated,
        operationBlock, bundler::ApprovalDecision::Approve);
    if (!authorized) {
        return 33;
    }
    const bundler::DirectOwnerVerifier verifier{
        {domain, operationBlock, account, owner}, std::cref(recovery), std::cref(operationHash)};
    const auto signedOperation = bundler::SignedOperation::request(*authorized, operationBlock,
        operationSigner, verifier);
    if (!signedOperation) {
        return 34;
    }
    const auto identity = signedOperation->receiptIdentity();
    if (identity.chainId != *chain || identity.entryPoint != entry || identity.sender != account ||
        identity.nonce != nonce || identity.paymaster != sponsor ||
        identity.userOpHash != signedOperation->lookup().userOpHash) {
        return 35;
    }
    const tx::journal::UserOperationRecord operationRecord{
        {identity.chainId, identity.entryPoint, identity.sender, identity.nonce},
        identity.userOpHash, identity.paymaster};
    if (!(*reopened)->reserve(operationRecord)) {
        return 36;
    }
    const auto recoveredJournal = FileJournal::open(temporary.path.string(), hash);
    if (!recoveredJournal) {
        return 37;
    }
    const auto recoveredOperation = (*recoveredJournal)->load(operationRecord.key);
    if (!recoveredOperation || !*recoveredOperation || **recoveredOperation != operationRecord) {
        return 38;
    }
    const auto& saved = **recoveredOperation;
    const bundler::ReceiptIdentity expected{saved.key.chainId, saved.userOpHash,
        saved.key.entryPoint, saved.key.sender, saved.key.nonce, saved.paymaster};
    const auto receiptPlan = bundler::receiptRequest(expected.userOpHash);
    const auto absent = bundler::decodeReceipt(expected, {"null"});
    const auto receiptJson = R"({"userOpHash":")" + identity.userOpHash.toHex() +
        R"(","entryPoint":")" + entry.toHex() + R"(","sender":")" + account.toHex() +
        R"(","nonce":")" + nonce.toQuantity() + R"(","paymaster":")" + sponsor.toHex() +
        R"(","actualGasCost":"0x100","actualGasUsed":"0x80","success":true,"receipt":{"transactionHash":")" +
        blockHash->toHex() + R"(","blockHash":")" + blockHash->toHex() +
        R"(","blockNumber":"0x2a","status":"0x1"}})";
    const auto included = bundler::decodeReceipt(expected, {receiptJson});
    auto conflictingIdentity = expected;
    conflictingIdentity.paymaster.reset();
    const auto conflicting = bundler::decodeReceipt(conflictingIdentity, {receiptJson});
    const auto duplicateReservation = (*recoveredJournal)->reserve(operationRecord);
    if (!included || !*included || !(**included).succeeded ||
        conflicting || conflicting.error() != bundler::Failure{bundler::Error::IdentityMismatch} ||
        !receiptPlan || receiptPlan->method != "eth_getUserOperationReceipt" ||
        receiptPlan->params != "[\"" + identity.userOpHash.toHex() + "\"]" ||
        !absent || *absent || duplicateReservation ||
        duplicateReservation.error() != signing::JournalError::AlreadyReserved) {
        return 39;
    }
    return 0;
}
