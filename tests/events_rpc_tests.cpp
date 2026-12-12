#include <array>
#include <chrono>
#include <cstdint>
#include <expected>
#include <limits>
#include <optional>
#include <stop_token>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

import onchain.core;
import onchain.evm.events;
import onchain.evm.events.rpc;
import onchain.rpc.client;
import onchain.rpc.codec;
import onchain.transport;

namespace {

namespace events = onchain::evm::events;
namespace rpc = events::rpc;
namespace codec = onchain::rpc::codec;
namespace client = onchain::rpc::client;
namespace transport = onchain::transport;

using onchain::core::Hash256;
using onchain::core::UInt256;

auto hash(std::uint8_t byte) -> Hash256
{
    Hash256::Bytes bytes{};
    bytes.back() = byte;
    return Hash256{bytes};
}

auto chain() -> UInt256
{
    UInt256::Bytes bytes{};
    bytes.back() = 1;
    return UInt256{bytes};
}

auto header(std::string_view number, Hash256 block, Hash256 parent) -> codec::Success
{
    return {
        R"({"number":")" + std::string{number} + R"(","hash":")" + block.toHex() +
        R"(","parentHash":")" + parent.toHex() + R"("})"};
}

auto log(
    std::string_view number,
    Hash256 block,
    Hash256 transaction,
    std::string_view index,
    std::string_view removed = "false") -> codec::Success
{
    return {
        R"({"blockNumber":")" + std::string{number} + R"(","blockHash":")" + block.toHex() +
        R"(","transactionHash":")" + transaction.toHex() + R"(","logIndex":")" +
        std::string{index} + R"(","removed":)" + std::string{removed} +
        R"(,"data":"0x","topics":[]})"};
}

template <typename T, typename E>
bool fails(const std::expected<T, rpc::Failure>& result, E error)
{
    return !result && result.error() == rpc::Failure{error};
}

int decode()
{
    const auto block = rpc::decodeHeader(chain(), header("0xffffffffffffffff", hash(2), hash(1)));
    if (!block || block->position.chainId != chain() ||
        block->position.number != std::numeric_limits<std::uint64_t>::max() ||
        block->position.hash != hash(2) || block->parentHash != hash(1)) {
        return 1;
    }
    const auto observed =
        rpc::decodeLog(chain(), log("0xffffffffffffffff", hash(2), hash(3), "0x0"));
    const auto removed =
        rpc::decodeLog(chain(), log("0xffffffffffffffff", hash(2), hash(3), "0x0", "true"));
    if (!observed || observed->removed || observed->position.block != block->position ||
        observed->position.transactionHash != hash(3) || observed->position.logIndex != 0 ||
        !removed || !removed->removed || removed->position != observed->position) {
        return 2;
    }
    const auto next = log("0xffffffffffffffff", hash(2), hash(4), "0xff");
    const auto first = log("0xffffffffffffffff", hash(2), hash(3), "0x0");
    const auto batch =
        rpc::decodeBlockLogs(block->position, {"[" + first.json + "," + next.json + "]"});
    const auto empty = rpc::decodeBlockLogs(block->position, {"[]"});
    return batch && batch->size() == 2 && batch->front() == observed->position &&
                   batch->back().logIndex == 255 && empty && empty->empty()
               ? 0
               : 3;
}

int invalid()
{
    const events::BlockPosition block{chain(), 1, hash(2)};
    for (const std::string_view quantity :
         {"0x", "0x00", "0x01", "1", "0X1", "0x-1", "0x+1", "0xg", "0x10000000000000000"}) {
        if (!fails(
                rpc::decodeHeader(chain(), header(quantity, hash(2), hash(1))),
                rpc::Error::InvalidHeader) ||
            !fails(
                rpc::decodeLog(chain(), log("0x1", hash(2), hash(3), quantity)),
                rpc::Error::InvalidLog)) {
            return 4;
        }
    }
    if (!fails(
            rpc::decodeHeader(UInt256{}, header("0x1", hash(2), hash(1))),
            rpc::Error::InvalidChain) ||
        !fails(
            rpc::decodeLog(UInt256{}, log("0x1", hash(2), hash(3), "0x0")),
            rpc::Error::InvalidChain) ||
        !fails(rpc::decodeBlockLogs({UInt256{}, 1, hash(2)}, {"[]"}), rpc::Error::InvalidChain) ||
        !fails(rpc::decodeHeader(chain(), {"null"}), codec::Error::InvalidResult) ||
        !fails(
            rpc::decodeHeader(chain(), {R"({"number":"0x1","hash":"0x00","parentHash":"0x00"})"}),
            rpc::Error::InvalidHeader) ||
        !fails(
            rpc::decodeLog(chain(), log("0x1", hash(2), hash(3), "0x0", "\"false\"")),
            codec::Error::InvalidResult) ||
        !fails(rpc::decodeLog(chain(), {R"({"blockNumber":null})"}), codec::Error::InvalidResult)) {
        return 5;
    }
    const auto good = log("0x1", hash(2), hash(3), "0x1");
    const auto wrongHash = log("0x1", hash(9), hash(3), "0x2");
    const auto wrongHeight = log("0x2", hash(2), hash(3), "0x2");
    const auto removed = log("0x1", hash(2), hash(3), "0x2", "true");
    const auto earlier = log("0x1", hash(2), hash(4), "0x0");
    const auto batch = [&](const codec::Success& second) -> codec::Success {
        return {"[" + good.json + "," + second.json + "]"};
    };
    if (!fails(rpc::decodeBlockLogs(block, batch(wrongHash)), rpc::Error::BlockMismatch) ||
        !fails(rpc::decodeBlockLogs(block, batch(wrongHeight)), rpc::Error::BlockMismatch) ||
        !fails(rpc::decodeBlockLogs(block, batch(removed)), rpc::Error::RemovedLog) ||
        !fails(rpc::decodeBlockLogs(block, batch(good)), rpc::Error::LogOrder) ||
        !fails(rpc::decodeBlockLogs(block, batch(earlier)), rpc::Error::LogOrder) ||
        !fails(rpc::decodeBlockLogs(block, batch({"null"})), codec::Error::InvalidResult) ||
        !fails(
            rpc::decodeBlockLogs(block, batch({R"({"x":1,"x":2})"})), codec::Error::DuplicateKey)) {
        return 6;
    }
    // A complete JSON array is still subject to the codec's stricter node budget.
    std::string oversized{"["};
    for (std::size_t index{}; index < 1024; ++index) {
        if (index != 0) {
            oversized += ',';
        }
        oversized += good.json;
    }
    oversized += ']';
    return fails(rpc::decodeBlockLogs(block, {oversized}), codec::Error::NodeLimit) ? 0 : 14;
}

int replay()
{
    const auto first = rpc::decodeHeader(chain(), header("0x1", hash(2), hash(1)));
    const auto second = rpc::decodeHeader(chain(), header("0x2", hash(3), hash(2)));
    const auto fork = rpc::decodeHeader(chain(), header("0x2", hash(4), hash(2)));
    if (!first || !second || !fork) {
        return 7;
    }
    const auto firstLogs = rpc::decodeBlockLogs(first->position, {"[]"});
    const auto secondLog = log("0x2", hash(3), hash(5), "0x0");
    const auto secondLogs = rpc::decodeBlockLogs(second->position, {"[" + secondLog.json + "]"});
    const auto forkLog = log("0x2", hash(4), hash(6), "0x0");
    const auto forkLogs = rpc::decodeBlockLogs(fork->position, {"[" + forkLog.json + "]"});
    if (!firstLogs || !secondLogs || !forkLogs) {
        return 8;
    }
    auto cursor = events::BlockLogCursor::start(*first, *firstLogs);
    if (!cursor || cursor->observe(*second, *secondLogs) != events::Observation::Advanced ||
        cursor->observe(*second, *secondLogs) != events::Observation::Duplicate) {
        return 9;
    }
    codec::SessionRouter router;
    if (!router.registerSubscription("logs")) {
        return 12;
    }
    const auto notification = log("0x2", hash(3), hash(5), "0x0", "true");
    const auto routed = router.route(
        R"({"jsonrpc":"2.0","method":"eth_subscription","params":{"subscription":"logs","result":)" +
        notification.json + "}}");
    if (!routed || !std::holds_alternative<codec::SubscriptionNotification>(*routed)) {
        return 13;
    }
    const auto removed =
        rpc::decodeLog(chain(), std::get<codec::SubscriptionNotification>(*routed).result);
    const auto reorg = cursor->observe(*fork, *forkLogs);
    if (!removed || !removed->removed || removed->position != secondLogs->front() || reorg ||
        reorg.error() != events::CursorError::Fork || cursor->tip() != *second ||
        cursor->rewind(first->position) != std::size_t{1} ||
        cursor->observe(*fork, *forkLogs) != events::Observation::Advanced) {
        return 10;
    }
    return cursor->tip() == *fork ? 0 : 11;
}

int reconnect()
{
    const auto anchor = rpc::decodeHeader(chain(), header("0x1", hash(2), hash(1)));
    const auto old = rpc::decodeHeader(chain(), header("0x2", hash(3), hash(2)));
    const auto replacement = rpc::decodeHeader(chain(), header("0x2", hash(4), hash(2)));
    const auto latest = rpc::decodeHeader(chain(), header("0x3", hash(5), hash(4)));
    if (!anchor || !old || !replacement || !latest) {
        return 40;
    }
    const auto oldLog = log("0x2", hash(3), hash(6), "0x0");
    const auto oldLogs = rpc::decodeBlockLogs(old->position, {"[" + oldLog.json + "]"});
    auto cursor = events::BlockLogCursor::start(*anchor, {});
    if (!oldLogs || !cursor || cursor->observe(*old, *oldLogs) != events::Observation::Advanced) {
        return 41;
    }

    codec::SubscriptionSession lost;
    if (!lost.subscribe(R"(["newHeads"])") ||
        !lost.receive(R"({"jsonrpc":"2.0","id":"1","result":"old"})")) {
        return 42;
    }
    const auto oldNotification =
        R"({"jsonrpc":"2.0","method":"eth_subscription","params":{"subscription":"old","result":)" +
        header("0x2", hash(3), hash(2)).json + "}}";
    if (!lost.receive(oldNotification)) {
        return 43;
    }
    lost.abandon();
    cursor->interrupt();

    codec::SubscriptionSession fresh;
    if (!fresh.subscribe(R"(["newHeads"])") ||
        !fresh.receive(R"({"jsonrpc":"2.0","id":"1","result":"new"})")) {
        return 44;
    }
    const auto newNotification =
        R"({"jsonrpc":"2.0","method":"eth_subscription","params":{"subscription":"new","result":)" +
        header("0x3", hash(5), hash(4)).json + "}}";
    if (!fresh.receive(newNotification) || lost.phase() != codec::SubscriptionPhase::Failed ||
        !lost.pop() || lost.pop()) {
        return 45;
    }
    const auto hint = fresh.pop();
    if (!hint) {
        return 46;
    }
    const auto hintHeader = rpc::decodeHeader(chain(), hint->result);
    // Notifications are hints only, never complete block batches.
    if (!hintHeader || *hintHeader != *latest || cursor->observe(*hintHeader, {}) ||
        cursor->tip() != *old) {
        return 47;
    }

    // The caller has independently attested these headers through read-only RPC.
    const std::array path{*replacement, *anchor};
    const auto plan = cursor->planRecovery(hintHeader->position.number, path);
    if (!plan || plan->ancestor != anchor->position || plan->discardedBlocks != 1 ||
        cursor->tip() != *old) {
        return 48;
    }
    const auto replacementLog = log("0x2", hash(4), hash(7), "0x0");
    const auto replacementLogs =
        rpc::decodeBlockLogs(replacement->position, {"[" + replacementLog.json + "]"});
    const auto latestLogs = rpc::decodeBlockLogs(latest->position, {"[]"});
    // External effects are rolled back before the explicit cursor rewind.
    if (!replacementLogs || !latestLogs ||
        cursor->rewind(plan->ancestor) != plan->discardedBlocks ||
        cursor->observe(*replacement, *replacementLogs) != events::Observation::Advanced ||
        cursor->observe(*latest, *latestLogs) != events::Observation::Advanced ||
        cursor->observe(*replacement, *replacementLogs) != events::Observation::Duplicate ||
        cursor->tip() != *latest || cursor->failure()) {
        return 49;
    }
    // A stale subscription ID invalidates the new connection as well.
    if (fresh.receive(oldNotification) || fresh.phase() != codec::SubscriptionPhase::Failed) {
        return 50;
    }
    return 0;
}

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
        if (inlineReply) {
            auto reply = std::move(*inlineReply);
            inlineReply.reset();
            completion(std::move(reply));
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
        auto completion = std::move(*pending);
        pending.reset();
        completion(std::move(result));
        return true;
    }

    std::vector<std::string> requests;
    std::optional<transport::Completion> pending;
    std::optional<transport::Result> inlineReply;
};

auto response(std::uint64_t id, std::string_view value) -> std::string
{
    return R"({"jsonrpc":"2.0","id":")" + std::to_string(id) + R"(","result":)" +
           std::string{value} + "}";
}

auto controls(std::stop_token cancellation = {}) -> transport::Options
{
    return {
        .deadline = transport::Clock::now() + std::chrono::seconds{30},
        .cancellation = cancellation};
}

bool pending(const std::expected<std::optional<rpc::BlockBatch>, rpc::ReadFailure>& result)
{
    return result && !*result;
}

int read()
{
    ScriptedTransport io;
    client::Client endpoint{io};
    rpc::BlockReadSession session{endpoint, chain(), hash(2), controls()};
    const auto block = header("0xa", hash(2), hash(1));
    const auto event = log("0xa", hash(2), hash(3), "0x0");
    if (!pending(session.advance()) || !pending(session.advance()) ||
        session.phase() != rpc::ReadPhase::ChainPending || io.requests.size() != 1 ||
        !io.finish(response(1, R"("0x1")")) || !pending(session.advance()) ||
        session.phase() != rpc::ReadPhase::HeaderPending || !io.finish(response(2, block.json)) ||
        !pending(session.advance()) || session.phase() != rpc::ReadPhase::LogsPending ||
        !io.finish(response(3, "[" + event.json + "]")) || !pending(session.advance()) ||
        session.phase() != rpc::ReadPhase::CanonicalPending ||
        !io.finish(response(4, block.json))) {
        return 20;
    }
    const auto result = session.advance();
    if (!result || !*result || (**result).logs.size() != 1 ||
        (**result).header.position.hash != hash(2) ||
        (**result).logs.front().transactionHash != hash(3) ||
        session.phase() != rpc::ReadPhase::Complete || session.advance()) {
        return 21;
    }
    const auto request = [](std::uint64_t id, std::string_view method, std::string_view params) {
        return codec::encodeRequest({id}, method, params);
    };
    const auto chainRequest = request(1, "eth_chainId", "[]");
    const auto blockRequest =
        request(2, "eth_getBlockByHash", "[\"" + hash(2).toHex() + "\",false]");
    const auto logsRequest =
        request(3, "eth_getLogs", "[{\"blockHash\":\"" + hash(2).toHex() + "\"}]");
    const auto canonicalRequest = request(4, "eth_getBlockByNumber", R"(["0xa",false])");
    if (!chainRequest || !blockRequest || !logsRequest || !canonicalRequest ||
        io.requests != std::vector<std::string>{
                           *chainRequest, *blockRequest, *logsRequest, *canonicalRequest}) {
        return 22;
    }
    return 0;
}

int readFailures()
{
    const auto block = header("0x1", hash(2), hash(1));
    for (const bool wrongChain : {true, false}) {
        ScriptedTransport io;
        client::Client endpoint{io};
        rpc::BlockReadSession session{endpoint, chain(), hash(2), controls()};
        if (!pending(session.advance()) ||
            !io.finish(response(1, wrongChain ? R"("0x2")" : R"("0x1")"))) {
            return 23;
        }
        auto result = session.advance();
        if (!wrongChain) {
            if (!pending(result) || !io.finish(response(2, header("0x1", hash(9), hash(1)).json))) {
                return 24;
            }
            result = session.advance();
        }
        const auto error =
            wrongChain ? rpc::ReadError::ChainMismatch : rpc::ReadError::UnexpectedHeader;
        if (result || std::get_if<rpc::ReadError>(&result.error()) == nullptr ||
            std::get<rpc::ReadError>(result.error()) != error ||
            session.phase() != rpc::ReadPhase::Failed || session.advance() ||
            io.requests.size() != (wrongChain ? 1U : 2U)) {
            return 25;
        }
    }
    {
        ScriptedTransport io;
        client::Client endpoint{io};
        rpc::BlockReadSession session{endpoint, chain(), hash(2), controls()};
        if (!pending(session.advance()) || !io.finish(response(1, R"("0x1")")) ||
            !pending(session.advance()) || !io.finish(response(2, block.json)) ||
            !pending(session.advance()) || !io.finish(response(3, "[]")) ||
            !pending(session.advance()) ||
            !io.finish(response(4, header("0x1", hash(9), hash(1)).json))) {
            return 26;
        }
        const auto result = session.advance();
        if (result || std::get_if<rpc::ReadError>(&result.error()) == nullptr ||
            std::get<rpc::ReadError>(result.error()) != rpc::ReadError::NoncanonicalBlock ||
            session.phase() != rpc::ReadPhase::Failed || io.requests.size() != 4) {
            return 27;
        }
    }
    {
        ScriptedTransport io;
        client::Client endpoint{io};
        std::stop_source stop;
        rpc::BlockReadSession session{endpoint, chain(), hash(2), controls(stop.get_token())};
        if (!pending(session.advance()) || !io.finish(response(1, R"("0x1")")) ||
            !pending(session.advance()) || !io.finish(response(2, block.json)) ||
            !pending(session.advance()) || !io.finish(response(3, "[]")) ||
            !pending(session.advance()) || !io.finish(response(4, block.json)) ||
            !stop.request_stop()) {
            return 28;
        }
        const auto result = session.advance();
        const auto* failure = result ? nullptr : std::get_if<client::Failure>(&result.error());
        if (!failure || std::get_if<transport::Error>(&failure->cause) == nullptr ||
            std::get<transport::Error>(failure->cause) != transport::Error::Cancelled ||
            session.phase() != rpc::ReadPhase::Failed || io.requests.size() != 4) {
            return 29;
        }
    }
    {
        ScriptedTransport io;
        client::Client endpoint{io};
        {
            rpc::BlockReadSession session{endpoint, chain(), hash(2), controls()};
            if (!pending(session.advance())) {
                return 30;
            }
        }
        if (!io.finish(response(1, R"("0x1")")) || io.requests.size() != 1) {
            return 31;
        }
    }
    {
        ScriptedTransport io;
        client::Client endpoint{io};
        rpc::BlockReadSession session{endpoint, chain(), hash(2), controls()};
        io.inlineReply = response(1, R"("0x1")");
        if (!pending(session.advance()) || !pending(session.advance()) ||
            session.phase() != rpc::ReadPhase::HeaderPending || io.requests.size() != 2 ||
            !io.finish(std::unexpected{transport::Failure{
                .code = transport::Error::IoFailure, .delivery = transport::Delivery::Unknown}})) {
            return 32;
        }
        const auto result = session.advance();
        const auto* failure = result ? nullptr : std::get_if<client::Failure>(&result.error());
        if (!failure || failure->delivery != transport::Delivery::Unknown ||
            std::get_if<transport::Error>(&failure->cause) == nullptr ||
            std::get<transport::Error>(failure->cause) != transport::Error::IoFailure ||
            session.phase() != rpc::ReadPhase::Failed || session.advance()) {
            return 33;
        }
    }
    {
        ScriptedTransport io;
        client::Client endpoint{io};
        rpc::BlockReadSession session{endpoint, chain(), hash(2), controls()};
        if (!pending(session.advance()) ||
            !io.finish(
                R"({"jsonrpc":"2.0","id":"1","error":{"code":-32601,"message":"unsupported"}})")) {
            return 34;
        }
        const auto result = session.advance();
        const auto* remote = result ? nullptr : std::get_if<codec::RemoteError>(&result.error());
        if (!remote || remote->code != -32601 || session.phase() != rpc::ReadPhase::Failed ||
            io.requests.size() != 1) {
            return 35;
        }
    }
    {
        ScriptedTransport io;
        client::Client endpoint{io};
        std::stop_source stop;
        if (!stop.request_stop()) {
            return 36;
        }
        rpc::BlockReadSession session{endpoint, chain(), hash(2), controls(stop.get_token())};
        const auto result = session.advance();
        const auto* failure = result ? nullptr : std::get_if<client::Failure>(&result.error());
        if (!failure || failure->delivery != transport::Delivery::NotSent ||
            std::get_if<transport::Error>(&failure->cause) == nullptr ||
            std::get<transport::Error>(failure->cause) != transport::Error::Cancelled ||
            !io.requests.empty() || session.phase() != rpc::ReadPhase::Failed) {
            return 37;
        }
    }
    return 0;
}

}

int main(int argc, char** argv)
{
    if (argc != 2) {
        return 100;
    }
    const std::string_view test{argv[1]};
    if (test == "decode") {
        return decode();
    }
    if (test == "invalid") {
        return invalid();
    }
    if (test == "replay") {
        return replay();
    }
    if (test == "read") {
        return read();
    }
    if (test == "read_failures") {
        return readFailures();
    }
    if (test == "reconnect") {
        return reconnect();
    }
    return 101;
}
