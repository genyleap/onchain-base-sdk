module;

#include <array>
#include <cstdint>
#include <expected>
#include <utility>

module onchain.evm.transaction;

import onchain.core;
import onchain.encoding.rlp;

namespace onchain::evm::transaction {

namespace {

namespace rlp = onchain::encoding::rlp;

auto encodeUint64(std::uint64_t value) -> std::expected<rlp::Bytes, rlp::Error>
{
    std::array<std::uint8_t, 8> bytes{};
    for (auto it = bytes.rbegin(); it != bytes.rend(); ++it) {
        *it = static_cast<std::uint8_t>(value & 0xffU);
        value >>= 8;
    }
    return rlp::encodeUnsigned(bytes);
}

}

auto prepare(const core::UInt256& expectedChainId, const Fields& fields)
    -> std::expected<Preimage, Error>
{
    const core::UInt256 zero{};
    if (expectedChainId == zero || fields.chainId == zero) {
        return std::unexpected{Error::InvalidChain};
    }
    if (expectedChainId != fields.chainId) {
        return std::unexpected{Error::ChainMismatch};
    }
    if (fields.gasLimit == 0) {
        return std::unexpected{Error::InvalidGasLimit};
    }
    if (!fields.maxFeePerGas.checkedSubtract(fields.maxPriorityFeePerGas)) {
        return std::unexpected{Error::InvalidFeeOrder};
    }
    if (fields.calldata.size() > maximumCalldataSize) {
        return std::unexpected{Error::SizeLimit};
    }

    const auto destination = fields.destination ? rlp::encodeBytes(fields.destination->bytes())
                                                : rlp::encodeBytes({});
    std::array items{
        rlp::encodeUnsigned(fields.chainId.bytes()),
        encodeUint64(fields.nonce),
        rlp::encodeUnsigned(fields.maxPriorityFeePerGas.bytes()),
        rlp::encodeUnsigned(fields.maxFeePerGas.bytes()),
        encodeUint64(fields.gasLimit),
        destination,
        rlp::encodeUnsigned(fields.value.bytes()),
        rlp::encodeBytes(fields.calldata),
        rlp::encodeList({})};
    rlp::EncodedItems encoded;
    encoded.reserve(items.size());
    for (auto& item : items) {
        if (!item) {
            return std::unexpected{Error::EncodingFailure};
        }
        encoded.push_back(std::move(*item));
    }
    auto list = rlp::encodeList(encoded);
    if (!list) {
        return std::unexpected{Error::EncodingFailure};
    }
    Preimage result;
    result.reserve(list->size() + 1);
    result.push_back(0x02);
    result.insert(result.end(), list->begin(), list->end());
    return result;
}

}
