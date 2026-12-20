module;

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <set>
#include <utility>
#include <vector>

module onchain.base.attribution;

import onchain.core;

namespace onchain::base::attribution {

namespace {

constexpr std::array<std::uint8_t, 16> marker{
    0x80, 0x21, 0x80, 0x21, 0x80, 0x21, 0x80, 0x21, 0x80, 0x21, 0x80, 0x21, 0x80, 0x21, 0x80, 0x21};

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
        const auto first = std::ranges::find_if(chain, [](auto byte) {
            return byte != 0;
        });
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

auto decode(std::span<const std::uint8_t> data) -> std::expected<std::optional<Decoded>, Error>
{
    if (data.size() < marker.size() || !std::ranges::equal(data.last(marker.size()), marker)) {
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

namespace onchain::base::attribution {

namespace {

constexpr std::size_t maximumNodes{4096};
constexpr std::size_t maximumDepth{16};

bool validUtf8(std::span<const std::uint8_t> text) noexcept
{
    std::size_t i{};
    while (i < text.size()) {
        const auto lead = text[i++];
        if (lead < 0x80) {
            continue;
        }
        unsigned count{};
        std::uint32_t value{};
        std::uint32_t minimum{};
        if (lead >= 0xc2 && lead <= 0xdf) {
            count = 1;
            value = lead & 0x1fu;
            minimum = 0x80;
        } else if (lead >= 0xe0 && lead <= 0xef) {
            count = 2;
            value = lead & 0x0fu;
            minimum = 0x800;
        } else if (lead >= 0xf0 && lead <= 0xf4) {
            count = 3;
            value = lead & 0x07u;
            minimum = 0x10000;
        } else {
            return false;
        }
        if (count > text.size() - i) {
            return false;
        }
        for (unsigned j{}; j < count; ++j) {
            const auto byte = text[i++];
            if ((byte & 0xc0u) != 0x80u) {
                return false;
            }
            value = (value << 6u) | (byte & 0x3fu);
        }
        if (value < minimum || value > 0x10ffff || (value >= 0xd800 && value <= 0xdfff)) {
            return false;
        }
    }
    return true;
}

bool validCode(std::string_view code) noexcept
{
    return !code.empty() && std::ranges::all_of(code, [](char c) {
        return validCodeByte(static_cast<std::uint8_t>(c));
    });
}

struct Item final {
    unsigned major;
    std::uint64_t value;
};

class Reader final {
public:
    explicit Reader(std::span<const std::uint8_t> data) noexcept : m_data{data}
    {
    }

    auto head() -> std::expected<Item, Error>
    {
        if (++m_nodes > maximumNodes) {
            return std::unexpected{Error::SizeLimit};
        }
        if (m_offset == m_data.size()) {
            return std::unexpected{Error::Truncated};
        }
        const auto initial = m_data[m_offset++];
        const unsigned major = initial >> 5u;
        const unsigned additional = initial & 31u;
        if (additional < 24) {
            return Item{major, additional};
        }
        if (additional > 27 || major == 7) {
            return std::unexpected{Error::InvalidCbor};
        }
        const std::size_t width = std::size_t{1} << (additional - 24);
        if (width > m_data.size() - m_offset) {
            return std::unexpected{Error::Truncated};
        }
        std::uint64_t value{};
        for (std::size_t i{}; i < width; ++i) {
            value = (value << 8u) | m_data[m_offset++];
        }
        if (value < 24 || (width > 1 && value < (std::uint64_t{1} << (width * 4u)))) {
            return std::unexpected{Error::InvalidCbor};
        }
        return Item{major, value};
    }

    auto take(std::uint64_t size) -> std::expected<std::span<const std::uint8_t>, Error>
    {
        if (size > m_data.size() - m_offset) {
            return std::unexpected{Error::Truncated};
        }
        const auto bytes = m_data.subspan(m_offset, static_cast<std::size_t>(size));
        m_offset += bytes.size();
        return bytes;
    }

    auto text() -> std::expected<std::string, Error>
    {
        const auto item = head();
        if (!item) {
            return std::unexpected{item.error()};
        }
        return text(*item);
    }

    auto text(Item item) -> std::expected<std::string, Error>
    {
        if (item.major != 3) {
            return std::unexpected{Error::InvalidCbor};
        }
        const auto bytes = take(item.value);
        if (!bytes) {
            return std::unexpected{bytes.error()};
        }
        if (!validUtf8(*bytes)) {
            return std::unexpected{Error::InvalidCbor};
        }
        return std::string{bytes->begin(), bytes->end()};
    }

    auto container(unsigned major) -> std::expected<std::size_t, Error>
    {
        const auto item = head();
        if (!item) {
            return std::unexpected{item.error()};
        }
        if (item->major != major) {
            return std::unexpected{Error::InvalidCbor};
        }
        if (item->value > maximumNodes) {
            return std::unexpected{Error::SizeLimit};
        }
        return static_cast<std::size_t>(item->value);
    }

    auto skip(std::size_t depth) -> std::expected<void, Error>
    {
        if (depth > maximumDepth) {
            return std::unexpected{Error::SizeLimit};
        }
        const auto item = head();
        if (!item) {
            return std::unexpected{item.error()};
        }
        switch (item->major) {
        case 0:
        case 1:
            return {};
        case 2: {
            const auto bytes = take(item->value);
            if (!bytes) {
                return std::unexpected{bytes.error()};
            }
            return {};
        }
        case 3: {
            const auto value = text(*item);
            if (!value) {
                return std::unexpected{value.error()};
            }
            return {};
        }
        case 4:
        case 5: {
            if (item->value > maximumNodes) {
                return std::unexpected{Error::SizeLimit};
            }
            std::set<std::string> keys;
            for (std::uint64_t i{}; i < item->value; ++i) {
                if (item->major == 5) {
                    auto key = text();
                    if (!key) {
                        return std::unexpected{key.error()};
                    }
                    if (!keys.insert(std::move(*key)).second) {
                        return std::unexpected{Error::InvalidCbor};
                    }
                }
                if (const auto child = skip(depth + 1); !child) {
                    return child;
                }
            }
            return {};
        }
        case 7:
            if (item->value >= 20 && item->value <= 22) {
                return {};
            }
            break;
        default:
            break;
        }
        return std::unexpected{Error::InvalidCbor};
    }

    std::size_t offset() const noexcept
    {
        return m_offset;
    }

private:
    std::span<const std::uint8_t> m_data;
    std::size_t m_offset{};
    std::size_t m_nodes{};
};

auto readCode(Reader& reader) -> std::expected<std::string, Error>
{
    auto value = reader.text();
    if (!value) {
        return std::unexpected{value.error()};
    }
    if (!validCode(*value)) {
        return std::unexpected{Error::InvalidCode};
    }
    return value;
}

auto readRegistry(Reader& reader) -> std::expected<Registry, Error>
{
    const auto count = reader.container(5);
    if (!count) {
        return std::unexpected{count.error()};
    }
    if (*count != 2) {
        return std::unexpected{Error::InvalidRegistry};
    }
    std::optional<core::UInt256> chain;
    std::optional<core::Address> address;
    for (std::size_t i{}; i < *count; ++i) {
        const auto key = reader.text();
        const auto value = reader.text();
        if (!key || !value) {
            return std::unexpected{!key ? key.error() : value.error()};
        }
        if (*key == "c" && !chain) {
            const auto parsed = core::UInt256::fromQuantity(*value);
            if (!parsed || *parsed == core::UInt256{}) {
                return std::unexpected{Error::InvalidRegistry};
            }
            chain = *parsed;
        } else if (*key == "a" && !address) {
            const auto parsed = core::Address::fromHex(*value);
            if (!parsed) {
                return std::unexpected{Error::InvalidRegistry};
            }
            address = *parsed;
        } else {
            return std::unexpected{Error::InvalidRegistry};
        }
    }
    return Registry{*chain, *address};
}

auto parseStructured(std::span<const std::uint8_t> payload) -> std::expected<StructuredAttribution, Error>
{
    Reader reader{payload};
    const auto count = reader.container(5);
    if (!count) {
        return std::unexpected{count.error()};
    }
    StructuredAttribution result;
    std::set<std::string> keys;
    for (std::size_t i{}; i < *count; ++i) {
        const auto key = reader.text();
        if (!key) {
            return std::unexpected{key.error()};
        }
        if (!keys.insert(*key).second) {
            return std::unexpected{Error::InvalidCbor};
        }
        if (*key == "a" || *key == "w") {
            auto code = readCode(reader);
            if (!code) {
                return std::unexpected{code.error()};
            }
            (*key == "a" ? result.application : result.wallet) = std::move(*code);
        } else if (*key == "s") {
            const auto size = reader.container(4);
            if (!size) {
                return std::unexpected{size.error()};
            }
            for (std::size_t j{}; j < *size; ++j) {
                auto code = readCode(reader);
                if (!code) {
                    return std::unexpected{code.error()};
                }
                result.services.push_back(std::move(*code));
            }
        } else if (*key == "r") {
            const auto size = reader.container(5);
            if (!size) {
                return std::unexpected{size.error()};
            }
            for (std::size_t j{}; j < *size; ++j) {
                const auto role = reader.text();
                if (!role) {
                    return std::unexpected{role.error()};
                }
                if (*role != "a" && *role != "w") {
                    return std::unexpected{Error::UnsupportedField};
                }
                auto& registry = *role == "a" ? result.applicationRegistry : result.walletRegistry;
                if (registry) {
                    return std::unexpected{Error::InvalidCbor};
                }
                const auto parsed = readRegistry(reader);
                if (!parsed) {
                    return std::unexpected{parsed.error()};
                }
                registry = *parsed;
            }
        } else if (*key == "m") {
            const auto start = reader.offset();
            if (start == payload.size() || (payload[start] >> 5u) != 5) {
                return std::unexpected{Error::InvalidCbor};
            }
            if (const auto valid = reader.skip(1); !valid) {
                return std::unexpected{valid.error()};
            }
            const auto raw = payload.subspan(start, reader.offset() - start);
            result.metadata = Bytes{raw.begin(), raw.end()};
        } else {
            return std::unexpected{Error::UnsupportedField};
        }
    }
    if (reader.offset() != payload.size()) {
        return std::unexpected{Error::InvalidCbor};
    }
    return result;
}

[[nodiscard]] bool writeHead(Bytes& out, unsigned major, std::size_t size, std::size_t payloadSize = 0)
{
    const std::size_t headSize = size < 24 ? 1 : size <= 255 ? 2 : 3;
    // Budget the entire append before writing either the header or payload.
    if (size > maximumCborSize || out.size() > maximumCborSize - headSize ||
        payloadSize > maximumCborSize - headSize - out.size()) {
        return false;
    }
    const auto prefix = static_cast<std::uint8_t>(major << 5u);
    if (size < 24) {
        out.push_back(static_cast<std::uint8_t>(prefix | size));
    } else if (size <= 255) {
        out.push_back(static_cast<std::uint8_t>(prefix | 24u));
        out.push_back(static_cast<std::uint8_t>(size));
    } else {
        out.push_back(static_cast<std::uint8_t>(prefix | 25u));
        out.push_back(static_cast<std::uint8_t>(size >> 8u));
        out.push_back(static_cast<std::uint8_t>(size));
    }
    return true;
}

bool writeText(Bytes& out, std::string_view value)
{
    if (!writeHead(out, 3, value.size(), value.size())) {
        return false;
    }
    out.insert(out.end(), value.begin(), value.end());
    return true;
}

bool writeRegistry(Bytes& out, const Registry& registry)
{
    return writeHead(out, 5, 2) && writeText(out, "a") && writeText(out, registry.address.toHex()) &&
           writeText(out, "c") && writeText(out, registry.chainId.toQuantity());
}

}

auto encodeStructured(const StructuredAttribution& value) -> std::expected<Bytes, Error>
{
    if (value.services.size() > maximumNodes) {
        return std::unexpected{Error::SizeLimit};
    }
    const bool registries = value.applicationRegistry || value.walletRegistry;
    const auto count = static_cast<std::size_t>(value.application.has_value()) +
                       static_cast<std::size_t>(value.wallet.has_value()) +
                       static_cast<std::size_t>(!value.services.empty()) +
                       static_cast<std::size_t>(registries) +
                       static_cast<std::size_t>(value.metadata.has_value());
    Bytes out;
    if (!writeHead(out, 5, count)) {
        return std::unexpected{Error::SizeLimit};
    }
    const auto code = [&](std::string_view key, const std::optional<std::string>& v) {
        return !v || (writeText(out, key) && writeText(out, *v));
    };
    if (!code("a", value.application)) {
        return std::unexpected{Error::SizeLimit};
    }
    if (value.metadata) {
        if (value.metadata->empty()) {
            return std::unexpected{Error::InvalidCbor};
        }
        if (!writeText(out, "m") || value.metadata->size() > maximumCborSize - out.size()) {
            return std::unexpected{Error::SizeLimit};
        }
        Reader metadata{*value.metadata};
        if ((value.metadata->front() >> 5u) != 5) {
            return std::unexpected{Error::InvalidCbor};
        }
        if (const auto valid = metadata.skip(1); !valid) {
            return std::unexpected{valid.error()};
        }
        if (metadata.offset() != value.metadata->size()) {
            return std::unexpected{Error::InvalidCbor};
        }
        out.insert(out.end(), value.metadata->begin(), value.metadata->end());
    }
    if (registries) {
        if (!writeText(out, "r")) {
            return std::unexpected{Error::SizeLimit};
        }
        const auto registryCount = static_cast<std::size_t>(value.applicationRegistry.has_value()) +
                                   static_cast<std::size_t>(value.walletRegistry.has_value());
        if (!writeHead(out, 5, registryCount)) {
            return std::unexpected{Error::SizeLimit};
        }
        if ((value.applicationRegistry &&
                (!writeText(out, "a") || !writeRegistry(out, *value.applicationRegistry))) ||
            (value.walletRegistry && (!writeText(out, "w") || !writeRegistry(out, *value.walletRegistry)))) {
            return std::unexpected{Error::SizeLimit};
        }
    }
    if (!value.services.empty()) {
        if (!writeText(out, "s")) {
            return std::unexpected{Error::SizeLimit};
        }
        if (!writeHead(out, 4, value.services.size())) {
            return std::unexpected{Error::SizeLimit};
        }
        for (const auto& service : value.services) {
            if (!writeText(out, service)) {
                return std::unexpected{Error::SizeLimit};
            }
        }
    }
    if (!code("w", value.wallet) || out.size() > maximumCborSize) {
        return std::unexpected{Error::SizeLimit};
    }
    // Validate exactly the emitted profile, including aggregate node budget.
    if (const auto checked = parseStructured(out); !checked) {
        return std::unexpected{checked.error()};
    }
    const auto size = out.size();
    out.push_back(static_cast<std::uint8_t>(size >> 8u));
    out.push_back(static_cast<std::uint8_t>(size));
    out.push_back(2);
    out.insert(out.end(), marker.begin(), marker.end());
    return out;
}

auto decodeStructured(
    std::span<const std::uint8_t> data) -> std::expected<std::optional<StructuredDecoded>, Error>
{
    if (data.size() < marker.size() || !std::ranges::equal(data.last(marker.size()), marker)) {
        return std::nullopt;
    }
    auto end = data.size() - marker.size();
    if (end == 0) {
        return std::unexpected{Error::Truncated};
    }
    if (data[--end] != 2) {
        return std::unexpected{Error::UnsupportedSchema};
    }
    if (end < 2) {
        return std::unexpected{Error::Truncated};
    }
    end -= 2;
    const auto size = (static_cast<std::size_t>(data[end]) << 8u) | data[end + 1];
    if (size > end) {
        return std::unexpected{Error::Truncated};
    }
    auto parsed = parseStructured(data.subspan(end - size, size));
    if (!parsed) {
        return std::unexpected{parsed.error()};
    }
    return StructuredDecoded{end - size, std::move(*parsed)};
}

}
