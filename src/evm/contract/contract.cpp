module;

#include <array>
#include <cstdint>
#include <expected>
#include <span>
#include <utility>
#include <vector>

module onchain.evm.contract;

import onchain.core;
import onchain.encoding.abi;

namespace onchain::evm::contract {

auto bindCall(
    Target target,
    const std::array<std::uint8_t, 4>& selector,
    std::span<const std::uint8_t> parameters) -> std::expected<Call, Error>
{
    if (target.chainId == core::UInt256{}) {
        return std::unexpected{Error::InvalidChain};
    }
    if (parameters.size() > encoding::abi::maximumEncodedSize) {
        return std::unexpected{Error::SizeLimit};
    }
    if (parameters.size() % encoding::abi::Word{}.size() != 0) {
        return std::unexpected{Error::InvalidAlignment};
    }
    std::vector<std::uint8_t> calldata;
    calldata.reserve(selector.size() + parameters.size());
    calldata.insert(calldata.end(), selector.begin(), selector.end());
    calldata.insert(calldata.end(), parameters.begin(), parameters.end());
    return Call{target, std::move(calldata)};
}

}
