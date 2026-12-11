#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <span>
#include <vector>

import onchain.encoding.rlp;

namespace {

namespace rlp = onchain::encoding::rlp;

void require(bool condition)
{
    if (!condition) {
        std::abort();
    }
}

}

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size)
{
    const std::span input{data, size};
    if (size > 4096) {
        return 0;
    }

    if (const auto bytes = rlp::decodeBytes(input)) {
        const auto wire = rlp::encodeBytes(*bytes);
        require(wire && std::ranges::equal(*wire, input));
    }
    if (const auto items = rlp::decodeList(input)) {
        const auto wire = rlp::encodeList(*items);
        require(wire && std::ranges::equal(*wire, input));
    }
    if (const auto integer = rlp::decodeUnsigned(input)) {
        const auto wire = rlp::encodeUnsigned(*integer);
        require(wire && std::ranges::equal(*wire, input));
    }

    const auto encoded = rlp::encodeBytes(input);
    require(encoded.has_value());
    const auto decoded = rlp::decodeBytes(*encoded);
    require(decoded && std::ranges::equal(*decoded, input));

    const auto integerInput = input.first(std::min(size, std::size_t{32}));
    const auto integerWire = rlp::encodeUnsigned(integerInput);
    require(integerWire.has_value());
    const auto integer = rlp::decodeUnsigned(*integerWire);
    const auto first = std::ranges::find_if(integerInput, [](auto byte) {
        return byte != 0;
    });
    require(integer && std::ranges::equal(*integer, std::span{first, integerInput.end()}));
    return 0;
}
