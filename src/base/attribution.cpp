module;

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

module onchain.base.attribution;

import onchain.core;

namespace onchain::base::attribution {

namespace {

constexpr std::array<std::uint8_t, 16> marker{
    0x80, 0x21, 0x80, 0x21, 0x80, 0x21, 0x80, 0x21,
    0x80, 0x21, 0x80, 0x21, 0x80, 0x21, 0x80, 0x21};

bool validCodeByte(std::uint8_t byte) noexcept
{
    return byte >= 0x20 && byte <= 0x7e && byte != 0x2c;
}

}

auto encode(const Attribution& value) -> std::expected<Bytes, Error>
{
    if (value.codes.empty()) {
        return std::unexpected{Error::InvalidCode};
    }
    Bytes codes;
    for (const auto& code : value.codes) {
        if (code.empty()) {
            return std::unexpected{Error::InvalidCode};
        }
        const std::size_t delimiter = codes.empty() ? 0 : 1;
        if (delimiter > 255 - codes.size() || code.size() > 255 - codes.size() - delimiter) {
            return std::unexpected{Error::SizeLimit};
        }
        if (delimiter) {
            codes.push_back(0x2c);
        }
        for (const auto c : code) {
            const auto byte = static_cast<std::uint8_t>(c);
            if (!validCodeByte(byte)) {
                return std::unexpected{Error::InvalidCode};
            }
            codes.push_back(byte);
        }
    }
    Bytes suffix;
    if (value.registry) {
        const auto chain = value.registry->chainId.bytes();
        const auto first = std::ranges::find_if(chain, [](auto byte) { return byte != 0; });
        if (first == chain.end()) {
            return std::unexpected{Error::InvalidRegistry};
        }
        const auto address = value.registry->address.bytes();
        suffix.insert(suffix.end(), address.begin(), address.end());
        suffix.insert(suffix.end(), first, chain.end());
        suffix.push_back(static_cast<std::uint8_t>(chain.end() - first));
    }
    suffix.insert(suffix.end(), codes.begin(), codes.end());
    suffix.push_back(static_cast<std::uint8_t>(codes.size()));
    suffix.push_back(value.registry ? 1 : 0);
    suffix.insert(suffix.end(), marker.begin(), marker.end());
    return suffix;
}

auto decode(std::span<const std::uint8_t> data)
    -> std::expected<std::optional<Decoded>, Error>
{
    if (data.size() < marker.size() ||
        !std::ranges::equal(data.last(marker.size()), marker)) {
        return std::nullopt;
    }
    auto end = data.size() - marker.size();
    if (end == 0) {
        return std::unexpected{Error::Truncated};
    }
    const auto schema = data[--end];
    if (schema > 1) {
        return std::unexpected{Error::UnsupportedSchema};
    }
    if (end == 0) {
        return std::unexpected{Error::Truncated};
    }
    const auto length = data[--end];
    if (length > end) {
        return std::unexpected{Error::Truncated};
    }
    if (length == 0) {
        return std::unexpected{Error::InvalidCode};
    }
    Attribution result;
    std::string code;
    for (const auto byte : data.subspan(end - length, length)) {
        if (byte == 0x2c) {
            if (code.empty()) {
                return std::unexpected{Error::InvalidCode};
            }
            result.codes.push_back(std::move(code));
            code.clear();
        } else {
            if (!validCodeByte(byte)) {
                return std::unexpected{Error::InvalidCode};
            }
            code.push_back(static_cast<char>(byte));
        }
    }
    if (code.empty()) {
        return std::unexpected{Error::InvalidCode};
    }
    result.codes.push_back(std::move(code));
    end -= length;
    if (schema == 1) {
        if (end == 0) {
            return std::unexpected{Error::Truncated};
        }
        const auto chainLength = data[--end];
        core::UInt256::Bytes chain{};
        core::Address::Bytes address{};
        if (chainLength == 0 || chainLength > chain.size()) {
            return std::unexpected{Error::InvalidRegistry};
        }
        if (end < chainLength || end - chainLength < address.size()) {
            return std::unexpected{Error::Truncated};
        }
        end -= chainLength;
        if (data[end] == 0) {
            return std::unexpected{Error::InvalidRegistry};
        }
        std::ranges::copy(data.subspan(end, chainLength), chain.end() - chainLength);
        end -= address.size();
        std::ranges::copy(data.subspan(end, address.size()), address.begin());
        result.registry = Registry{core::UInt256{chain}, core::Address{address}};
    }
    return Decoded{end, std::move(result)};
}

}
