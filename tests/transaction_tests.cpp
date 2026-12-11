#include <array>
#include <cstdint>
#include <limits>
#include <string_view>
#include <vector>

import onchain.core;
import onchain.evm.transaction;

namespace {

namespace tx = onchain::evm::transaction;

using onchain::core::Address;

using onchain::core::UInt256;

int golden()
{
    const auto chain = UInt256::fromQuantity("0x14a34");
    const auto one = UInt256::fromQuantity("0x1");
    const auto two = UInt256::fromQuantity("0x2");
    if (!chain || !one || !two) {
        return 1;
    }
    const tx::Fields fields{
        .chainId = *chain, .maxPriorityFeePerGas = *one, .maxFeePerGas = *two, .gasLimit = 21000};
    const tx::Preimage expected{
        0x02,
        0xce,
        0x83,
        0x01,
        0x4a,
        0x34,
        0x80,
        0x01,
        0x02,
        0x82,
        0x52,
        0x08,
        0x80,
        0x80,
        0x80,
        0xc0};
    const auto creation = tx::prepare(*chain, fields);
    if (!creation || *creation != expected) {
        return 2;
    }
    auto payment = fields;
    payment.destination = Address{Address::Bytes{}};
    auto zeroAddress = expected;
    zeroAddress[1] = 0xe2;
    zeroAddress[12] = 0x94;
    zeroAddress.insert(zeroAddress.begin() + 13, 20, 0);
    const auto wire = tx::prepare(*chain, payment);
    return wire && *wire == zeroAddress ? 0 : 3;
}

int invalid()
{
    const auto chain = UInt256::fromQuantity("0x14a34");
    const auto other = UInt256::fromQuantity("0x2105");
    const auto one = UInt256::fromQuantity("0x1");
    if (!chain || !other || !one) {
        return 1;
    }
    tx::Fields fields{.chainId = *chain, .gasLimit = 1};
    const auto wrong = tx::prepare(*other, fields);
    if (wrong || wrong.error() != tx::Error::ChainMismatch) {
        return 2;
    }
    const auto zero = tx::prepare(UInt256{}, fields);
    if (zero || zero.error() != tx::Error::InvalidChain) {
        return 3;
    }
    fields.gasLimit = 0;
    const auto gas = tx::prepare(*chain, fields);
    if (gas || gas.error() != tx::Error::InvalidGasLimit) {
        return 4;
    }
    fields.gasLimit = 1;
    fields.maxPriorityFeePerGas = *one;
    const auto fees = tx::prepare(*chain, fields);
    if (fees || fees.error() != tx::Error::InvalidFeeOrder) {
        return 5;
    }
    fields.maxFeePerGas = *one;
    std::vector<std::uint8_t> oversized(tx::maximumCalldataSize + 1, 0);
    fields.calldata = oversized;
    const auto limit = tx::prepare(*chain, fields);
    return !limit && limit.error() == tx::Error::SizeLimit ? 0 : 6;
}

int ownership()
{
    const auto chain = UInt256::fromQuantity("0x1");
    const auto maximum =
        UInt256::fromQuantity("0xffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff");
    if (!chain || !maximum) {
        return 1;
    }
    std::array<std::uint8_t, 2> data{0xaa, 0xbb};
    tx::Fields fields{
        .chainId = *chain,
        .nonce = std::numeric_limits<std::uint64_t>::max(),
        .maxPriorityFeePerGas = *maximum,
        .maxFeePerGas = *maximum,
        .gasLimit = std::numeric_limits<std::uint64_t>::max(),
        .value = *maximum,
        .calldata = data};
    const auto first = tx::prepare(*chain, fields);
    if (!first || first->size() < 3) {
        return 2;
    }
    const auto saved = *first;
    data[0] = 0;
    const auto second = tx::prepare(*chain, fields);
    if (!second || *second == saved || *first != saved) {
        return 3;
    }
    std::vector<std::uint8_t> bounded(tx::maximumCalldataSize, 0xff);
    fields.calldata = bounded;
    const auto limit = tx::prepare(*chain, fields);
    return limit && limit->size() > bounded.size() ? 0 : 4;
}

}

int main(int argc, char** argv)
{
    if (argc != 2) {
        return 1;
    }
    const std::string_view test{argv[1]};
    if (test == "golden") {
        return golden();
    }
    if (test == "invalid") {
        return invalid();
    }
    if (test == "ownership") {
        return ownership();
    }
    return 1;
}
