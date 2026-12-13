module;

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <functional>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <boost/json/basic_parser_impl.hpp>

module onchain.encoding.json;

namespace onchain::encoding::json {

namespace {

namespace provider = boost::json;

constexpr std::size_t maximumMembers{1024};

constexpr std::size_t maximumStringSize{256 * 1024};

constexpr std::size_t maximumNumberSize{128};

struct Frame final {
    Node node{};
    std::set<std::string, std::less<>> keys{};
    std::string pendingKey{};
};

class Handler final {
public:
    static constexpr auto max_array_size = maximumMembers;
    static constexpr auto max_object_size = maximumMembers;
    static constexpr auto max_string_size = maximumStringSize;
    static constexpr auto max_key_size = maximumKeySize;

    explicit Handler(std::size_t nodeLimit) noexcept : m_nodeLimit(nodeLimit)
    {
    }

    bool on_document_begin(provider::error_code&)
    {
        return true;
    }

    bool on_document_end(provider::error_code& ec)
    {
        return m_frames.empty() || fail(Error::InvalidJson, ec);
    }

    bool on_array_begin(provider::error_code& ec)
    {
        return begin(Kind::Array, ec);
    }

    bool on_array_end(std::size_t, provider::error_code& ec)
    {
        return end(ec);
    }

    bool on_object_begin(provider::error_code& ec)
    {
        return begin(Kind::Object, ec);
    }

    bool on_object_end(std::size_t, provider::error_code& ec)
    {
        return end(ec);
    }

    bool on_key_part(provider::string_view part, std::size_t, provider::error_code& ec)
    {
        return collect(part, maximumKeySize, ec);
    }

    bool on_key(provider::string_view part, std::size_t, provider::error_code& ec)
    {
        if (!collect(part, maximumKeySize, ec)) {
            return false;
        }
        if (m_frames.empty() || m_frames.back().node.kind != Kind::Object) {
            return fail(Error::InvalidJson, ec);
        }
        auto& frame = m_frames.back();
        if (!frame.keys.insert(m_text).second) {
            return fail(Error::DuplicateKey, ec);
        }
        frame.pendingKey = std::move(m_text);
        m_text.clear();
        return true;
    }

    bool on_string_part(provider::string_view part, std::size_t, provider::error_code& ec)
    {
        return collect(part, maximumStringSize, ec);
    }

    bool on_string(provider::string_view part, std::size_t, provider::error_code& ec)
    {
        if (!collect(part, maximumStringSize, ec)) {
            return false;
        }
        return scalar(Kind::String, ec);
    }

    bool on_number_part(provider::string_view part, provider::error_code& ec)
    {
        return collect(part, maximumNumberSize, ec);
    }

    bool on_int64(std::int64_t, provider::string_view part, provider::error_code& ec)
    {
        return number(part, ec);
    }

    bool on_uint64(std::uint64_t, provider::string_view part, provider::error_code& ec)
    {
        return number(part, ec);
    }

    bool on_double(double, provider::string_view part, provider::error_code& ec)
    {
        // The numeric conversion result is deliberately ignored; the token is authoritative.
        return number(part, ec);
    }

    bool on_bool(bool value, provider::error_code& ec)
    {
        m_text = value ? "true" : "false";
        return scalar(Kind::Bool, ec);
    }

    bool on_null(provider::error_code& ec)
    {
        m_text = "null";
        return scalar(Kind::Null, ec);
    }

    bool on_comment_part(provider::string_view, provider::error_code& ec)
    {
        return fail(Error::InvalidJson, ec);
    }

    bool on_comment(provider::string_view, provider::error_code& ec)
    {
        return fail(Error::InvalidJson, ec);
    }

    [[nodiscard]] std::optional<Error> failure() const noexcept
    {
        return m_failure;
    }

    [[nodiscard]] std::optional<Node> takeRoot()
    {
        return std::move(m_root);
    }

private:
    bool fail(Error error, provider::error_code& ec)
    {
        m_failure = error;
        ec = provider::error::syntax;
        return false;
    }

    bool count(provider::error_code& ec)
    {
        if (m_count == m_nodeLimit) {
            return fail(Error::NodeLimit, ec);
        }
        ++m_count;
        return true;
    }

    bool collect(provider::string_view part, std::size_t limit, provider::error_code& ec)
    {
        if (m_text.size() > limit || part.size() > limit - m_text.size()) {
            return fail(Error::SizeLimit, ec);
        }
        if (!part.empty()) {
            m_text.append(part.data(), part.size());
        }
        return true;
    }

    bool begin(Kind kind, provider::error_code& ec)
    {
        if (!count(ec)) {
            return false;
        }
        if (m_frames.size() == maximumDepth) {
            return fail(Error::DepthLimit, ec);
        }
        m_frames.push_back(Frame{.node = Node{.kind = kind}});
        return true;
    }

    bool end(provider::error_code& ec)
    {
        if (m_frames.empty()) {
            return fail(Error::InvalidJson, ec);
        }
        auto node = std::move(m_frames.back().node);
        m_frames.pop_back();
        return attach(std::move(node), ec);
    }

    bool attach(Node node, provider::error_code& ec)
    {
        if (m_frames.empty()) {
            if (m_root) {
                return fail(Error::InvalidJson, ec);
            }
            m_root.emplace(std::move(node));
        } else {
            auto& frame = m_frames.back();
            if (frame.node.children.size() == maximumMembers) {
                return fail(Error::SizeLimit, ec);
            }
            if (frame.node.kind == Kind::Object) {
                node.key = std::move(frame.pendingKey);
                frame.pendingKey.clear();
            }
            frame.node.children.push_back(std::move(node));
        }
        return true;
    }

    bool scalar(Kind kind, provider::error_code& ec)
    {
        if (!count(ec)) {
            return false;
        }
        Node node{.kind = kind, .text = std::move(m_text)};
        m_text.clear();
        return attach(std::move(node), ec);
    }

    bool number(provider::string_view part, provider::error_code& ec)
    {
        return collect(part, maximumNumberSize, ec) && scalar(Kind::Number, ec);
    }

    std::size_t m_nodeLimit;
    std::size_t m_count{};
    std::optional<Error> m_failure{};
    std::optional<Node> m_root{};
    std::vector<Frame> m_frames{};
    std::string m_text{};
};

[[nodiscard]] Error parseError(const provider::error_code& error)
{
    if (error == provider::error::too_deep) {
        return Error::DepthLimit;
    }
    if (error == provider::error::object_too_large || error == provider::error::array_too_large ||
        error == provider::error::key_too_large || error == provider::error::string_too_large ||
        error == provider::error::number_too_large || error == provider::error::exponent_overflow) {
        return Error::SizeLimit;
    }
    return Error::InvalidJson;
}

}

[[nodiscard]] auto parse(
    std::string_view input,
    std::size_t depthLimit,
    std::size_t nodeLimit) -> std::expected<Node, Error>
{
    if (depthLimit > maximumDepth || nodeLimit > maximumNodes) {
        return std::unexpected{Error::SizeLimit};
    }
    if (input.size() > maximumMessageSize) {
        return std::unexpected{Error::SizeLimit};
    }
    if (input.empty()) {
        return std::unexpected{Error::InvalidJson};
    }
    provider::parse_options options{};
    options.max_depth = depthLimit;
    options.numbers = provider::number_precision::none;
    provider::basic_parser<Handler> parser{options, nodeLimit};
    provider::error_code ec{};
    const auto consumed = parser.write_some(false, input.data(), input.size(), ec);
    if (ec) {
        return std::unexpected{parser.handler().failure().value_or(parseError(ec))};
    }
    if (!parser.done() || consumed != input.size()) {
        return std::unexpected{Error::InvalidJson};
    }
    auto root = parser.handler().takeRoot();
    if (!root) {
        return std::unexpected{Error::InvalidJson};
    }
    return std::move(*root);
}

[[nodiscard]] const Node* field(const Node& node, std::string_view key)
{
    if (node.kind != Kind::Object) {
        return nullptr;
    }
    const auto item = std::ranges::find_if(node.children, [key](const Node& child) {
        return child.key == key;
    });
    return item == node.children.end() ? nullptr : &*item;
}

}
