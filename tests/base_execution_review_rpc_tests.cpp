#include <algorithm>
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
import onchain.base.execution_review;
import onchain.base.execution_review.rpc;
import onchain.base.gas_price_oracle;
import onchain.base.gas_price_oracle.rpc;
import onchain.evm.transaction;
import onchain.evm.transaction.signing;
import onchain.evm.transaction.rpc;
import onchain.evm.contract;
import onchain.rpc.client;
import onchain.rpc.codec;
import onchain.transport;

namespace {

namespace core = onchain::core;
namespace review = onchain::base::execution_review;
namespace rpc = review::rpc;
namespace oracle = onchain::base::gas_price_oracle;
namespace tx = onchain::evm::transaction;
namespace signing = tx::signing;
namespace client = onchain::rpc::client;
namespace codec = onchain::rpc::codec;
namespace transport = onchain::transport;

auto quantity(std::string_view text) -> core::UInt256
{
    return core::UInt256::fromQuantity(text).value();
}

auto address(std::uint8_t marker) -> core::Address
{
    core::Address::Bytes bytes{};
    bytes.fill(marker);
    return core::Address{bytes};
}

auto hash(std::uint8_t marker) -> core::Hash256
{
    core::Hash256::Bytes bytes{};
    bytes.back() = marker;
    return core::Hash256{bytes};
}

class FixtureHash final : public onchain::crypto::KeccakProvider {
public:
    auto digest(std::span<const std::byte>) const
        -> std::expected<core::Hash256, onchain::crypto::Error> override
    {
        return hash(3);
    }
};

class ScriptedTransport final : public transport::Transport {
public:
    auto submit(transport::Request request, transport::Completion completion)
        -> std::expected<void, transport::Error> override
    {
        if (pending || !completion) {
            return std::unexpected{transport::Error::Unavailable};
        }
        if (const auto valid = request.check(transport::Clock::now()); !valid) {
            return std::unexpected{valid.error()};
        }
        requests.emplace_back(request.payload());
        pending.emplace(std::move(completion));
        return {};
    }

    auto finish(std::uint64_t id, std::string_view value) -> bool
    {
        if (!pending) {
            return false;
        }
        auto completion = std::move(*pending);
        pending.reset();
        completion(R"({"jsonrpc":"2.0","id":")" + std::to_string(id) + R"(","result":)" +
            std::string{value} + "}");
        return true;
    }

    std::vector<std::string> requests;
    std::optional<transport::Completion> pending;
};

auto controls(std::stop_token cancellation = {}) -> transport::Options
{
    return {.deadline = transport::Clock::now() + std::chrono::seconds{30},
        .cancellation = cancellation};
}

auto header(core::Hash256 id) -> std::string
{
    return R"({"number":"0x63","hash":")" + id.toHex() +
        R"(","timestamp":"0x3e8","baseFeePerGas":"0x6"})";
}

auto pending(const auto& result) -> bool
{
    return result && !*result;
}

auto readFee(const oracle::rpc::Query& query, const signing::BlockObservation& block,
    std::uint8_t fee) -> std::optional<oracle::rpc::Observation>
{
    ScriptedTransport io;
    client::Client endpoint{io};
    auto made = oracle::rpc::ReadSession::create(endpoint, block.chainId,
        oracle::Profile::Isthmus, {quantity("0x63"), block.hash}, query, controls());
    if (!made) {
        return std::nullopt;
    }
    auto& session = **made;
    if (!pending(session.advance()) || !io.finish(1, R"("0x2105")") ||
        !pending(session.advance()) || !io.finish(2, "\"" + hash(fee).toHex() + "\"") ||
        !pending(session.advance()) || !io.finish(3, header(block.hash))) {
        return std::nullopt;
    }
    auto result = session.advance();
    return result ? std::move(*result) : std::nullopt;
}

auto run() -> int
{
    const signing::BlockObservation block{quantity("0x2105"), 99, hash(2)};
    const auto owner = address(4);
    ScriptedTransport io;
    client::Client endpoint{io};
    const auto made = rpc::AccountReadSession::create(endpoint, block, owner, controls());
    if (!made) {
        return 1;
    }
    auto& session = **made;
    if (!pending(session.advance()) || !pending(session.advance()) ||
        !io.finish(1, R"("0x2105")") || !pending(session.advance()) ||
        !io.finish(2, R"("0x100000")") || !pending(session.advance()) ||
        !io.finish(3, R"("0x7")") || !pending(session.advance()) ||
        !io.finish(4, header(block.hash))) {
        return 2;
    }
    const auto read = session.advance();
    if (!read || !*read || session.phase() != rpc::Phase::Complete || session.advance() ||
        (**read).block != block || (**read).sender != owner || (**read).nonce != 7 ||
        (**read).balanceWei != quantity("0x100000") ||
        (**read).timestampSeconds != 1000 || (**read).baseFeePerGas != quantity("0x6")) {
        return 3;
    }
    const auto account = **read;
    const auto params = "[\"" + owner.toHex() + R"(",{"blockHash":")" + block.hash.toHex() +
        R"(","requireCanonical":true}])";
    const std::array expected{
        codec::encodeRequest({1}, "eth_chainId", "[]").value(),
        codec::encodeRequest({2}, "eth_getBalance", params).value(),
        codec::encodeRequest({3}, "eth_getTransactionCount", params).value(),
        codec::encodeRequest({4}, "eth_getBlockByNumber", R"(["0x63",false])").value()};
    if (!std::ranges::equal(io.requests, expected)) {
        return 4;
    }
    // A canonicality failure and a uint64 overflow must be terminal.
    for (const bool overflow : {false, true}) {
        ScriptedTransport bad;
        client::Client ep{bad};
        const auto other = rpc::AccountReadSession::create(ep, block, owner, controls());
        if (!other || !pending((*other)->advance()) || !bad.finish(1, R"("0x2105")") ||
            !pending((*other)->advance()) || !bad.finish(2, R"("0x1")") ||
            !pending((*other)->advance()) ||
            !bad.finish(3, overflow ? R"("0x10000000000000000")" : R"("0x7")")) {
            return 5;
        }
        if (!overflow && (!pending((*other)->advance()) || !bad.finish(4, header(hash(9))))) {
            return 6;
        }
        if ((*other)->advance() || (*other)->phase() != rpc::Phase::Failed || (*other)->advance()) {
            return 7;
        }
    }
    const onchain::evm::contract::Target target{block.chainId, address(9)};
    const review::Terms terms{{target, {0x12, 0x34, 0x56, 0x78}}, owner,
        quantity("0x64"), 7, 100000, quantity("0x2"), quantity("0xa"),
        quantity("0x12c"), quantity("0xc8"), quantity("0xf4498"), 1100,
        {{address(1), owner, {}, quantity("0x5a")}}};
    const tx::Fields fields{target.chainId, terms.nonce, terms.maxPriorityFeePerGas,
        terms.maxFeePerGas, terms.gasLimit, target.address, terms.valueWei, terms.call.calldata};
    const FixtureHash provider;
    const auto prepared = signing::PreparedTransaction::capture(block.chainId, fields, owner, provider);
    if (!prepared) {
        return 8;
    }
    ScriptedTransport simIo;
    client::Client simClient{simIo};
    const auto sim = tx::rpc::SimulationSession::create(simClient, *prepared, block, controls());
    if (!sim || !pending((*sim)->advance()) || !simIo.finish(1, R"("0x2105")") ||
        !pending((*sim)->advance()) || !simIo.finish(2, R"("0x")")) {
        return 9;
    }
    const auto simulated = (*sim)->advance();
    if (!simulated || !*simulated) {
        return 10;
    }
    const auto preimage = prepared->preimage();
    const auto l1 = readFee(oracle::rpc::L1Fee{preimage}, block, 250);
    const auto op = readFee(oracle::rpc::OperatorFee{quantity("0x13880")}, block, 100);
    if (!l1 || !op) {
        return 11;
    }
    const std::array effects{review::AssetEffect{address(1), owner, {}, quantity("0x5f")}};
    const rpc::SupplementalEvidence supplemental{(**simulated).evidence, 80000, effects};
    const auto captured = rpc::capture(terms, **simulated, account, *l1, *op, supplemental, 1000);
    if (!captured || captured->economics().estimatedDebitWei != quantity("0x9c5c2") ||
        captured->economics().budgetedDebitWei != quantity("0xf4498") ||
        !captured->approve(captured->observation(), 1001, review::Decision::Approve)) {
        return 12;
    }
    auto changed = account;
    changed.baseFeePerGas = quantity("0xb");
    if (rpc::capture(terms, **simulated, changed, *l1, *op, supplemental, 1000)) {
        return 13;
    }
    changed = account;
    changed.baseFeePerGas = quantity("0x9");
    const auto capped = rpc::capture(terms, **simulated, changed, *l1, *op, supplemental, 1000);
    if (!capped || capped->observation().estimatedPricePerGas != quantity("0xa")) {
        return 14;
    }
    auto badOracle = *l1;
    badOracle.call.calldata.back() ^= 1;
    if (rpc::capture(terms, **simulated, account, badOracle, *op, supplemental, 1000) ||
        rpc::capture(terms, **simulated, account, *op, *l1, supplemental, 1000)) {
        return 15;
    }
    badOracle = *op;
    badOracle.block.hash = hash(8);
    if (rpc::capture(terms, **simulated, account, *l1, badOracle, supplemental, 1000)) {
        return 16;
    }
    auto wrongTerms = terms;
    wrongTerms.valueWei = {};
    if (rpc::capture(wrongTerms, **simulated, account, *l1, *op, supplemental, 1000)) {
        return 17;
    }
    const auto independentlyCaptured = signing::PreparedTransaction::capture(block.chainId, fields, owner, provider);
    if (!independentlyCaptured) {
        return 18;
    }
    const auto evidence = signing::SimulationEvidence::record(*independentlyCaptured, block,
        signing::SimulationOutcome::Succeeded);
    if (!evidence || rpc::capture(terms, **simulated, account, *l1, *op,
        {*evidence, 80000, effects}, 1000)) {
        return 19;
    }
    return 0;
}

}

auto main() -> int
{
    return run();
}
