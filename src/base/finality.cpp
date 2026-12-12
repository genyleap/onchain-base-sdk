module;

#include <array>
#include <expected>
#include <optional>

module onchain.base.finality;

import onchain.core;
import onchain.evm.events;

namespace onchain::base::finality {

namespace {

bool supported(const core::UInt256& chain) noexcept
{
    return chain == *core::UInt256::fromQuantity("0x2105") ||
           chain == *core::UInt256::fromQuantity("0x14a34");
}

bool valid(const BlockPosition& block) noexcept
{
    return block.hash != core::Hash256{core::Hash256::Bytes{}};
}

bool conflicts(const BlockPosition& lhs, const BlockPosition& rhs) noexcept
{
    return (lhs.number == rhs.number) != (lhs.hash == rhs.hash);
}

}

auto classify(
    const Heads& heads, const BlockPosition& candidate,
    const std::optional<BlockPosition>& canonicalAtHeight) noexcept
    -> std::expected<Status, Error>
{
    const auto& chain = heads.unsafe.chainId;
    if (!supported(chain)) {
        return std::unexpected{Error::UnsupportedChain};
    }
    if (heads.safe.chainId != chain || heads.finalized.chainId != chain ||
        candidate.chainId != chain ||
        (canonicalAtHeight && canonicalAtHeight->chainId != chain)) {
        return std::unexpected{Error::ChainMismatch};
    }
    if (!valid(heads.unsafe) || !valid(heads.safe) || !valid(heads.finalized) ||
        !valid(candidate) || (canonicalAtHeight && !valid(*canonicalAtHeight))) {
        return std::unexpected{Error::InvalidIdentity};
    }
    if (heads.finalized.number > heads.safe.number || heads.safe.number > heads.unsafe.number ||
        conflicts(heads.finalized, heads.safe) || conflicts(heads.safe, heads.unsafe) ||
        conflicts(heads.finalized, heads.unsafe)) {
        return std::unexpected{Error::InconsistentHeads};
    }
    const std::array positions{heads.finalized, heads.safe, heads.unsafe};
    if (canonicalAtHeight) {
        if (canonicalAtHeight->number != candidate.number ||
            canonicalAtHeight->number > heads.unsafe.number) {
            return std::unexpected{Error::InconsistentCanonical};
        }
        for (const auto& head : positions) {
            if (conflicts(*canonicalAtHeight, head)) {
                return std::unexpected{Error::InconsistentCanonical};
            }
        }
    }
    for (const auto& head : positions) {
        if (candidate.hash == head.hash && candidate.number != head.number) {
            return std::unexpected{Error::InvalidIdentity};
        }
    }
    if (candidate.number > heads.unsafe.number) {
        return Status::Unknown;
    }
    bool member = false;
    for (const auto& head : positions) {
        if (head.number == candidate.number) {
            if (head.hash != candidate.hash) {
                return Status::Noncanonical;
            }
            member = true;
        }
    }
    if (canonicalAtHeight) {
        if (canonicalAtHeight->hash != candidate.hash) {
            return Status::Noncanonical;
        }
        member = true;
    }
    if (!member) {
        return Status::Unknown;
    }
    if (candidate.number <= heads.finalized.number) {
        return Status::Finalized;
    }
    if (candidate.number <= heads.safe.number) {
        return Status::Safe;
    }
    return Status::Unsafe;
}

}
