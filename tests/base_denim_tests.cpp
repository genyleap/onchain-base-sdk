#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <variant>

import onchain.core;
import onchain.evm.events;
import onchain.rpc.codec;
import onchain.base.denim;

namespace {

namespace core = onchain::core;
namespace denim = onchain::base::denim;
namespace events = onchain::evm::events;
namespace codec = onchain::rpc::codec;

auto chain() -> core::UInt256
{
    return core::UInt256::fromQuantity("0x2105").value();
}

auto hash(std::uint8_t value) -> core::Hash256
{
    core::Hash256::Bytes bytes{};
    bytes.fill(value);
    return core::Hash256{bytes};
}

auto header(std::string_view height, std::uint8_t id, std::uint8_t parent,
    std::string_view seconds, std::string_view extra = {}) -> std::string
{
    return R"({"number":")" + std::string{height} + R"(","hash":")" + hash(id).toHex() +
        R"(","parentHash":")" + hash(parent).toHex() + R"(","timestamp":")" +
        std::string{seconds} + "\"" + std::string{extra} + "}";
}

auto timestamps() -> int
{
    const auto current = denim::decodeHeader(chain(),
        {header("0x20", 2, 1, "0x2a", R"(,"timestampMs":"0xa4d8")")});
    const auto historical = denim::decodeHeader(chain(),
        {header("0x20", 2, 1, "0x2a")});
    if (!current || current->timestampSeconds != 42 ||
        current->timestampMilliseconds != 42200 ||
        current->header.position.number != 32 ||
        current->header.position.hash != hash(2) ||
        !historical || historical->timestampMilliseconds) {
        return 1;
    }
    for (const auto extra : {R"(,"timestampMs":"0xa4d9")", R"(,"timestampMs":"0xa8c0")",
             R"(,"timestampMs":"0x0a4d8")", R"(,"timestampMs":"0x10000000000000000")",
             R"(,"timestampMs":null)", R"(,"timestampMs":42200)",
             R"(,"timestampMs":"0xa4d8","timestampMs":"0xa4d8")"}) {
        if (denim::decodeHeader(chain(), {header("0x20", 2, 1, "0x2a", extra)})) {
            return 2;
        }
    }
    if (denim::decodeHeader(chain(), {header("0x20", 0, 1, "0x2a")}) ||
        denim::decodeHeader(chain(), {header("0x20", 2, 0, "0x2a")}) ||
        denim::decodeHeader(chain(), {header("0x20", 2, 1, "0x02a")}) ||
        denim::decodeHeader(chain(), {header("0x20", 2, 1, "0x10000000000000000")}) ||
        denim::decodeHeader(core::UInt256{}, {header("0x20", 2, 1, "0x2a")}) ||
        denim::decodeHeader(chain(), {"null"})) {
        return 3;
    }
    const auto testnet = core::UInt256::fromQuantity("0x14a34").value();
    if (!denim::decodeHeader(testnet, {header("0x20", 2, 1, "0x2a")})) {
        return 4;
    }
    return 0;
}

auto continuity() -> int
{
    const denim::TimedHeader first{{{chain(), 32, hash(2)}, hash(1)}, 42, 42800};
    const denim::TimedHeader second{{{chain(), 33, hash(3)}, hash(2)}, 43, 43000};
    const denim::TimedHeader third{{{chain(), 34, hash(4)}, hash(3)}, 43, 43200};
    auto cursor = events::BlockCursor::start(first.header);
    if (!cursor || !denim::validateAdjacent(first, second) ||
        !denim::validateAdjacent(second, third) ||
        !cursor->observe(second.header) || !cursor->observe(third.header) ||
        cursor->observe(third.header) != events::Observation::Duplicate) {
        return 5;
    }
    auto changed = second;
    changed.timestampMilliseconds = 43200;
    const auto skip = denim::validateAdjacent(first, changed);
    if (skip || skip.error() != denim::Error::InvalidCadence) {
        return 6;
    }
    changed = second;
    changed.timestampMilliseconds.reset();
    const auto missing = denim::validateAdjacent(first, changed);
    if (missing || missing.error() != denim::Error::MissingMilliseconds) {
        return 7;
    }
    changed = second;
    changed.header.parentHash = hash(9);
    const auto fork = denim::validateAdjacent(first, changed);
    if (fork || fork.error() != denim::Error::NonAdjacent ||
        denim::validateAdjacent(first, third) ||
        denim::validateAdjacent(third, second)) {
        return 8;
    }
    // Existing cursor owns fork recovery; no automatic promotion to safe/finalized.
    const auto rollback = cursor->rewind(second.header.position);
    const denim::TimedHeader replacement{{{chain(), 34, hash(8)}, hash(3)}, 43, 43200};
    if (!rollback || *rollback != 1 || !denim::validateAdjacent(second, replacement) ||
        !cursor->observe(replacement.header)) {
        return 9;
    }
    return 0;
}

auto requests() -> int
{
    const auto heads = denim::subscribeHeads();
    const auto latest = denim::latestBlock();
    const auto block = denim::blockByHash(hash(1));
    if (heads.method != "eth_subscribe" || heads.params != R"(["newHeads"])" ||
        latest.method != "eth_getBlockByNumber" || latest.params != R"(["latest",false])" ||
        !block || block->method != "eth_getBlockByHash" ||
        block->params != "[\"" + hash(1).toHex() + "\",false]" ||
        denim::blockByHash(hash(0)) ||
        !codec::encodeRequest({1}, heads.method, heads.params) ||
        !codec::encodeRequest({2}, latest.method, latest.params) ||
        !codec::encodeRequest({3}, block->method, block->params)) {
        return 10;
    }
    const auto frame = codec::decodeInbound(
        R"({"jsonrpc":"2.0","method":"eth_subscription","params":{"subscription":"0x1","result":)" +
        header("0x20", 2, 1, "0x2a", R"(,"timestampMs":"0xa4d8")") + "}}");
    if (!frame) {
        return 11;
    }
    const auto* notice = std::get_if<codec::SubscriptionNotification>(&*frame);
    if (!notice || !denim::decodeHeader(chain(), notice->result)) {
        return 12;
    }
    return 0;
}

auto stream() -> int
{
    const denim::TimedHeader first{{{chain(), 32, hash(2)}, hash(1)}, 42, 42800};
    const denim::TimedHeader second{{{chain(), 33, hash(3)}, hash(2)}, 43, 43000};
    const denim::TimedHeader third{{{chain(), 34, hash(4)}, hash(3)}, 43, 43200};
    auto cursor = denim::TimedCursor::start(first);
    if (!cursor || cursor->observe(second) != events::Observation::Advanced ||
        cursor->observe(first) != events::Observation::Duplicate ||
        cursor->tip().timestampMilliseconds != 43000) {
        return 15;
    }
    auto wrongTime = first;
    wrongTime.timestampMilliseconds = 42600;
    const auto conflict = cursor->observe(wrongTime);
    if (conflict || conflict.error() != denim::StreamFailure{denim::Error::ConflictingTimestamp} ||
        cursor->observe(third) || cursor->tip().header != second.header ||
        cursor->failure() != denim::StreamFailure{denim::Error::ConflictingTimestamp}) {
        return 16;
    }
    if (cursor->rewind(first.header.position) != 1 ||
        cursor->tip().timestampMilliseconds != 42800 ||
        cursor->observe(second) != events::Observation::Advanced ||
        cursor->observe(third) != events::Observation::Advanced) {
        return 17;
    }
    cursor->interrupt();
    if (cursor->observe(third) || cursor->rewind(third.header.position) != 0) {
        return 18;
    }
    auto bad = third;
    bad.header.position.number = 35;
    bad.header.position.hash = hash(5);
    bad.header.parentHash = hash(4);
    bad.timestampMilliseconds = 43600;
    const auto cadence = cursor->observe(bad);
    if (cadence || cadence.error() != denim::StreamFailure{denim::Error::InvalidCadence} ||
        cursor->tip().header != third.header ||
        cursor->rewind(third.header.position) != 0) {
        return 19;
    }
    const auto malformed = cursor->observe(codec::Success{"null"});
    if (malformed || !cursor->failure() || cursor->tip().header != third.header ||
        cursor->rewind(third.header.position) != 0) {
        return 20;
    }
    // More than the existing 64-block history; retained timestamps survive ring wrap.
    auto rolling = denim::TimedCursor::start(first);
    if (!rolling) {
        return 21;
    }
    auto last = first;
    for (std::uint64_t i = 1; i <= 70; ++i) {
        const auto ms = 42800 + i * 200;
        denim::TimedHeader next{{{chain(), 32 + i, hash(static_cast<std::uint8_t>(2 + i))},
            last.header.position.hash}, ms / 1000, ms};
        if (rolling->observe(next) != events::Observation::Advanced) {
            return 22;
        }
        last = next;
    }
    const events::BlockPosition retained{chain(), 40, hash(10)};
    if (rolling->rewind(retained) != 62 ||
        rolling->tip().timestampMilliseconds != 44400 ||
        rolling->rewind(first.header.position)) {
        return 23;
    }
    return 0;
}

auto projection() -> int
{
    const denim::TimedHeader block{{{chain(), 32, hash(2)}, hash(1)}, 42, 42800};
    const auto transaction = R"({"hash":")" + hash(7).toHex() +
        R"(","blockHash":")" + hash(2).toHex() +
        R"(","blockNumber":"0x20","transactionIndex":"0x3"})";
    const auto tx = denim::decodeTransaction(block, hash(7), {transaction});
    if (!tx || tx->transactionIndex != 3 || tx->block.timestampMilliseconds != 42800 ||
        tx->transactionHash != hash(7) || denim::decodeTransaction(block, hash(8), {transaction}) ||
        denim::decodeTransaction(block, hash(7), {"null"})) {
        return 24;
    }
    auto other = block;
    other.header.position.hash = hash(9);
    if (denim::decodeTransaction(other, hash(7), {transaction})) {
        return 25;
    }
    const auto log = [&](std::uint8_t txId, std::string_view index, bool removed) {
        return R"({"blockHash":")" + hash(2).toHex() +
            R"(","blockNumber":"0x20","transactionHash":")" + hash(txId).toHex() +
            R"(","logIndex":")" + std::string{index} + R"(","removed":)" +
            (removed ? "true}" : "false}");
    };
    const auto one = log(7, "0x0", false);
    const auto two = log(8, "0x1", false);
    const auto removed = log(7, "0x0", true);
    const auto value = denim::decodeLog(block, {removed});
    const auto batch = denim::decodeBlockLogs(block, {"[" + one + "," + two + "]"});
    if (!value || !value->log.removed || value->block.timestampMilliseconds != 42800 ||
        !batch || batch->size() != 2 || batch->back().log.position.logIndex != 1 ||
        batch->front().block.timestampMilliseconds != 42800 ||
        denim::decodeBlockLogs(block, {"[" + removed + "]"}) ||
        denim::decodeBlockLogs(block, {"[" + two + "," + one + "]"}) ||
        denim::decodeLog(other, {one}) || denim::decodeLog(block, {log(0, "0x0", false)})) {
        return 26;
    }
    auto historical = block;
    historical.timestampMilliseconds.reset();
    const auto old = denim::decodeLog(historical, {one});
    const auto empty = denim::decodeBlockLogs(block, {"[]"});
    if (!old || old->block.timestampMilliseconds || !empty || !empty->empty()) {
        return 27;
    }
    return 0;
}

}

auto main(int argc, char** argv) -> int
{
    if (argc != 2) {
        return 13;
    }
    const std::string_view mode{argv[1]};
    if (mode == "timestamps") {
        return timestamps();
    }
    if (mode == "continuity") {
        return continuity();
    }
    if (mode == "requests") {
        return requests();
    }
    if (mode == "stream") {
        return stream();
    }
    if (mode == "projection") {
        return projection();
    }
    return 14;
}
