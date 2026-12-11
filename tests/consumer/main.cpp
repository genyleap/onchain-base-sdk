#include <array>
#include <string>
#include <variant>
#include <vector>

import onchain.core;
import onchain.encoding.rlp;
import onchain.encoding.abi;

int main()
{
    using onchain::core::UInt256;

    namespace rlp = onchain::encoding::rlp;

    namespace abi = onchain::encoding::abi;

    const auto value = UInt256::fromQuantity("0x100");
    const auto encoded = rlp::encodeBytes({});
    const auto list = rlp::encodeList(rlp::EncodedItems{{0x80}, {0xc0}});
    if (!value || value->toQuantity() != "0x100" || !encoded || *encoded != rlp::Bytes{0x80} ||
        !list) {
        return 1;
    }
    const auto decoded = rlp::decodeList(*list);
    const auto integer = rlp::encodeUnsigned(value->bytes());
    if (!decoded || decoded->size() != 2 || !integer || *integer != rlp::Bytes{0x82, 0x01, 0x00}) {
        return 1;
    }
    const abi::Values values{*value, true, abi::Bytes{0x42}};
    constexpr std::array types{abi::Type::UInt256, abi::Type::Bool, abi::Type::DynamicBytes};
    const auto tuple = abi::encode(values);
    if (!tuple) {
        return 1;
    }
    const auto decodedTuple = abi::decode(types, *tuple);
    return decodedTuple && *decodedTuple == values ? 0 : 1;
}
