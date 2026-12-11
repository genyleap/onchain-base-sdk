module;

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <variant>
#include <vector>

module onchain.encoding.abi;

namespace onchain::encoding::abi {

namespace {

constexpr std::size_t wordSize{32};

[[nodiscard]] bool isZero(std::span<const std::uint8_t> bytes) noexcept
{
    return std::ranges::all_of(bytes, [](std::uint8_t byte) {
        return byte == 0;
    });
}

[[nodiscard]] Word sizeWord(std::size_t value) noexcept
{
    Word word{};
    for (std::size_t offset{}; offset < word.size() && value != 0; ++offset) {
        word[word.size() - 1 - offset] = static_cast<std::uint8_t>(value & 0xffu);
        value >>= 8;
    }
    return word;
}

[[nodiscard]] auto readSize(std::span<const std::uint8_t> word) -> std::expected<std::size_t, Error>
{
    std::size_t value{};
    for (const auto byte : word) {
        if (value > (maximumEncodedSize - byte) / 256u) {
            return std::unexpected{Error::SizeLimit};
        }
        value = value * 256u + byte;
    }
    return value;
}

[[nodiscard]] std::size_t paddedSize(std::size_t size) noexcept
{
    // Only called after the one-MiB resource bound is established.
    return size + (wordSize - size % wordSize) % wordSize;
}

void appendWord(Bytes& output, const Word& word)
{
    output.insert(output.end(), word.begin(), word.end());
}

[[nodiscard]] auto staticWord(const Value& value) -> std::expected<Word, Error>
{
    if (const auto* number = std::get_if<core::UInt256>(&value)) {
        return number->bytes();
    }
    if (const auto* address = std::get_if<core::Address>(&value)) {
        Word word{};
        const auto bytes = address->bytes();
        std::ranges::copy(bytes, word.begin() + 12);
        return word;
    }
    if (const auto* boolean = std::get_if<bool>(&value)) {
        Word word{};
        word.back() = *boolean ? 1 : 0;
        return word;
    }
    if (const auto* word = std::get_if<Word>(&value)) {
        return *word;
    }
    return std::unexpected{Error::InvalidType};
}

[[nodiscard]] auto decodeStatic(Type type, std::span<const std::uint8_t, wordSize> word)
    -> std::expected<Value, Error>
{
    switch (type) {
    case Type::UInt256: {
        core::UInt256::Bytes bytes{};
        std::ranges::copy(word, bytes.begin());
        return Value{core::UInt256{bytes}};
    }
    case Type::Address: {
        if (!isZero(word.first<12>())) {
            return std::unexpected{Error::NonCanonical};
        }
        core::Address::Bytes bytes{};
        std::ranges::copy(word.last<20>(), bytes.begin());
        return Value{core::Address{bytes}};
    }
    case Type::Bool:
        if (!isZero(word.first<31>()) || word.back() > 1) {
            return std::unexpected{Error::NonCanonical};
        }
        return Value{word.back() == 1};
    case Type::Bytes32: {
        Word bytes{};
        std::ranges::copy(word, bytes.begin());
        return Value{bytes};
    }
    case Type::DynamicBytes:
        break;
    }
    return std::unexpected{Error::InvalidType};
}

}

auto encode(std::span<const Value> values) -> std::expected<Bytes, Error>
{
    if (values.size() > maximumParameterCount) {
        return std::unexpected{Error::SizeLimit};
    }

    const auto headSize = values.size() * wordSize;
    auto totalSize = headSize;
    for (const auto& value : values) {
        if (value.valueless_by_exception()) {
            return std::unexpected{Error::InvalidType};
        }
        if (const auto* bytes = std::get_if<Bytes>(&value)) {
            if (bytes->size() > maximumEncodedSize) {
                return std::unexpected{Error::SizeLimit};
            }
            const auto tailSize = wordSize + paddedSize(bytes->size());
            if (tailSize > maximumEncodedSize - totalSize) {
                return std::unexpected{Error::SizeLimit};
            }
            totalSize += tailSize;
        }
    }

    Bytes head{};
    head.reserve(totalSize);
    Bytes tail{};
    tail.reserve(totalSize - headSize);
    for (const auto& value : values) {
        if (const auto* bytes = std::get_if<Bytes>(&value)) {
            appendWord(head, sizeWord(headSize + tail.size()));
            appendWord(tail, sizeWord(bytes->size()));
            tail.insert(tail.end(), bytes->begin(), bytes->end());
            tail.resize(tail.size() + paddedSize(bytes->size()) - bytes->size(), 0);
        } else {
            const auto word = staticWord(value);
            if (!word) {
                return std::unexpected{word.error()};
            }
            appendWord(head, *word);
        }
    }
    head.insert(head.end(), tail.begin(), tail.end());
    return head;
}

auto decode(std::span<const Type> types, std::span<const std::uint8_t> encoded)
    -> std::expected<Values, Error>
{
    if (types.size() > maximumParameterCount || encoded.size() > maximumEncodedSize) {
        return std::unexpected{Error::SizeLimit};
    }

    const auto headSize = types.size() * wordSize;
    if (encoded.size() < headSize) {
        return std::unexpected{Error::Truncated};
    }

    Values values{};
    values.reserve(types.size());
    auto nextTail = headSize;
    for (std::size_t index{}; index < types.size(); ++index) {
        const auto word = encoded.subspan(index * wordSize).first<wordSize>();
        if (types[index] != Type::DynamicBytes) {
            const auto value = decodeStatic(types[index], word);
            if (!value) {
                return std::unexpected{value.error()};
            }
            values.push_back(*value);
            continue;
        }

        const auto offset = readSize(word);
        if (!offset) {
            return std::unexpected{offset.error()};
        }
        if (*offset != nextTail) {
            return std::unexpected{Error::NonCanonical};
        }
        if (encoded.size() - nextTail < wordSize) {
            return std::unexpected{Error::Truncated};
        }
        const auto length = readSize(encoded.subspan(nextTail, wordSize));
        if (!length) {
            return std::unexpected{length.error()};
        }
        const auto padded = paddedSize(*length);
        const auto payloadStart = nextTail + wordSize;
        if (padded > encoded.size() - payloadStart) {
            return std::unexpected{Error::Truncated};
        }
        const auto payload = encoded.subspan(payloadStart, *length);
        if (!isZero(encoded.subspan(payloadStart + *length, padded - *length))) {
            return std::unexpected{Error::NonCanonical};
        }
        values.emplace_back(Bytes(payload.begin(), payload.end()));
        nextTail = payloadStart + padded;
    }

    if (nextTail != encoded.size()) {
        return std::unexpected{Error::TrailingData};
    }
    return values;
}

}
