module;

#include <algorithm>
#include <array>
#include <cstdint>
#include <expected>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

module onchain.base.attribution.transaction;

import onchain.core;
import onchain.base.attribution;
import onchain.evm.transaction;

namespace onchain::base::attribution::transaction {

auto prepare(const core::UInt256& expectedChain, const evm::transaction::Fields& fields, const Value& value,
    TrailingDataPolicy policy) -> std::expected<Prepared, Failure>
{
    namespace tx = evm::transaction;
    if (expectedChain != core::UInt256::fromQuantity("0x2105").value() &&
        expectedChain != core::UInt256::fromQuantity("0x14a34").value()) {
        return std::unexpected{Failure{Error::UnsupportedChain}};
    }
    if (fields.chainId != expectedChain) {
        return std::unexpected{Failure{tx::Error::ChainMismatch}};
    }
    if (policy != TrailingDataPolicy::AcceptsTrailingData) {
        return std::unexpected{Failure{Error::TargetCompatibilityRequired}};
    }
    if (!fields.destination) {
        return std::unexpected{Failure{Error::CreationUnsupported}};
    }
    if (fields.calldata.size() > tx::maximumCalldataSize) {
        return std::unexpected{Failure{Error::SizeLimit}};
    }
    // A marker-bearing input is ambiguous regardless of schema or validity.
    const auto existing = attribution::decode(fields.calldata);
    if (!existing || *existing) {
        return std::unexpected{Failure{Error::ExistingMarker}};
    }
    const auto suffix = std::visit(
        [](const auto& item) -> std::expected<Bytes, attribution::Error> {
            using T = std::decay_t<decltype(item)>;
            if constexpr (std::is_same_v<T, Attribution>) {
                return encode(item);
            } else {
                return encodeStructured(item);
            }
        },
        value);
    if (!suffix) {
        return std::unexpected{Failure{suffix.error()}};
    }
    if (suffix->size() > tx::maximumCalldataSize - fields.calldata.size()) {
        return std::unexpected{Failure{Error::SizeLimit}};
    }
    Prepared result;
    result.calldata.reserve(fields.calldata.size() + suffix->size());
    result.calldata.insert(result.calldata.end(), fields.calldata.begin(), fields.calldata.end());
    result.calldata.insert(result.calldata.end(), suffix->begin(), suffix->end());
    auto attributed = fields;
    attributed.calldata = result.calldata;
    auto wire = tx::prepare(expectedChain, attributed);
    if (!wire) {
        return std::unexpected{Failure{wire.error()}};
    }
    result.preimage = std::move(*wire);
    return result;
}

}
