#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <span>
#include <string>
#include <variant>
#include <vector>

import onchain.core;
import onchain.encoding.abi;
import onchain.encoding.abi.aggregate;

namespace {

namespace abi = onchain::encoding::abi;

namespace agg = onchain::encoding::abi::aggregate;

void require(bool condition)
{
    if (!condition) {
        std::abort();
    }
}

agg::Schema scalar(abi::ScalarKind kind, std::uint16_t width = 0)
{
    return agg::Schema{.kind = agg::Kind::Scalar, .scalar = {kind, width}};
}

}

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size)
{
    if (size > 4096) {
        return 0;
    }
    const std::span input{data, size};
    const std::array flat{abi::Type::Bool, abi::Type::DynamicBytes, abi::Type::UInt256};
    if (const auto values = abi::decode(flat, input)) {
        const auto wire = abi::encode(*values);
        require(wire && std::ranges::equal(*wire, input));
    }

    const std::array scalars{
        abi::ScalarType{abi::ScalarKind::Signed, 8},
        abi::ScalarType{abi::ScalarKind::String, 0},
        abi::ScalarType{abi::ScalarKind::FixedBytes, 3}};
    if (const auto values = abi::decodeScalars(scalars, input)) {
        const auto wire = abi::encodeScalars(scalars, *values);
        require(wire && std::ranges::equal(*wire, input));
    }

    const agg::Schema schema{
        .kind = agg::Kind::Tuple,
        .children = {
            scalar(abi::ScalarKind::DynamicBytes),
            {.kind = agg::Kind::DynamicArray,
             .children =
                 {{.kind = agg::Kind::Tuple,
                   .children =
                       {scalar(abi::ScalarKind::Unsigned, 16), scalar(abi::ScalarKind::String)}}}},
            {.kind = agg::Kind::FixedArray,
             .count = 2,
             .children = {scalar(abi::ScalarKind::Bool)}}}};
    if (const auto value = agg::decode(schema, input)) {
        const auto wire = agg::encode(schema, *value);
        require(wire && std::ranges::equal(*wire, input));
    }

    const abi::Values values{
        true, abi::Bytes(input.begin(), input.end()), onchain::core::UInt256{}};
    const auto encoded = abi::encode(values);
    require(encoded.has_value());
    const auto decoded = abi::decode(flat, *encoded);
    require(decoded && *decoded == values);

    // Exercise an untrusted width/kind schema as well as malformed wire data.
    if (size >= 3) {
        const auto kind = static_cast<abi::ScalarKind>(input[0]);
        const auto width =
            static_cast<std::uint16_t>((static_cast<unsigned>(input[1]) << 8u) | input[2]);
        const std::array schemaType{abi::ScalarType{kind, width}};
        if (const auto value = abi::decodeScalars(schemaType, input.subspan(3))) {
            const auto wire = abi::encodeScalars(schemaType, *value);
            require(wire && std::ranges::equal(*wire, input.subspan(3)));
        }
    }
    return 0;
}
