#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <span>

import onchain.core;
import onchain.crypto;
import onchain.crypto.keccak;
import onchain.crypto.secp256k1;

namespace {

namespace crypto = onchain::crypto;

using onchain::core::Hash256;

void require(bool condition)
{
    if (!condition) {
        std::abort();
    }
}

}

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size)
{
    if (size > 4096) {
        return 0;
    }
    const std::span input{data, size};
    const crypto::EthashKeccak keccak{};
    const auto hash = keccak.digest(std::as_bytes(input));
    require(hash.has_value());

    if (size >= 65) {
        const crypto::Secp256k1Recovery recovery{};
        const auto signature = crypto::Signature::fromCompact(
            input.first(64), static_cast<std::uint8_t>(input[64] & 1u));
        if (signature) {
            if (const auto key = recovery.recover(*hash, *signature)) {
                const auto verified = crypto::verifyRecoveredKey(recovery, *hash, *signature, *key);
                require(verified && *verified);
                const auto address = crypto::recoverAddress(recovery, keccak, *hash, *signature);
                require(address.has_value());
                const auto bytes = key->bytes();
                const auto digest = keccak.digest(std::as_bytes(std::span{bytes}.subspan(1)));
                require(digest.has_value());
                const auto digestBytes = digest->bytes();
                require(std::ranges::equal(address->bytes(), std::span{digestBytes}.last<20>()));
            }
        }
    }
    return 0;
}
