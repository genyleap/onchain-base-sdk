#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <expected>
#include <optional>
#include <span>
#include <vector>

import onchain.core;
import onchain.evm.events;

namespace {

namespace core = onchain::core;
namespace events = onchain::evm::events;

void require(bool condition)
{
    if (!condition) {
        std::abort();
    }
}

auto hash(std::uint8_t value) -> core::Hash256
{
    core::Hash256::Bytes bytes{};
    bytes.back() = value;
    return core::Hash256{bytes};
}

auto chain() -> core::UInt256
{
    core::UInt256::Bytes bytes{};
    bytes.back() = 1;
    return core::UInt256{bytes};
}

void verify(std::span<const std::uint8_t> bytes)
{
    const auto selectedChain = chain();
    const auto stream = hash(42);
    const auto blocks = events::decodeCheckpoint(selectedChain, stream, bytes);
    if (!blocks) {
        return;
    }
    require(!blocks->empty() && blocks->size() <= events::maximumBlockHistory);
    const auto encoded = events::encodeCheckpoint(selectedChain, stream, *blocks);
    require(encoded && std::ranges::equal(*encoded, bytes));
    require(!events::decodeCheckpoint(selectedChain, hash(43), bytes));

    auto restored = events::BlockLogCursor::restore(selectedChain, *blocks);
    require(restored && restored->size() == blocks->size());
    const auto& tip = blocks->back();
    require(restored->tip() == tip.header);
    require(restored->failure() == events::CursorError::RecoveryRequired);
    require(!restored->checkpoint() && !restored->observe(tip.header, tip.logs));

    const std::array path{tip.header};
    const auto plan = restored->planRecovery(tip.header.position.number, path);
    require(plan && plan->ancestor == tip.header.position && plan->discardedBlocks == 0);
    require(restored->rewind(plan->ancestor) == std::size_t{0});
    for (const auto& block : *blocks) {
        require(restored->observe(block.header, block.logs) == events::Observation::Duplicate);
    }
    const auto snapshot = restored->checkpoint();
    require(snapshot.has_value());
    const auto restoredBytes = events::encodeCheckpoint(selectedChain, stream, *snapshot);
    require(restoredBytes && std::ranges::equal(*restoredBytes, bytes));
}

}

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size)
{
    if (size > 4096) {
        return 0;
    }
    verify(std::span{data, size});
    return 0;
}
