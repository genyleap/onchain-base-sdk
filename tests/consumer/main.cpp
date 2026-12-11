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
    return value && value->toQuantity() == "0x100" && encoded && *encoded == rlp::Bytes{0x80} ? 0
                                                                                              : 1;
}
