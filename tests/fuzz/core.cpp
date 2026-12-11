#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <span>
#include <string>
#include <string_view>

import onchain.core;
import onchain.crypto;

namespace {

namespace core = onchain::core;

namespace crypto = onchain::crypto;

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
    const std::string_view text = input.empty()
                                      ? std::string_view{}
                                      : std::string_view{reinterpret_cast<const char*>(data), size};
    if (const auto address = core::Address::fromHex(text)) {
        require(core::Address::fromHex(address->toHex()) == address);
    }
    if (const auto hash = core::Hash256::fromHex(text)) {
        require(core::Hash256::fromHex(hash->toHex()) == hash);
    }
    if (const auto number = core::UInt256::fromQuantity(text)) {
        require(core::UInt256::fromQuantity(number->toQuantity()) == number);
    }

    if (size >= 64) {
        core::UInt256::Bytes leftBytes{};
        core::UInt256::Bytes rightBytes{};
        std::ranges::copy(input.first<32>(), leftBytes.begin());
        std::ranges::copy(input.subspan(32, 32), rightBytes.begin());
        const core::UInt256 left{leftBytes};
        const core::UInt256 right{rightBytes};
        if (const auto sum = left.checkedAdd(right)) {
            require(sum->checkedSubtract(right) == left);
        }
        if (const auto difference = left.checkedSubtract(right)) {
            require(difference->checkedAdd(right) == left);
        }
    }

    if (!input.empty()) {
        const auto compact = input.subspan(1);
        if (const auto signature = crypto::Signature::fromCompact(compact, input.front())) {
            require(signature->parity() <= 1 && std::ranges::equal(signature->bytes(), compact));
            require(
                crypto::Signature::fromCompact(signature->bytes(), signature->parity()) ==
                signature);
        }
    }
    if (const auto key = crypto::PublicKey::fromUncompressed(input)) {
        require(std::ranges::equal(key->bytes(), input));
    }
    return 0;
}
