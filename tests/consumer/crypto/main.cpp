#include <array>
#include <expected>

import onchain.core;
import onchain.crypto;
import onchain.crypto.secp256k1;
import onchain.crypto.keccak;

int main()
{
    namespace crypto = onchain::crypto;

    using onchain::core::Address;

    using onchain::core::Hash256;

    const crypto::EthashKeccak keccak{};
    const crypto::Secp256k1Recovery recovery{};
    constexpr crypto::Signature::Bytes compact{
        0x79, 0xbe, 0x66, 0x7e, 0xf9, 0xdc, 0xbb, 0xac, 0x55, 0xa0, 0x62, 0x95, 0xce,
        0x87, 0x0b, 0x07, 0x02, 0x9b, 0xfc, 0xdb, 0x2d, 0xce, 0x28, 0xd9, 0x59, 0xf2,
        0x81, 0x5b, 0x16, 0xf8, 0x17, 0x98, 0x79, 0xbe, 0x66, 0x7e, 0xf9, 0xdc, 0xbb,
        0xac, 0x55, 0xa0, 0x62, 0x95, 0xce, 0x87, 0x0b, 0x07, 0x02, 0x9b, 0xfc, 0xdb,
        0x2d, 0xce, 0x28, 0xd9, 0x59, 0xf2, 0x81, 0x5b, 0x16, 0xf8, 0x17, 0x98};
    const auto signature = crypto::Signature::fromCompact(compact, 0);
    const auto expected = Address::fromHex("0x7e5f4552091a69125d5dfcb7b8c2659029395bdf");
    if (!signature || !expected) {
        return 1;
    }
    const auto actual =
        crypto::recoverAddress(recovery, keccak, Hash256{Hash256::Bytes{}}, *signature);
    const auto selector = crypto::deriveFunctionSelector(keccak, "transfer(address,uint256)");
    return actual && *actual == *expected && selector &&
                   *selector == crypto::Selector{0xa9, 0x05, 0x9c, 0xbb}
               ? 0
               : 2;
}
