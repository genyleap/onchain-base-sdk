#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <memory>
#include <optional>
#include <span>
#include <stop_token>
#include <string>
#include <string_view>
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

class ScriptedTransport final : public transport::Transport {
public:
    [[nodiscard]] auto submit(transport::Request request, transport::Completion completion)
        -> std::expected<void, transport::Error> override
    {
        if (pending || !completion) {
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

}

int main()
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
