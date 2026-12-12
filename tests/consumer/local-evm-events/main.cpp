#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <expected>
#include <optional>
#include <print>
#include <span>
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

#include "../../support/local_evm_bridge.hpp"

namespace {

namespace core = onchain::core;
namespace events = onchain::evm::events;
namespace read = onchain::evm::events::rpc;
namespace rpc = onchain::rpc::client;
namespace codec = onchain::rpc::codec;
namespace transport = onchain::transport;
using transport::Clock;

using onchain::test::local_evm::Bridge;
using onchain::test::local_evm::exchange;

auto readBlock(
    Bridge& bridge,
    rpc::Client& client,
    const core::UInt256& chain,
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

// Test-only store adapter. The supervisor owns the SQLite transaction and
// independently checks the exact checkpoint/effect identities against node receipts.
using Bytes = std::vector<std::uint8_t>;

auto hex(std::span<const std::uint8_t> bytes) -> std::string
{
    constexpr std::string_view digits{"0123456789abcdef"};
    std::string result;
    result.reserve(bytes.size() * 2);
    for (const auto byte : bytes) {
        result.push_back(digits[byte >> 4u]);
        result.push_back(digits[byte & 0x0fu]);
    }
    return result;
}

auto unhex(std::string_view text) -> std::optional<Bytes>
{
    constexpr std::string_view digits{"0123456789abcdef"};
    if (text.empty() || text.size() % 2 != 0 ||
        text.size() > events::maximumCheckpointBytes * 2) {
        return std::nullopt;
    }
    Bytes result;
    result.reserve(text.size() / 2);
    for (std::size_t index{}; index < text.size(); index += 2) {
        const auto high = digits.find(text[index]);
        const auto low = digits.find(text[index + 1]);
        if (high == std::string_view::npos || low == std::string_view::npos) {
            return std::nullopt;
        }
        result.push_back(static_cast<std::uint8_t>(high * 16 + low));
    }
    return result;
}

class Store final : public events::CheckpointStore {
public:
    Store(core::UInt256 chain, core::Hash256 stream) : m_chain{chain}, m_stream{stream} {}

    auto commit(events::CheckpointChange change,
                std::span<const events::CheckpointBlock> before,
                std::span<const events::CheckpointBlock> after) noexcept
        -> events::CommitOutcome override
    {
        try {
            const auto expected = events::encodeCheckpoint(m_chain, m_stream, before);
            const auto replacement = events::encodeCheckpoint(m_chain, m_stream, after);
            if (!expected || !replacement) {
                return events::CommitOutcome::Unknown;
            }
            const auto verb = change == events::CheckpointChange::Advance ? "ADVANCE " : "ROLLBACK ";
            const auto reply = exchange(verb + hex(*expected) + " " + hex(*replacement));
            if (reply == "OK") {
                return events::CommitOutcome::Committed;
            }
            if (reply == "CONFLICT") {
                return events::CommitOutcome::Conflict;
            }
        } catch (...) {
            // An exception cannot establish whether the durable transaction committed.
        }
        return events::CommitOutcome::Unknown;
    }

    auto reload() const -> std::optional<events::BlockLogCursor>
    {
        const auto reply = exchange("LOAD");
        const auto bytes = reply ? unhex(*reply) : std::nullopt;
        if (!bytes) {
            return std::nullopt;
        }
        const auto blocks = events::decodeCheckpoint(m_chain, m_stream, *bytes);
        if (!blocks) {
            return std::nullopt;
        }
        auto cursor = events::BlockLogCursor::restore(m_chain, *blocks);
        if (!cursor) {
            return std::nullopt;
        }
        return std::move(*cursor);
    }

private:
    core::UInt256 m_chain;
    core::Hash256 m_stream;
};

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
    if (!cursor) {
        return 12;
    }
    const auto checkpoint = cursor->checkpoint();
    if (!checkpoint) {
        return 13;
    }
    const auto encoded = events::encodeCheckpoint(*chain, *anchorHash, *checkpoint);
    if (!encoded || exchange("INIT " + hex(*encoded)) != "OK") {
        return 14;
    }
    Store store{*chain, *anchorHash};
    events::ReplayCommitter replay{std::move(*cursor), store};
    if (replay.apply(original->header, original->logs) != events::Observation::Advanced ||
        replay.apply(original->header, original->logs) != events::Observation::Duplicate) {
        return 15;
    }
    if (exchange("DROP") != "OK") {
        return 16;
    }
    const auto interrupted = readBlock(bridge, client, *chain, *originalHash);
    const auto* failure = interrupted ? nullptr : std::get_if<rpc::Failure>(&interrupted.error());
    if (!failure || failure->delivery != transport::Delivery::Unknown) {
        return 17;
    }
    replay.interrupt();
    if (replay.apply(original->header, original->logs)) {
        return 18;
    }
    auto restored = store.reload();
    const auto replacementHash = control("REPLACE");
    if (!restored || restored->tip() != original->header || !replacementHash ||
        *replacementHash == *originalHash) {
        return 19;
    }
    Bridge fresh;
    rpc::Client freshClient{fresh};
    const auto replacement = readBlock(fresh, freshClient, *chain, *replacementHash);
    const auto rechecked = readBlock(fresh, freshClient, *chain, *anchorHash);
    if (!replacement || replacement->logs.size() != 1 ||
        replacement->header.position.number != original->header.position.number ||
        replacement->logs.front().transactionHash == original->logs.front().transactionHash ||
        !rechecked || rechecked->header != anchor->header || !rechecked->logs.empty()) {
        return 20;
    }
    const std::array path{replacement->header, rechecked->header};
    events::ReplayCommitter recovery{std::move(*restored), store};
    // Supervisor commits the rollback but drops its acknowledgement. The
    // coordinator must freeze rather than retry with an uncertain checkpoint.
    const auto lost = recovery.recover(replacement->header.position.number, path);
    if (lost || lost.error() != events::ReplayFailure{events::CommitError::Unknown} ||
        !recovery.requiresReload() ||
        recovery.recover(replacement->header.position.number, path) !=
            std::unexpected{events::ReplayFailure{events::CommitError::ReloadRequired}}) {
        return 21;
    }
    auto committed = store.reload();
    if (!committed || committed->tip() != anchor->header) {
        return 22;
    }
    events::ReplayCommitter resumed{std::move(*committed), store};
    const std::array retainedPath{rechecked->header};
    if (resumed.recover(replacement->header.position.number, retainedPath) != std::size_t{0} ||
        resumed.apply(replacement->header, replacement->logs) != events::Observation::Advanced ||
        resumed.apply(replacement->header, replacement->logs) != events::Observation::Duplicate ||
        resumed.tip() != replacement->header || resumed.requiresReload()) {
        return 23;
    }
    const auto final = store.reload();
    if (!final || final->tip() != replacement->header) {
        return 24;
    }
    std::println(stderr, "EVM replay height={} old={} new={} durable rollback and duplicate verified",
                 replacement->header.position.number, originalHash->toHex(), replacementHash->toHex());
    return 0;
}

}

int main()
{
    return run();
}
