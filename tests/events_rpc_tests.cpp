#include <array>
#include <cstdint>
#include <expected>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

import onchain.core;
import onchain.evm.events;
import onchain.evm.events.rpc;
import onchain.rpc.codec;

namespace {

namespace events = onchain::evm::events;
namespace rpc = events::rpc;
namespace codec = onchain::rpc::codec;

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
    return {R"({"number":")" + std::string{number} + R"(","hash":")" + block.toHex() +
            R"(","parentHash":")" + parent.toHex() + R"("})"};
}

auto log(
    std::string_view number,
    Hash256 block,
    Hash256 transaction,
    std::string_view index,
    std::string_view removed = "false") -> codec::Success
{
    return {R"({"blockNumber":")" + std::string{number} + R"(","blockHash":")" +
            block.toHex() + R"(","transactionHash":")" + transaction.toHex() +
            R"(","logIndex":")" + std::string{index} + R"(","removed":)" +
            std::string{removed} + R"(,"data":"0x","topics":[]})"};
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
    const auto observed = rpc::decodeLog(chain(), log("0xffffffffffffffff", hash(2), hash(3), "0x0"));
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
        if (!fails(rpc::decodeHeader(chain(), header(quantity, hash(2), hash(1))),
                   rpc::Error::InvalidHeader) ||
            !fails(rpc::decodeLog(chain(), log("0x1", hash(2), hash(3), quantity)),
                   rpc::Error::InvalidLog)) {
            return 4;
        }
    }
    if (!fails(rpc::decodeHeader(UInt256{}, header("0x1", hash(2), hash(1))),
               rpc::Error::InvalidChain) ||
        !fails(rpc::decodeLog(UInt256{}, log("0x1", hash(2), hash(3), "0x0")),
               rpc::Error::InvalidChain) ||
        !fails(rpc::decodeBlockLogs({UInt256{}, 1, hash(2)}, {"[]"}), rpc::Error::InvalidChain) ||
        !fails(rpc::decodeHeader(chain(), {"null"}), codec::Error::InvalidResult) ||
        !fails(rpc::decodeHeader(chain(), {R"({"number":"0x1","hash":"0x00","parentHash":"0x00"})"}),
               rpc::Error::InvalidHeader) ||
        !fails(rpc::decodeLog(chain(), log("0x1", hash(2), hash(3), "0x0", "\"false\"")),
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
        !fails(rpc::decodeBlockLogs(block, batch({R"({"x":1,"x":2})"})), codec::Error::DuplicateKey)) {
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
    return 101;
}
