#include <string>
#include <vector>

import onchain.core;
import onchain.encoding.rlp;

int main()
{
    using onchain::core::UInt256;

    namespace rlp = onchain::encoding::rlp;

    const auto value = UInt256::fromQuantity("0x100");
    const auto encoded = rlp::encodeBytes({});
    const auto list = rlp::encodeList(rlp::EncodedItems{{0x80}, {0xc0}});
    if (!value || value->toQuantity() != "0x100" || !encoded || *encoded != rlp::Bytes{0x80} ||
        !list) {
        return 1;
    }
    const auto decoded = rlp::decodeList(*list);
    const auto integer = rlp::encodeUnsigned(value->bytes());
    return decoded && decoded->size() == 2 && integer && *integer == rlp::Bytes{0x82, 0x01, 0x00}
               ? 0
               : 1;
}
