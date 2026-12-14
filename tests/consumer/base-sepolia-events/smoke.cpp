#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <expected>
#include <memory>
#include <optional>
#include <print>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <variant>
#include <vector>

import onchain.core;
import onchain.base.denim;
import onchain.evm.events;
import onchain.evm.events.rpc;
import onchain.rpc.client;
import onchain.rpc.codec;
import onchain.transport;
import onchain.transport.https;

namespace {

namespace core = onchain::core;
namespace denim = onchain::base::denim;
namespace events = onchain::evm::events;
namespace read = onchain::evm::events::rpc;
namespace rpc = onchain::rpc::client;
namespace codec = onchain::rpc::codec;
namespace transport = onchain::transport;
using transport::Clock;

constexpr std::string_view hostname{"sepolia.base.org"};

auto selectedChain() -> core::UInt256
{
    return *core::UInt256::fromQuantity("0x14a34");
}

// Test-local stream identity: unfiltered block logs on the selected chain.
auto streamId() noexcept -> core::Hash256
{
    core::Hash256::Bytes bytes{};
    bytes.back() = 1;
    return core::Hash256{bytes};
}

auto query(
    rpc::Client& client,
    transport::HttpsTransport& backend,
    std::string_view method,
    std::string_view params,
    Clock::time_point deadline) -> std::optional<codec::Success>
{
    auto reply = std::make_shared<std::optional<rpc::Result>>();
    const auto accepted = client.submit(
        method,
        params,
        {.deadline = deadline, .replyLimit = codec::maximumMessageSize},
        [reply](rpc::Result result) noexcept {
            reply->emplace(std::move(result));
        });
    if (!accepted) {
        std::println(stderr, "{} dispatch rejected", method);
        return std::nullopt;
    }
    while (Clock::now() < deadline && (!*reply || !backend.idle())) {
        backend.poll();
        std::this_thread::sleep_for(std::chrono::milliseconds{1});
    }
    if (!*reply || !backend.idle()) {
        backend.cancel();
        std::println(stderr, "{} deadline or drain failed", method);
        return std::nullopt;
    }
    if (!**reply) {
        std::println(stderr, "{} RPC failure category={}", method, (**reply).error().cause.index());
        return std::nullopt;
    }
    if (const auto* success = std::get_if<codec::Success>(&***reply)) {
        return *success;
    }
    std::println(stderr, "{} remote error", method);
    return std::nullopt;
}

auto readBlock(
    rpc::Client& client,
    transport::HttpsTransport& backend,
    const core::Hash256& hash,
    Clock::time_point deadline) -> std::optional<read::BlockBatch>
{
    read::BlockReadSession session{
        client,
        selectedChain(),
        hash,
        {.deadline = deadline, .replyLimit = codec::maximumMessageSize}};
    while (Clock::now() < deadline) {
        backend.poll();
        if (backend.idle()) {
            auto result = session.advance();
            if (!result) {
                std::println(
                    stderr, "BlockReadSession failure category={}", result.error().index());
                return std::nullopt;
            }
            if (*result) {
                return std::move(**result);
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds{1});
    }
    backend.cancel();
    std::println(stderr, "BlockReadSession deadline expired");
    return std::nullopt;
}

bool replay(const read::BlockBatch& parent, const read::BlockBatch& tip)
{
    auto cursor = events::BlockLogCursor::start(parent.header, parent.logs);
    if (!cursor || cursor->observe(tip.header, tip.logs) != events::Observation::Advanced ||
        cursor->observe(tip.header, tip.logs) != events::Observation::Duplicate) {
        return false;
    }
    const auto snapshot = cursor->checkpoint();
    if (!snapshot || snapshot->size() != 2) {
        return false;
    }
    const auto bytes = events::encodeCheckpoint(selectedChain(), streamId(), *snapshot);
    if (!bytes) {
        return false;
    }
    const auto decoded = events::decodeCheckpoint(selectedChain(), streamId(), *bytes);
    if (!decoded) {
        return false;
    }
    auto restored = events::BlockLogCursor::restore(selectedChain(), *decoded);
    const std::array path{tip.header, parent.header};
    if (!restored || restored->failure() != events::CursorError::RecoveryRequired ||
        restored->observe(tip.header, tip.logs)) {
        return false;
    }
    const auto plan = restored->planRecovery(tip.header.position.number, path);
    return plan && plan->ancestor == tip.header.position && plan->discardedBlocks == 0 &&
           restored->rewind(plan->ancestor) == std::size_t{0} &&
           restored->observe(parent.header, parent.logs) == events::Observation::Duplicate &&
           restored->observe(tip.header, tip.logs) == events::Observation::Duplicate &&
           restored->tip() == tip.header && !restored->failure();
}

int live()
{
    auto backend = transport::HttpsTransport::createResolved({.hostname = std::string{hostname}});
    if (!backend) {
        return 2;
    }
    rpc::Client client{**backend};
    const auto deadline = Clock::now() + std::chrono::seconds{75};
    const auto chainReply = query(client, **backend, "eth_chainId", "[]", deadline);
    if (!chainReply || chainReply->json != R"("0x14a34")") {
        std::println(stderr, "Wrong or unavailable chain");
        return 3;
    }
    const auto reply =
        query(client, **backend, "eth_getBlockByNumber", R"(["finalized",false])", deadline);
    if (!reply) {
        return 4;
    }
    const auto header = read::decodeHeader(selectedChain(), *reply);
    if (!header || header->position.number == 0) {
        return 5;
    }
    const auto parent = readBlock(client, **backend, header->parentHash, deadline);
    if (!parent) {
        return 6;
    }
    const auto tip = readBlock(client, **backend, header->position.hash, deadline);
    if (!tip || tip->header != *header || !replay(*parent, *tip)) {
        return 6;
    }
    std::println(
        "endpoint=https://{} chainId=0x14a34 parent={} hash={} logs={} tip={} hash={} logs={} checkpoint=restored duplicate=verified",
        hostname,
        parent->header.position.number,
        parent->header.position.hash.toHex(),
        parent->logs.size(),
        tip->header.position.number,
        tip->header.position.hash.toHex(),
        tip->logs.size());
    return 0;
}

// Bounded live HTTP observation and backfill, not a WebSocket subscription.
int denimLive()
{
    auto backend = transport::HttpsTransport::createResolved({.hostname = std::string{hostname}});
    if (!backend) {
        return 20;
    }
    rpc::Client client{**backend};
    const auto deadline = Clock::now() + std::chrono::seconds{75};
    const auto chain = query(client, **backend, "eth_chainId", "[]", deadline);
    if (!chain || chain->json != R"("0x14a34")") {
        return 21;
    }
    const auto fetch = [&](const denim::Request& plan) -> std::optional<denim::TimedHeader> {
        const auto result = query(client, **backend, plan.method, plan.params, deadline);
        if (!result) {
            return std::nullopt;
        }
        const auto decoded = denim::decodeHeader(selectedChain(), *result);
        if (!decoded || !decoded->timestampMilliseconds) {
            std::println(stderr, "Missing or invalid millisecond metadata");
            return std::nullopt;
        }
        return *decoded;
    };
    const auto latest = fetch(denim::latestBlock());
    if (!latest) {
        return 22;
    }
    // Follow the hash-linked history, not guessed heights or timestamps.
    constexpr std::size_t history = 12;
    std::vector<denim::TimedHeader> path{*latest};
    path.reserve(history);
    while (path.size() < history) {
        const auto plan = denim::blockByHash(path.back().header.parentHash);
        const auto parent = plan ? fetch(*plan) : std::nullopt;
        if (!parent || !denim::validateAdjacent(*parent, path.back())) {
            return 23;
        }
        path.push_back(*parent);
    }
    auto cursor = denim::TimedCursor::start(path.back());
    if (!cursor) {
        return 24;
    }
    for (std::size_t index = path.size() - 1; index > 0; --index) {
        if (cursor->observe(path[index - 1]) != events::Observation::Advanced) {
            return 25;
        }
    }
    cursor->interrupt();
    if (cursor->observe(path.front()) || cursor->tip().header != latest->header ||
        cursor->rewind(path[2].header.position) != std::size_t{2} ||
        cursor->observe(path[1]) != events::Observation::Advanced ||
        cursor->observe(path[0]) != events::Observation::Advanced ||
        cursor->observe(path[0]) != events::Observation::Duplicate) {
        return 26;
    }

    // Re-read latest and backfill a bounded gap. Reject an unlinked branch;
    // this smoke does not claim to have observed a real chain reorganization.
    std::this_thread::sleep_for(std::chrono::milliseconds{400});
    const auto next = fetch(denim::latestBlock());
    if (!next || next->header.position.number <= latest->header.position.number) {
        return 27;
    }
    std::vector<denim::TimedHeader> backfill{*next};
    constexpr std::size_t backfillLimit = 48;
    while (backfill.back().header.parentHash != latest->header.position.hash) {
        if (backfill.size() >= backfillLimit ||
            backfill.back().header.position.number <= latest->header.position.number) {
            return 28;
        }
        const auto plan = denim::blockByHash(backfill.back().header.parentHash);
        const auto parent = plan ? fetch(*plan) : std::nullopt;
        if (!parent || !denim::validateAdjacent(*parent, backfill.back())) {
            return 29;
        }
        backfill.push_back(*parent);
    }
    for (auto item = backfill.rbegin(); item != backfill.rend(); ++item) {
        if (cursor->observe(*item) != events::Observation::Advanced) {
            return 30;
        }
    }
    if (cursor->tip().header != next->header || cursor->failure()) {
        return 31;
    }
    std::println("Denim live chain=0x14a34 anchor={} firstTip={} finalTip={} adjacent={} recovery=simulated-interruption-rewind-backfill intervalMs=200",
        path.back().header.position.number, latest->header.position.number,
        next->header.position.number, history - 1 + backfill.size());
    return 0;
}

int offline()
{
    const auto parentHash = *core::Hash256::fromHex(
        "0x0000000000000000000000000000000000000000000000000000000000000001");
    const auto tipHash = *core::Hash256::fromHex(
        "0x0000000000000000000000000000000000000000000000000000000000000002");
    const auto zeroHash = core::Hash256{core::Hash256::Bytes{}};
    const read::BlockBatch parent{{{selectedChain(), 1, parentHash}, zeroHash}, {}};
    const read::BlockBatch tip{
        {{selectedChain(), 2, tipHash}, parentHash},
        {{{selectedChain(), 2, tipHash}, parentHash, 0}}};
    auto wrong = tip;
    wrong.header.parentHash = zeroHash;
    return replay(parent, tip) && !replay(parent, wrong) ? 0 : 7;
}

}

int main(int argc, char** argv)
{
    if (argc == 2 && std::string_view{argv[1]} == "--offline") {
        return offline();
    }
    if (argc == 2 && std::string_view{argv[1]} == "--live") {
        return live();
    }
    if (argc == 2 && std::string_view{argv[1]} == "--denim") {
        return denimLive();
    }
    return 1;
}
