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
    return 14;
}
