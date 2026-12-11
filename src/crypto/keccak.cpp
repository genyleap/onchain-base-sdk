module;

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <expected>
#include <span>
#include <type_traits>

#include <ethash/keccak.h>

module onchain.crypto.keccak;

namespace onchain::crypto {

auto EthashKeccak::digest(std::span<const std::byte> bytes) const
    -> std::expected<core::Hash256, Error>
{
    if (bytes.size() > maximumKeccakInputSize) {
        return std::unexpected{Error::SizeLimit};
    }

    static_assert(std::is_same_v<std::uint8_t, unsigned char>);
    const std::uint8_t empty{};
    const auto* data = bytes.empty() ? &empty : reinterpret_cast<const std::uint8_t*>(bytes.data());
    const auto hash = ethash_keccak256(data, bytes.size());

    core::Hash256::Bytes output{};
    static_assert(sizeof(hash) == sizeof(output));
    // Read the object representation without selecting an inactive C union member.
    std::memcpy(output.data(), &hash, output.size());
    return core::Hash256{output};
}

}
