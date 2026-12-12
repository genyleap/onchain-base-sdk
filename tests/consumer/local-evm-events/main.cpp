#include <array>
#include <chrono>
#include <cstddef>
#include <cstdio>
#include <expected>
#include <optional>
#include <print>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <variant>

import onchain.core;
import onchain.evm.events;
import onchain.evm.events.rpc;
import onchain.rpc.client;
import onchain.rpc.codec;
import onchain.transport;

namespace {

namespace core = onchain::core;
namespace events = onchain::evm::events;
namespace read = onchain::evm::events::rpc;
namespace rpc = onchain::rpc::client;
namespace codec = onchain::rpc::codec;
namespace transport = onchain::transport;
using transport::Clock;

// The test-only stdio bridge is bounded and caller-polled. submit never waits for I/O.
// The supervising Python test enforces process and RPC deadlines.
auto exchange(std::string_view request) -> std::optional<std::string>
{
    std::println("{}", request);
    if (std::fflush(stdout) != 0) {
        return std::nullopt;
    }
    std::string reply;
    while (reply.size() < transport::maximumPayloadSize) {
        const auto character = std::fgetc(stdin);
        if (character == EOF) {
            return std::nullopt;
        }
        if (character == '\n') {
            return reply;
        }
        reply.push_back(static_cast<char>(character));
    }
    return std::nullopt;
}

class Bridge final : public transport::Transport {
public:
    auto submit(transport::Request request, transport::Completion completion)
        -> std::expected<void, transport::Error> override
    {
        if (m_pending || !completion) {
            return std::unexpected{transport::Error::Unavailable};
        }
        const auto checked = request.check(Clock::now());
        if (!checked) {
            return std::unexpected{checked.error()};
        }
        m_pending.emplace(Pending{std::move(request), std::move(completion)});
        return {};
    }

    void poll()
    {
        if (!m_pending) {
            return;
        }
        auto pending = std::move(*m_pending);
        m_pending.reset();
        const auto checked = pending.request.check(Clock::now());
        if (!checked) {
            pending.completion(std::unexpected{
                transport::Failure{checked.error(), transport::Delivery::NotSent}});
            return;
        }
        const auto reply = exchange(pending.request.payload());
        if (!reply || *reply == "DISCONNECTED") {
            pending.completion(std::unexpected{
                transport::Failure{transport::Error::IoFailure, transport::Delivery::Unknown}});
            return;
        }
        pending.completion(transport::acceptReply(pending.request, *reply, Clock::now()));
    }

private:
    struct Pending final {
        transport::Request request;
        transport::Completion completion;
    };

    std::optional<Pending> m_pending{};
};

auto readBlock(Bridge& bridge, rpc::Client& client, const core::UInt256& chain,
               const core::Hash256& hash) -> std::expected<read::BlockBatch, read::ReadFailure>
{
    read::BlockReadSession session{
        client, chain, hash, {.deadline = Clock::now() + std::chrono::seconds{20}}};
    for (unsigned step{}; step < 8; ++step) {
        const auto result = session.advance();
        if (!result) {
            return std::unexpected{result.error()};
        }
        if (*result) {
            return **result;
        }
        bridge.poll();
    }
    return std::unexpected{read::ReadFailure{read::ReadError::InvalidState}};
}

auto control(std::string_view command) -> std::optional<core::Hash256>
{
    const auto result = exchange(command);
    if (!result) {
        return std::nullopt;
    }
    const auto hash = core::Hash256::fromHex(*result);
    if (!hash) {
        return std::nullopt;
    }
    return *hash;
}

int run()
{
    const auto chain = core::UInt256::fromQuantity("0x7a69");
    const auto anchorHash = control("ANCHOR");
    const auto originalHash = control("ORIGINAL");
    if (!chain || !anchorHash || !originalHash) {
        return 10;
    }
    Bridge bridge;
    rpc::Client client{bridge};
    const auto anchor = readBlock(bridge, client, *chain, *anchorHash);
    const auto original = readBlock(bridge, client, *chain, *originalHash);
    if (!anchor || !original || !anchor->logs.empty() || original->logs.size() != 1) {
        return 11;
    }
    auto cursor = events::BlockLogCursor::start(anchor->header, anchor->logs);
    if (!cursor || cursor->observe(original->header, original->logs) != events::Observation::Advanced ||
        cursor->observe(original->header, original->logs) != events::Observation::Duplicate) {
        return 12;
    }
    const auto stream = *anchorHash;
    const auto checkpoint = cursor->checkpoint();
    if (!checkpoint) {
        return 13;
    }
    const auto encoded = events::encodeCheckpoint(*chain, stream, *checkpoint);
    if (!encoded) {
        return 14;
    }
    const auto decoded = events::decodeCheckpoint(*chain, stream, *encoded);
    if (!decoded) {
        return 15;
    }

    // The test supervisor drops one reply after actual node execution, then
    // reverts the original branch and mines a different log-producing block.
    const auto drop = exchange("DROP");
    if (!drop || *drop != "OK") {
        return 16;
    }
    const auto interrupted = readBlock(bridge, client, *chain, *originalHash);
    const auto* failure = interrupted ? nullptr : std::get_if<rpc::Failure>(&interrupted.error());
    if (!failure || failure->delivery != transport::Delivery::Unknown) {
        return 17;
    }
    auto restored = events::BlockLogCursor::restore(*chain, *decoded);
    const auto replacementHash = control("REPLACE");
    if (!restored || !replacementHash || *replacementHash == *originalHash ||
        restored->observe(original->header, original->logs)) {
        return 18;
    }
    Bridge fresh;
    rpc::Client freshClient{fresh};
    const auto replacement = readBlock(fresh, freshClient, *chain, *replacementHash);
    if (!replacement || replacement->logs.size() != 1 ||
        replacement->header.position.number != original->header.position.number ||
        replacement->logs.front().transactionHash == original->logs.front().transactionHash) {
        return 19;
    }
    const auto rechecked = readBlock(fresh, freshClient, *chain, *anchorHash);
    if (!rechecked || rechecked->header != anchor->header || !rechecked->logs.empty()) {
        return 20;
    }
    const std::array path{replacement->header, rechecked->header};
    const auto plan = restored->planRecovery(replacement->header.position.number, path);
    if (!plan || plan->ancestor != anchor->header.position || plan->discardedBlocks != 1 ||
        restored->rewind(plan->ancestor) != std::size_t{1} ||
        restored->observe(replacement->header, replacement->logs) != events::Observation::Advanced ||
        restored->observe(replacement->header, replacement->logs) != events::Observation::Duplicate ||
        restored->tip() != replacement->header || restored->failure()) {
        return 21;
    }
    const auto finalCheckpoint = restored->checkpoint();
    if (!finalCheckpoint || finalCheckpoint->size() != 2 ||
        finalCheckpoint->back().logs.size() != 1 ||
        finalCheckpoint->back().logs.front() != replacement->logs.front()) {
        return 22;
    }
    std::println(stderr, "EVM replay height={} old={} new={} oldLog={} newLog={} rollback=1 duplicate=verified",
                 replacement->header.position.number, originalHash->toHex(),
                 replacementHash->toHex(), original->logs.front().transactionHash.toHex(),
                 replacement->logs.front().transactionHash.toHex());
    return 0;
}

}

int main()
{
    return run();
}
