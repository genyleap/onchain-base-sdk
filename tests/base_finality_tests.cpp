#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <string_view>

import onchain.core;
import onchain.evm.events;
import onchain.base.finality;

namespace {

namespace finality = onchain::base::finality;
using onchain::core::Hash256;
using onchain::core::UInt256;
using finality::BlockPosition;
using finality::Status;
using finality::Error;

auto chain() -> UInt256
{
    return UInt256::fromQuantity("0x14a34").value();
}

auto block(std::uint64_t number, std::uint8_t byte) -> BlockPosition
{
    Hash256::Bytes bytes{};
    bytes.back() = byte;
    return {chain(), number, Hash256{bytes}};
}

auto heads() -> finality::Heads
{
    return {block(30, 30), block(20, 20), block(10, 10)};
}

int classification()
{
    const auto view = heads();
    if (finality::classify(view, view.unsafe) != Status::Unsafe ||
        finality::classify(view, view.safe) != Status::Safe ||
        finality::classify(view, view.finalized) != Status::Finalized) {
        return 1;
    }
    const std::array candidates{block(5, 5), block(15, 15), block(25, 25)};
    const std::array expected{Status::Finalized, Status::Safe, Status::Unsafe};
    for (std::size_t i{}; i < candidates.size(); ++i) {
        const auto& candidate = candidates[i];
        if (finality::classify(view, candidate) != Status::Unknown ||
            finality::classify(view, candidate, candidate) != expected[i] ||
            finality::classify(view, candidate, block(candidate.number, 99)) !=
                Status::Noncanonical) {
            return 2;
        }
    }
    if (finality::classify(view, block(20, 99)) != Status::Noncanonical ||
        finality::classify(view, block(31, 31)) != Status::Unknown) {
        return 3;
    }
    const finality::Heads collapsed{view.finalized, view.finalized, view.finalized};
    return finality::classify(collapsed, view.finalized) == Status::Finalized ? 0 : 4;
}

int invalid()
{
    const auto view = heads();
    const auto candidate = block(15, 15);
    auto bad = view;
    bad.safe = block(31, 31);
    if (const auto result = finality::classify(bad, candidate);
        result || result.error() != Error::InconsistentHeads) {
        return 5;
    }
    bad = view;
    bad.safe = block(30, 99);
    if (const auto result = finality::classify(bad, candidate);
        result || result.error() != Error::InconsistentHeads) {
        return 6;
    }
    bad = view;
    bad.safe = block(20, 10);
    if (const auto result = finality::classify(bad, candidate);
        result || result.error() != Error::InconsistentHeads) {
        return 7;
    }
    bad = view;
    bad.safe.chainId = UInt256{};
    const auto mismatch = finality::classify(bad, candidate);
    const auto unsupported = finality::classify(
        { {UInt256{}, 30, view.unsafe.hash}, view.safe, view.finalized }, candidate);
    const auto wrongHeight = finality::classify(view, candidate, block(16, 16));
    const auto contradictory = finality::classify(view, view.safe, block(20, 99));
    const auto ahead = finality::classify(view, block(31, 31), block(31, 31));
    const auto zeroHash = finality::classify(view, block(15, 0));
    const auto reusedHash = finality::classify(view, block(15, 20));
    if (mismatch || mismatch.error() != Error::ChainMismatch ||
        unsupported || unsupported.error() != Error::UnsupportedChain ||
        wrongHeight || wrongHeight.error() != Error::InconsistentCanonical ||
        contradictory || contradictory.error() != Error::InconsistentCanonical ||
        ahead || ahead.error() != Error::InconsistentCanonical ||
        zeroHash || zeroHash.error() != Error::InvalidIdentity ||
        reusedHash || reusedHash.error() != Error::InvalidIdentity) {
        return 8;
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
    if (test == "classification") {
        return classification();
    }
    if (test == "invalid") {
        return invalid();
    }
    return 101;
}
