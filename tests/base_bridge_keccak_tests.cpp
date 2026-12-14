#include <array>
#include <cstdint>
#include <expected>

import onchain.core;
import onchain.crypto.keccak;
import onchain.base.bridge;

namespace {

namespace core = onchain::core;
namespace bridge = onchain::base::bridge;

auto address(std::uint8_t value) -> core::Address
{
    core::Address::Bytes bytes{};
    bytes.fill(value);
    return core::Address{bytes};
}

}

auto main() -> int
{
    constexpr std::array<std::uint8_t, 3> data{0x12, 0x00, 0xab};
    const bridge::Withdrawal fields{core::UInt256::fromDecimal("7").value(),
        address(2), address(3), core::UInt256::fromDecimal("9").value(),
        core::UInt256::fromDecimal("100000").value(), data};
    const onchain::crypto::EthashKeccak provider;
    const auto actual = bridge::hashWithdrawal(fields, provider);
    const auto expected = core::Hash256::fromHex(
        "0x8a89ba2d43106a3597172270f4eb3f3b299ac97d33c73cfe50f753f4974f4332");
    if (!actual || !expected || *actual != *expected) {
        return 1;
    }
    auto changed = fields;
    changed.nonce = core::UInt256::fromDecimal("8").value();
    const auto different = bridge::hashWithdrawal(changed, provider);
    return different && *different != *actual ? 0 : 2;
}
