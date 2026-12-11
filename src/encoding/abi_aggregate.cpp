module;

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <utility>
#include <variant>
#include <vector>

module onchain.encoding.abi.aggregate;

namespace onchain::encoding::abi::aggregate {

namespace {

constexpr std::size_t wordSize{32};

struct Layout final {
    const Schema* schema{};
    bool dynamic{};
    std::size_t staticSize{};
    std::vector<Layout> children{};
};

struct Decoded final {
    Node value{};
    std::size_t consumed{};
};

[[nodiscard]] auto checkedSize(std::size_t first, std::size_t second) noexcept
    -> std::expected<std::size_t, Error>
{
    if (first > maximumEncodedSize || second > maximumEncodedSize - first) {
        return std::unexpected{Error::SizeLimit};
    }
    return first + second;
}

[[nodiscard]] bool takeNode(std::size_t& count) noexcept
{
    if (count >= maximumNodes) {
        return false;
    }
    ++count;
    return true;
}

[[nodiscard]] std::size_t headWidth(const Layout& layout) noexcept
{
    return layout.dynamic ? wordSize : layout.staticSize;
}

[[nodiscard]] auto makeLayout(const Schema& schema, std::size_t depth, std::size_t& count)
    -> std::expected<Layout, Error>
{
    if (depth >= maximumDepth || !takeNode(count) ||
        schema.children.size() > maximumNodes - count) {
        return std::unexpected{Error::SizeLimit};
    }

    Layout layout{.schema = &schema};
    switch (schema.kind) {
    case Kind::Scalar:
        if (schema.count != 0 || !schema.children.empty() ||
            !abi::isValidScalarType(schema.scalar)) {
            return std::unexpected{Error::InvalidType};
        }
        layout.dynamic = schema.scalar.kind == ScalarKind::DynamicBytes ||
                         schema.scalar.kind == ScalarKind::String;
        layout.staticSize = layout.dynamic ? 0 : wordSize;
        return layout;
    case Kind::Tuple:
        if (schema.count != 0) {
            return std::unexpected{Error::InvalidType};
        }
        break;
    case Kind::FixedArray:
        if (schema.count == 0 || schema.children.size() != 1) {
            return std::unexpected{Error::InvalidType};
        }
        if (schema.count >= maximumNodes) {
            return std::unexpected{Error::SizeLimit};
        }
        break;
    case Kind::DynamicArray:
        if (schema.count != 0 || schema.children.size() != 1) {
            return std::unexpected{Error::InvalidType};
        }
        break;
    default:
        return std::unexpected{Error::InvalidType};
    }

    layout.children.reserve(schema.children.size());
    std::size_t tupleHeadSize{};
    for (const auto& child : schema.children) {
        auto nested = makeLayout(child, depth + 1, count);
        if (!nested) {
            return std::unexpected{nested.error()};
        }
        const auto size = checkedSize(tupleHeadSize, headWidth(*nested));
        if (!size) {
            return std::unexpected{size.error()};
        }
        tupleHeadSize = *size;
        layout.dynamic = layout.dynamic || nested->dynamic;
        layout.children.push_back(std::move(*nested));
    }

    if (schema.kind == Kind::DynamicArray) {
        layout.dynamic = true;
    } else if (schema.kind == Kind::FixedArray) {
        const auto elementWidth = headWidth(layout.children.front());
        if (elementWidth != 0 && schema.count > maximumEncodedSize / elementWidth) {
            return std::unexpected{Error::SizeLimit};
        }
        if (!layout.dynamic) {
            layout.staticSize = schema.count * elementWidth;
        }
    } else if (!layout.dynamic) {
        layout.staticSize = tupleHeadSize;
    }
    return layout;
}

[[nodiscard]] const Layout& elementLayout(const Layout& layout, std::size_t index) noexcept
{
    return layout.schema->kind == Kind::Tuple ? layout.children[index] : layout.children.front();
}

[[nodiscard]] auto sequenceHeadSize(const Layout& layout, std::size_t count)
    -> std::expected<std::size_t, Error>
{
    std::size_t size{};
    for (std::size_t index{}; index < count; ++index) {
        const auto next = checkedSize(size, headWidth(elementLayout(layout, index)));
        if (!next) {
            return std::unexpected{next.error()};
        }
        size = *next;
    }
    return size;
}

void appendSize(Bytes& output, std::size_t size)
{
    Word word{};
    for (std::size_t offset{}; offset < word.size() && size != 0; ++offset) {
        word[word.size() - offset - 1] = static_cast<std::uint8_t>(size & 0xffu);
        size >>= 8u;
    }
    output.insert(output.end(), word.begin(), word.end());
}

[[nodiscard]] auto readSize(std::span<const std::uint8_t> encoded)
    -> std::expected<std::size_t, Error>
{
    if (encoded.size() < wordSize) {
        return std::unexpected{Error::Truncated};
    }
    std::size_t size{};
    for (const auto byte : encoded.first<wordSize>()) {
        if (size > (maximumEncodedSize - byte) / 256u) {
            return std::unexpected{Error::SizeLimit};
        }
        size = size * 256u + byte;
    }
    return size;
}

[[nodiscard]] auto encodeNode(const Layout& layout, const Node& value, std::size_t& used)
    -> std::expected<Bytes, Error>;

[[nodiscard]] auto decodeNode(
    const Layout& layout,
    std::span<const std::uint8_t> encoded,
    std::size_t& used) -> std::expected<Decoded, Error>;

[[nodiscard]] auto encodeSequence(
    const Layout& layout,
    const Node::Children& children,
    std::size_t& used) -> std::expected<Bytes, Error>
{
    const auto count = children.size();
    if (count > maximumNodes - used) {
        return std::unexpected{Error::SizeLimit};
    }
    const auto headSize = sequenceHeadSize(layout, count);
    if (!headSize) {
        return std::unexpected{headSize.error()};
    }

    Bytes head{};
    head.reserve(*headSize);
    Bytes tail{};
    for (std::size_t index{}; index < count; ++index) {
        const auto& element = elementLayout(layout, index);
        auto body = encodeNode(element, children[index], used);
        if (!body) {
            return std::unexpected{body.error()};
        }
        if (element.dynamic) {
            const auto offset = checkedSize(*headSize, tail.size());
            if (!offset || !checkedSize(*offset, body->size())) {
                return std::unexpected{Error::SizeLimit};
            }
            appendSize(head, *offset);
            tail.insert(tail.end(), body->begin(), body->end());
        } else {
            if (body->size() != element.staticSize) {
                return std::unexpected{Error::NonCanonical};
            }
            head.insert(head.end(), body->begin(), body->end());
        }
    }
    head.insert(head.end(), tail.begin(), tail.end());
    return head;
}

[[nodiscard]] auto encodeNode(const Layout& layout, const Node& value, std::size_t& used)
    -> std::expected<Bytes, Error>
{
    if (!takeNode(used)) {
        return std::unexpected{Error::SizeLimit};
    }
    if (layout.schema->kind == Kind::Scalar) {
        const auto* scalar = std::get_if<ScalarValue>(&value.data);
        if (scalar == nullptr) {
            return std::unexpected{Error::InvalidType};
        }
        const std::array types{layout.schema->scalar};
        auto wire = abi::encodeScalars(types, std::span<const ScalarValue>{scalar, 1});
        if (!wire) {
            return std::unexpected{wire.error()};
        }
        if (layout.dynamic) {
            // Single dynamic scalar tuple has exactly one 32-byte offset head.
            return Bytes(
                wire->begin() + static_cast<Bytes::difference_type>(wordSize), wire->end());
        }
        return wire;
    }

    const auto* children = std::get_if<Node::Children>(&value.data);
    if (children == nullptr) {
        return std::unexpected{Error::InvalidType};
    }
    if ((layout.schema->kind == Kind::Tuple && children->size() != layout.children.size()) ||
        (layout.schema->kind == Kind::FixedArray && children->size() != layout.schema->count)) {
        return std::unexpected{Error::InvalidType};
    }
    auto body = encodeSequence(layout, *children, used);
    if (!body) {
        return std::unexpected{body.error()};
    }
    if (layout.schema->kind != Kind::DynamicArray) {
        return body;
    }
    if (!checkedSize(wordSize, body->size())) {
        return std::unexpected{Error::SizeLimit};
    }
    Bytes wire{};
    wire.reserve(wordSize + body->size());
    appendSize(wire, children->size());
    wire.insert(wire.end(), body->begin(), body->end());
    return wire;
}

[[nodiscard]] auto decodeSequence(
    const Layout& layout,
    std::size_t count,
    std::span<const std::uint8_t> encoded,
    std::size_t& used) -> std::expected<Decoded, Error>
{
    if (count > maximumNodes - used) {
        return std::unexpected{Error::SizeLimit};
    }
    const auto headSize = sequenceHeadSize(layout, count);
    if (!headSize) {
        return std::unexpected{headSize.error()};
    }
    if (*headSize > encoded.size()) {
        return std::unexpected{Error::Truncated};
    }

    Node::Children children{};
    children.reserve(count);
    std::size_t cursor{};
    auto tailCursor = *headSize;
    for (std::size_t index{}; index < count; ++index) {
        const auto& element = elementLayout(layout, index);
        const auto width = headWidth(element);
        if (element.dynamic) {
            const auto offset = readSize(encoded.subspan(cursor, width));
            if (!offset) {
                return std::unexpected{offset.error()};
            }
            if (*offset != tailCursor) {
                return std::unexpected{Error::NonCanonical};
            }
            auto decoded = decodeNode(element, encoded.subspan(tailCursor), used);
            if (!decoded) {
                return std::unexpected{decoded.error()};
            }
            if (decoded->consumed > encoded.size() - tailCursor) {
                return std::unexpected{Error::Truncated};
            }
            tailCursor += decoded->consumed;
            children.push_back(std::move(decoded->value));
        } else {
            auto decoded = decodeNode(element, encoded.subspan(cursor, width), used);
            if (!decoded) {
                return std::unexpected{decoded.error()};
            }
            if (decoded->consumed != width) {
                return std::unexpected{Error::NonCanonical};
            }
            children.push_back(std::move(decoded->value));
        }
        cursor += width;
    }
    return Decoded{.value = Node{std::move(children)}, .consumed = tailCursor};
}

[[nodiscard]] auto decodeNode(
    const Layout& layout,
    std::span<const std::uint8_t> encoded,
    std::size_t& used) -> std::expected<Decoded, Error>
{
    if (!takeNode(used)) {
        return std::unexpected{Error::SizeLimit};
    }
    if (layout.schema->kind == Kind::Scalar) {
        const std::array types{layout.schema->scalar};
        if (encoded.size() < wordSize) {
            return std::unexpected{Error::Truncated};
        }

        std::size_t consumed{wordSize};
        Bytes wrapped{};
        auto input = encoded.first(wordSize);
        if (layout.dynamic) {
            const auto length = readSize(encoded);
            if (!length) {
                return std::unexpected{length.error()};
            }
            const auto padded = *length + (wordSize - *length % wordSize) % wordSize;
            const auto size = checkedSize(wordSize, padded);
            if (!size || !checkedSize(wordSize, *size)) {
                return std::unexpected{Error::SizeLimit};
            }
            consumed = *size;
            if (consumed > encoded.size()) {
                return std::unexpected{Error::Truncated};
            }
            wrapped.reserve(wordSize + consumed);
            appendSize(wrapped, wordSize);
            const auto body = encoded.first(consumed);
            wrapped.insert(wrapped.end(), body.begin(), body.end());
            input = wrapped;
        }
        auto scalar = abi::decodeScalars(types, input);
        if (!scalar) {
            return std::unexpected{scalar.error()};
        }
        return Decoded{.value = Node{std::move(scalar->front())}, .consumed = consumed};
    }

    if (layout.schema->kind == Kind::DynamicArray) {
        const auto count = readSize(encoded);
        if (!count) {
            return std::unexpected{count.error()};
        }
        // Element offsets are relative to the tuple after the array count word.
        auto decoded = decodeSequence(layout, *count, encoded.subspan(wordSize), used);
        if (!decoded) {
            return std::unexpected{decoded.error()};
        }
        decoded->consumed += wordSize;
        return decoded;
    }
    const auto count =
        layout.schema->kind == Kind::Tuple ? layout.children.size() : layout.schema->count;
    return decodeSequence(layout, count, encoded, used);
}

}

auto encode(const Schema& schema, const Node& value) -> std::expected<Bytes, Error>
{
    if (schema.kind != Kind::Tuple) {
        return std::unexpected{Error::InvalidType};
    }
    std::size_t schemaCount{};
    const auto layout = makeLayout(schema, 0, schemaCount);
    if (!layout) {
        return std::unexpected{layout.error()};
    }
    std::size_t used{};
    return encodeNode(*layout, value, used);
}

auto decode(const Schema& schema, std::span<const std::uint8_t> encoded)
    -> std::expected<Node, Error>
{
    if (encoded.size() > maximumEncodedSize) {
        return std::unexpected{Error::SizeLimit};
    }
    if (schema.kind != Kind::Tuple) {
        return std::unexpected{Error::InvalidType};
    }
    std::size_t schemaCount{};
    const auto layout = makeLayout(schema, 0, schemaCount);
    if (!layout) {
        return std::unexpected{layout.error()};
    }
    std::size_t used{};
    auto decoded = decodeNode(*layout, encoded, used);
    if (!decoded) {
        return std::unexpected{decoded.error()};
    }
    if (decoded->consumed != encoded.size()) {
        return std::unexpected{Error::TrailingData};
    }
    return std::move(decoded->value);
}

}
