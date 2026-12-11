module;

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <string>
#include <utility>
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

namespace {

[[nodiscard]] auto baseType(ScalarType type) noexcept -> std::expected<Type, Error>
{
    switch (type.kind) {
    case ScalarKind::Unsigned:
    case ScalarKind::Signed:
        if (type.width >= 8 && type.width <= 256 && type.width % 8 == 0) {
            return Type::Bytes32;
        }
        break;
    case ScalarKind::FixedPoint:
    case ScalarKind::UnsignedFixedPoint:
        if ((type.width >> 8u) >= 1 && (type.width >> 8u) <= 32 && (type.width & 0xffu) >= 1 &&
            (type.width & 0xffu) <= 80) {
            return Type::Bytes32;
        }
        break;
    case ScalarKind::Function:
        if (type.width == 0) {
            return Type::Bytes32;
        }
        break;
    case ScalarKind::FixedBytes:
        if (type.width >= 1 && type.width <= 32) {
            return Type::Bytes32;
        }
        break;
    case ScalarKind::Address:
        if (type.width == 0) {
            return Type::Address;
        }
        break;
    case ScalarKind::Bool:
        if (type.width == 0) {
            return Type::Bool;
        }
        break;
    case ScalarKind::DynamicBytes:
    case ScalarKind::String:
        if (type.width == 0) {
            return Type::DynamicBytes;
        }
        break;
    }
    return std::unexpected{Error::InvalidType};
}

[[nodiscard]] bool fitsInteger(const Word& word, ScalarType type) noexcept
{
    const auto fixed =
        type.kind == ScalarKind::FixedPoint || type.kind == ScalarKind::UnsignedFixedPoint;
    const auto width = fixed ? type.width >> 8u : type.width / 8u;
    const auto prefixSize = wordSize - static_cast<std::size_t>(width);
    const auto signedType = type.kind == ScalarKind::Signed || type.kind == ScalarKind::FixedPoint;
    const auto extension =
        signedType && (word[prefixSize] & 0x80u) != 0 ? std::uint8_t{0xff} : std::uint8_t{0};
    return std::ranges::all_of(std::span{word}.first(prefixSize), [extension](std::uint8_t byte) {
        return byte == extension;
    });
}

[[nodiscard]] bool validUtf8(std::span<const std::uint8_t> bytes) noexcept
{
    std::size_t index{};
    while (index < bytes.size()) {
        const auto lead = bytes[index++];
        if (lead <= 0x7fu) {
            continue;
        }

        std::size_t count{};
        std::uint32_t codePoint{};
        std::uint32_t minimum{};
        if (lead >= 0xc2u && lead <= 0xdfu) {
            count = 1;
            codePoint = lead & 0x1fu;
            minimum = 0x80u;
        } else if (lead >= 0xe0u && lead <= 0xefu) {
            count = 2;
            codePoint = lead & 0x0fu;
            minimum = 0x800u;
        } else if (lead >= 0xf0u && lead <= 0xf4u) {
            count = 3;
            codePoint = lead & 0x07u;
            minimum = 0x10000u;
        } else {
            return false;
        }

        if (count > bytes.size() - index) {
            return false;
        }
        for (std::size_t offset{}; offset < count; ++offset) {
            const auto continuation = bytes[index++];
            if ((continuation & 0xc0u) != 0x80u) {
                return false;
            }
            codePoint = (codePoint << 6u) | (continuation & 0x3fu);
        }
        if (codePoint < minimum || codePoint > 0x10ffffu ||
            (codePoint >= 0xd800u && codePoint <= 0xdfffu)) {
            return false;
        }
    }
    return true;
}

[[nodiscard]] auto scalarToBase(ScalarType type, const ScalarValue& value)
    -> std::expected<Value, Error>
{
    switch (type.kind) {
    case ScalarKind::Unsigned:
    case ScalarKind::UnsignedFixedPoint:
        if (const auto* number = std::get_if<core::UInt256>(&value)) {
            const auto word = number->bytes();
            if (!fitsInteger(word, type)) {
                return std::unexpected{Error::NonCanonical};
            }
            return Value{word};
        }
        break;
    case ScalarKind::Signed:
    case ScalarKind::FixedPoint:
        if (const auto* number = std::get_if<SignedWord>(&value)) {
            if (!fitsInteger(number->bytes, type)) {
                return std::unexpected{Error::NonCanonical};
            }
            return Value{number->bytes};
        }
        break;
    case ScalarKind::Address:
        if (const auto* address = std::get_if<core::Address>(&value)) {
            return Value{*address};
        }
        break;
    case ScalarKind::Bool:
        if (const auto* boolean = std::get_if<bool>(&value)) {
            return Value{*boolean};
        }
        break;
    case ScalarKind::FixedBytes:
    case ScalarKind::Function:
        if (const auto* bytes = std::get_if<Bytes>(&value)) {
            const auto width = type.kind == ScalarKind::Function ? 24u : type.width;
            if (bytes->size() != width) {
                return std::unexpected{Error::NonCanonical};
            }
            Word word{};
            std::ranges::copy(*bytes, word.begin());
            return Value{word};
        }
        break;
    case ScalarKind::DynamicBytes:
        if (const auto* bytes = std::get_if<Bytes>(&value)) {
            return Value{*bytes};
        }
        break;
    case ScalarKind::String:
        if (const auto* string = std::get_if<std::string>(&value)) {
            Bytes bytes{};
            bytes.reserve(string->size());
            for (const auto character : *string) {
                bytes.push_back(std::bit_cast<std::uint8_t>(character));
            }
            if (!validUtf8(bytes)) {
                return std::unexpected{Error::NonCanonical};
            }
            return Value{std::move(bytes)};
        }
        break;
    }
    return std::unexpected{Error::InvalidType};
}

[[nodiscard]] auto scalarFromBase(ScalarType type, Value&& value)
    -> std::expected<ScalarValue, Error>
{
    switch (type.kind) {
    case ScalarKind::Unsigned:
    case ScalarKind::Signed:
    case ScalarKind::FixedPoint:
    case ScalarKind::UnsignedFixedPoint:
    case ScalarKind::Function:
    case ScalarKind::FixedBytes: {
        const auto* word = std::get_if<Word>(&value);
        if (word == nullptr) {
            return std::unexpected{Error::InvalidType};
        }
        if (type.kind == ScalarKind::FixedBytes || type.kind == ScalarKind::Function) {
            const auto width = type.kind == ScalarKind::Function ? 24u : type.width;
            const auto bytes = std::span{*word};
            if (!isZero(bytes.subspan(width))) {
                return std::unexpected{Error::NonCanonical};
            }
            const auto payload = bytes.first(width);
            return ScalarValue{Bytes(payload.begin(), payload.end())};
        }
        if (!fitsInteger(*word, type)) {
            return std::unexpected{Error::NonCanonical};
        }
        if (type.kind == ScalarKind::Unsigned || type.kind == ScalarKind::UnsignedFixedPoint) {
            return ScalarValue{core::UInt256{*word}};
        }
        return ScalarValue{SignedWord{*word}};
    }
    case ScalarKind::Address:
        if (const auto* address = std::get_if<core::Address>(&value)) {
            return ScalarValue{*address};
        }
        break;
    case ScalarKind::Bool:
        if (const auto* boolean = std::get_if<bool>(&value)) {
            return ScalarValue{*boolean};
        }
        break;
    case ScalarKind::DynamicBytes:
        if (auto* bytes = std::get_if<Bytes>(&value)) {
            return ScalarValue{std::move(*bytes)};
        }
        break;
    case ScalarKind::String:
        if (const auto* bytes = std::get_if<Bytes>(&value)) {
            if (!validUtf8(*bytes)) {
                return std::unexpected{Error::NonCanonical};
            }
            std::string string{};
            string.reserve(bytes->size());
            for (const auto byte : *bytes) {
                string.push_back(std::bit_cast<char>(byte));
            }
            return ScalarValue{std::move(string)};
        }
        break;
    }
    return std::unexpected{Error::InvalidType};
}

}

auto makeFixedPointType(ScalarKind kind, std::uint16_t bits, std::uint16_t decimals) noexcept
    -> std::expected<ScalarType, Error>
{
    if ((kind != ScalarKind::FixedPoint && kind != ScalarKind::UnsignedFixedPoint) || bits < 8 ||
        bits > 256 || bits % 8 != 0 || decimals < 1 || decimals > 80) {
        return std::unexpected{Error::InvalidType};
    }
    return ScalarType{kind, static_cast<std::uint16_t>(((bits / 8u) << 8u) | decimals)};
}

bool isValidScalarType(ScalarType type) noexcept
{
    return baseType(type).has_value();
}

auto encodeScalars(std::span<const ScalarType> types, std::span<const ScalarValue> values)
    -> std::expected<Bytes, Error>
{
    if (types.size() > maximumParameterCount || values.size() > maximumParameterCount) {
        return std::unexpected{Error::SizeLimit};
    }
    if (types.size() != values.size()) {
        return std::unexpected{Error::InvalidType};
    }

    auto totalSize = types.size() * wordSize;
    Values baseValues{};
    baseValues.reserve(values.size());
    for (std::size_t index{}; index < types.size(); ++index) {
        const auto mapped = baseType(types[index]);
        if (!mapped || values[index].valueless_by_exception()) {
            return std::unexpected{Error::InvalidType};
        }
        if (*mapped == Type::DynamicBytes) {
            std::size_t length{};
            if (const auto* bytes = std::get_if<Bytes>(&values[index]);
                bytes != nullptr && types[index].kind == ScalarKind::DynamicBytes) {
                length = bytes->size();
            } else if (const auto* string = std::get_if<std::string>(&values[index]);
                       string != nullptr && types[index].kind == ScalarKind::String) {
                length = string->size();
            } else {
                return std::unexpected{Error::InvalidType};
            }
            if (length > maximumEncodedSize ||
                wordSize + paddedSize(length) > maximumEncodedSize - totalSize) {
                return std::unexpected{Error::SizeLimit};
            }
            totalSize += wordSize + paddedSize(length);
        }
        auto converted = scalarToBase(types[index], values[index]);
        if (!converted) {
            return std::unexpected{converted.error()};
        }
        baseValues.push_back(std::move(*converted));
    }
    return onchain::encoding::abi::encode(baseValues);
}

auto decodeScalars(std::span<const ScalarType> types, std::span<const std::uint8_t> encoded)
    -> std::expected<ScalarValues, Error>
{
    if (types.size() > maximumParameterCount || encoded.size() > maximumEncodedSize) {
        return std::unexpected{Error::SizeLimit};
    }

    std::vector<Type> baseTypes{};
    baseTypes.reserve(types.size());
    for (const auto type : types) {
        const auto mapped = baseType(type);
        if (!mapped) {
            return std::unexpected{mapped.error()};
        }
        baseTypes.push_back(*mapped);
    }
    auto baseValues = onchain::encoding::abi::decode(baseTypes, encoded);
    if (!baseValues) {
        return std::unexpected{baseValues.error()};
    }

    ScalarValues values{};
    values.reserve(types.size());
    for (std::size_t index{}; index < types.size(); ++index) {
        auto converted = scalarFromBase(types[index], std::move((*baseValues)[index]));
        if (!converted) {
            return std::unexpected{converted.error()};
        }
        values.push_back(std::move(*converted));
    }
    return values;
}

}
