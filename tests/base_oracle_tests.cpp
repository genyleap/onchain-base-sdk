#include <algorithm>
#include <array>
#include <cstdint>
#include <expected>
#include <span>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

import onchain.core;
import onchain.encoding.abi;
import onchain.evm.contract;
import onchain.base.gas_price_oracle;

namespace {

using onchain::core::UInt256;
namespace oracle = onchain::base::gas_price_oracle;
using oracle::Profile;
using oracle::Error;

auto quantity(std::string_view text) -> UInt256
{
    return UInt256::fromQuantity(text).value();
}

auto calls() -> int
{
    const auto mainnet = quantity("0x2105");
    const auto sepolia = quantity("0x14a34");
    std::array<std::uint8_t, 3> wire{0x02, 0xc1, 0x80};
    const auto call = oracle::getL1Fee(mainnet, Profile::Bedrock, wire);
    std::vector<std::uint8_t> expected(100);
    expected[0] = 0x49;
    expected[1] = 0x94;
    expected[2] = 0x8e;
    expected[3] = 0x0e;
    expected[35] = 32;
    expected[67] = 3;
    std::ranges::copy(wire, expected.begin() + 68);
    wire.fill(0xff);
    if (!call || call->calldata != expected || call->target.chainId != mainnet ||
        call->target.address.toHex() != "0x420000000000000000000000000000000000000f") {
        return 1;
    }
    const auto upper = oracle::getL1FeeUpperBound(sepolia, Profile::Fjord, quantity("0x1234"));
    expected.resize(36);
    std::ranges::fill(expected, 0);
    expected[0] = 0xf1;
    expected[1] = 0xc7;
    expected[2] = 0xa5;
    expected[3] = 0x8b;
    expected[34] = 0x12;
    expected[35] = 0x34;
    if (!upper || upper->calldata != expected || upper->target.chainId != sepolia ||
        upper->target.address != call->target.address) {
        return 2;
    }
    const auto operatorFee = oracle::getOperatorFee(mainnet, Profile::Isthmus, quantity("0x1234"));
    expected[0] = 0x27;
    expected[1] = 0x5a;
    expected[2] = 0xed;
    expected[3] = 0xd2;
    if (!operatorFee || operatorFee->calldata != expected) {
        return 3;
    }
    return 0;
}

auto limits() -> int
{
    const auto chain = quantity("0x2105");
    const auto amount = quantity("0x1");
    const auto badChain = oracle::getOperatorFee(quantity("0x1"), Profile::Isthmus, amount);
    const auto badProfile = oracle::getOperatorFee(chain, static_cast<Profile>(99), amount);
    const auto oldUpper = oracle::getL1FeeUpperBound(chain, Profile::Bedrock, amount);
    const auto oldOperator = oracle::getOperatorFee(chain, Profile::Fjord, amount);
    const auto empty = oracle::getL1Fee(chain, Profile::Isthmus, {});
    if (badChain || badChain.error() != oracle::Failure{Error::UnsupportedChain} ||
        badProfile || badProfile.error() != oracle::Failure{Error::UnsupportedProfile} ||
        oldUpper || oldUpper.error() != oracle::Failure{Error::MethodUnavailable} ||
        oldOperator || oldOperator.error() != oracle::Failure{Error::MethodUnavailable} ||
        empty || empty.error() != oracle::Failure{Error::EmptyTransaction}) {
        return 4;
    }
    std::vector<std::uint8_t> wire(oracle::maximumUnsignedSize, 0x42);
    const auto maximum = oracle::getL1Fee(chain, Profile::Isthmus, wire);
    wire.push_back(0);
    const auto oversized = oracle::getL1Fee(chain, Profile::Isthmus, wire);
    if (!maximum || maximum->calldata.size() != oracle::maximumUnsignedSize + 68 ||
        oversized || oversized.error() != oracle::Failure{Error::SizeLimit}) {
        return 5;
    }
    return 0;
}

auto results() -> int
{
    std::array<std::uint8_t, 32> word{};
    if (oracle::decodeFee(word) != UInt256{} || oracle::decodeFee({})) {
        return 6;
    }
    word.fill(0xff);
    std::array<std::uint8_t, 64> trailing{};
    if (oracle::decodeFee(word) != UInt256{word} ||
        oracle::decodeFee(std::span{word}.first<31>()) || oracle::decodeFee(trailing)) {
        return 7;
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
    if (test == "calls") {
        return calls();
    }
    if (test == "limits") {
        return limits();
    }
    if (test == "results") {
        return results();
    }
    return 101;
}
