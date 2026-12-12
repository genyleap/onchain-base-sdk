module;

#include <algorithm>
#include <array>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <functional>
#include <limits>
#include <optional>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <variant>
#include <vector>

#include <boost/json/basic_parser_impl.hpp>
#include <boost/json/serialize.hpp>
#include <boost/json/value.hpp>

module onchain.rpc.codec;

namespace onchain::rpc::codec {

namespace {

namespace json = boost::json;

constexpr std::size_t maximumMembers{1024};

constexpr std::size_t maximumKeySize{256};

constexpr std::size_t maximumStringSize{256 * 1024};

constexpr std::size_t maximumNumberSize{128};

constexpr std::size_t maximumProjectionFields{16};

enum class Kind {
    Null,
    Bool,
    Number,
    String,
    Object,
    Array
};

struct Node final {
    Kind kind{Kind::Null};
    std::string key{};
    std::string text{};
    std::vector<Node> children{};
};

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

    bool on_document_begin(json::error_code&)
    {
        return true;
    }

    bool on_document_end(json::error_code& ec)
    {
        return m_frames.empty() || fail(Error::InvalidJson, ec);
    }

    bool on_array_begin(json::error_code& ec)
    {
        return begin(Kind::Array, ec);
    }

    bool on_array_end(std::size_t, json::error_code& ec)
    {
        return end(ec);
    }

    bool on_object_begin(json::error_code& ec)
    {
        return begin(Kind::Object, ec);
    }

    bool on_object_end(std::size_t, json::error_code& ec)
    {
        return end(ec);
    }

    bool on_key_part(json::string_view part, std::size_t, json::error_code& ec)
    {
        return collect(part, maximumKeySize, ec);
    }

    bool on_key(json::string_view part, std::size_t, json::error_code& ec)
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

    bool on_string_part(json::string_view part, std::size_t, json::error_code& ec)
    {
        return collect(part, maximumStringSize, ec);
    }

    bool on_string(json::string_view part, std::size_t, json::error_code& ec)
    {
        if (!collect(part, maximumStringSize, ec)) {
            return false;
        }
        return scalar(Kind::String, ec);
    }

    bool on_number_part(json::string_view part, json::error_code& ec)
    {
        return collect(part, maximumNumberSize, ec);
    }

    bool on_int64(std::int64_t, json::string_view part, json::error_code& ec)
    {
        return number(part, ec);
    }

    bool on_uint64(std::uint64_t, json::string_view part, json::error_code& ec)
    {
        return number(part, ec);
    }

    bool on_double(double, json::string_view part, json::error_code& ec)
    {
        // The numeric conversion result is deliberately ignored; the token is authoritative.
        return number(part, ec);
    }

    bool on_bool(bool value, json::error_code& ec)
    {
        m_text = value ? "true" : "false";
        return scalar(Kind::Bool, ec);
    }

    bool on_null(json::error_code& ec)
    {
        m_text = "null";
        return scalar(Kind::Null, ec);
    }

    bool on_comment_part(json::string_view, json::error_code& ec)
    {
        return fail(Error::InvalidJson, ec);
    }

    bool on_comment(json::string_view, json::error_code& ec)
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
    bool fail(Error error, json::error_code& ec)
    {
        m_failure = error;
        ec = json::error::syntax;
        return false;
    }

    bool count(json::error_code& ec)
    {
        if (m_count == m_nodeLimit) {
            return fail(Error::NodeLimit, ec);
        }
        ++m_count;
        return true;
    }

    bool collect(json::string_view part, std::size_t limit, json::error_code& ec)
    {
        if (m_text.size() > limit || part.size() > limit - m_text.size()) {
            return fail(Error::SizeLimit, ec);
        }
        if (!part.empty()) {
            m_text.append(part.data(), part.size());
        }
        return true;
    }

    bool begin(Kind kind, json::error_code& ec)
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

    bool end(json::error_code& ec)
    {
        if (m_frames.empty()) {
            return fail(Error::InvalidJson, ec);
        }
        auto node = std::move(m_frames.back().node);
        m_frames.pop_back();
        return attach(std::move(node), ec);
    }

    bool attach(Node node, json::error_code& ec)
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

    bool scalar(Kind kind, json::error_code& ec)
    {
        if (!count(ec)) {
            return false;
        }
        Node node{.kind = kind, .text = std::move(m_text)};
        m_text.clear();
        return attach(std::move(node), ec);
    }

    bool number(json::string_view part, json::error_code& ec)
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

[[nodiscard]] Error parseError(const json::error_code& error)
{
    if (error == json::error::too_deep) {
        return Error::DepthLimit;
    }
    if (error == json::error::object_too_large || error == json::error::array_too_large ||
        error == json::error::key_too_large || error == json::error::string_too_large ||
        error == json::error::number_too_large || error == json::error::exponent_overflow) {
        return Error::SizeLimit;
    }
    return Error::InvalidJson;
}

[[nodiscard]] auto parse(
    std::string_view input,
    std::size_t depthLimit = maximumDepth,
    std::size_t nodeLimit = maximumNodes) -> std::expected<Node, Error>
{
    if (input.size() > maximumMessageSize) {
        return std::unexpected{Error::SizeLimit};
    }
    if (input.empty()) {
        return std::unexpected{Error::InvalidJson};
    }
    json::parse_options options{};
    options.max_depth = depthLimit;
    options.numbers = json::number_precision::none;
    json::basic_parser<Handler> parser{options, nodeLimit};
    json::error_code ec{};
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

[[nodiscard]] bool append(std::string& output, std::string_view part)
{
    if (part.size() > maximumMessageSize - output.size()) {
        return false;
    }
    output.append(part);
    return true;
}

[[nodiscard]] bool appendString(std::string& output, std::string_view text)
{
    // Each input string is bounded; escaping is delegated to Boost.JSON.
    const auto wire = json::serialize(json::value(json::string_view{text.data(), text.size()}));
    return append(output, wire);
}

[[nodiscard]] bool emit(const Node& node, std::string& output)
{
    if (node.kind == Kind::String) {
        return appendString(output, node.text);
    }
    if (node.kind != Kind::Object && node.kind != Kind::Array) {
        return append(output, node.text);
    }
    const bool object = node.kind == Kind::Object;
    if (!append(output, object ? "{" : "[")) {
        return false;
    }
    bool first = true;
    for (const auto& child : node.children) {
        if ((!first && !append(output, ",")) ||
            (object && (!appendString(output, child.key) || !append(output, ":"))) ||
            !emit(child, output)) {
            return false;
        }
        first = false;
    }
    return append(output, object ? "}" : "]");
}

[[nodiscard]] auto serialize(const Node& node) -> std::expected<std::string, Error>
{
    std::string output{};
    if (!emit(node, output)) {
        return std::unexpected{Error::SizeLimit};
    }
    return output;
}

[[nodiscard]] bool validMethod(std::string_view method)
{
    return !method.empty() && method.size() <= 128 && !method.starts_with("rpc.") &&
           std::ranges::all_of(method, [](char c) {
               return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
                      c == '_' || c == '.';
           });
}

[[nodiscard]] bool validSubscription(std::string_view id) noexcept
{
    return !id.empty() && id.size() <= maximumSubscriptionIdSize &&
           std::ranges::all_of(id, [](char c) {
               return c >= 0x21 && c <= 0x7e;
           });
}

[[nodiscard]] auto decodeReply(const Node* result, const Node* error) -> std::expected<Reply, Error>
{
    if (result) {
        auto output = serialize(*result);
        if (!output) {
            return std::unexpected{output.error()};
        }
        return Reply{Success{std::move(*output)}};
    }
    const auto* code = field(*error, "code");
    const auto* message = field(*error, "message");
    const auto* data = field(*error, "data");
    if (!code || code->kind != Kind::Number || !message || message->kind != Kind::String) {
        return std::unexpected{Error::InvalidRemoteError};
    }
    std::int64_t value{};
    const auto* last = code->text.data() + code->text.size();
    const auto [end, ec] = std::from_chars(code->text.data(), last, value);
    if (ec != std::errc{} || end != last) {
        return std::unexpected{Error::InvalidRemoteError};
    }
    RemoteError remote{.code = value, .message = message->text};
    if (data) {
        auto output = serialize(*data);
        if (!output) {
            return std::unexpected{output.error()};
        }
        remote.data = std::move(*output);
    }
    return Reply{std::move(remote)};
}

[[nodiscard]] auto validateProjectionField(
    std::span<const ProjectionField> fields,
    std::size_t index) noexcept -> std::expected<void, Error>
{
    const auto& spec = fields[index];
    if (spec.key.size() > maximumKeySize) {
        return std::unexpected{Error::SizeLimit};
    }
    if ((spec.kind != ProjectionKind::String && spec.kind != ProjectionKind::Boolean) ||
        std::ranges::find(fields.first(index), spec.key, &ProjectionField::key) !=
            fields.first(index).end()) {
        return std::unexpected{Error::InvalidResult};
    }
    return {};
}

[[nodiscard]] auto projectRow(const Node& node, std::span<const ProjectionField> fields)
    -> std::expected<ProjectedRow, Error>
{
    if (node.kind != Kind::Object) {
        return std::unexpected{Error::InvalidResult};
    }
    ProjectedRow output;
    output.reserve(fields.size());
    for (std::size_t index{}; index < fields.size(); ++index) {
        const auto valid = validateProjectionField(fields, index);
        if (!valid) {
            return std::unexpected{valid.error()};
        }
        const auto& spec = fields[index];
        const auto* member = field(node, spec.key);
        if (!member) {
            return std::unexpected{Error::InvalidResult};
        }
        if (spec.kind == ProjectionKind::String && member->kind == Kind::String) {
            output.emplace_back(member->text);
        } else if (spec.kind == ProjectionKind::Boolean && member->kind == Kind::Bool) {
            output.emplace_back(member->text == "true");
        } else {
            return std::unexpected{Error::InvalidResult};
        }
    }
    return output;
}

}

auto projectStrings(const Success& result, std::span<const std::string_view> keys)
    -> std::expected<std::vector<std::string>, Error>
{
    if (keys.size() > maximumProjectionFields) {
        return std::unexpected{Error::SizeLimit};
    }
    std::array<ProjectionField, maximumProjectionFields> fields{};
    for (std::size_t index{}; index < keys.size(); ++index) {
        fields[index].key = keys[index];
    }
    auto row = projectFields(result, std::span{fields}.first(keys.size()));
    if (!row) {
        return std::unexpected{row.error()};
    }
    std::vector<std::string> output;
    output.reserve(row->size());
    for (auto& member : *row) {
        output.push_back(std::get<std::string>(std::move(member)));
    }
    return output;
}

auto projectOptionalStrings(const Success& result, std::span<const std::string_view> keys)
    -> std::expected<std::vector<std::optional<std::string>>, Error>
{
    if (keys.size() > maximumProjectionFields) {
        return std::unexpected{Error::SizeLimit};
    }
    const auto parsed = parse(result.json);
    if (!parsed) {
        return std::unexpected{parsed.error()};
    }
    if (parsed->kind != Kind::Object) {
        return std::unexpected{Error::InvalidResult};
    }
    std::array<ProjectionField, maximumProjectionFields> fields{};
    for (std::size_t index{}; index < keys.size(); ++index) {
        fields[index].key = keys[index];
    }
    const auto schema = std::span{fields}.first(keys.size());
    std::vector<std::optional<std::string>> output;
    output.reserve(keys.size());
    for (std::size_t index{}; index < keys.size(); ++index) {
        const auto valid = validateProjectionField(schema, index);
        if (!valid) {
            return std::unexpected{valid.error()};
        }
        const auto* member = field(*parsed, keys[index]);
        if (!member) {
            output.emplace_back(std::nullopt);
        } else if (member->kind == Kind::String) {
            output.emplace_back(member->text);
        } else {
            return std::unexpected{Error::InvalidResult};
        }
    }
    return output;
}

auto projectFields(const Success& result, std::span<const ProjectionField> fields)
    -> std::expected<ProjectedRow, Error>
{
    if (fields.size() > maximumProjectionFields) {
        return std::unexpected{Error::SizeLimit};
    }
    const auto parsed = parse(result.json);
    if (!parsed) {
        return std::unexpected{parsed.error()};
    }
    return projectRow(*parsed, fields);
}

auto projectRows(const Success& result, std::span<const ProjectionField> fields)
    -> std::expected<std::vector<ProjectedRow>, Error>
{
    if (fields.size() > maximumProjectionFields) {
        return std::unexpected{Error::SizeLimit};
    }
    const auto parsed = parse(result.json);
    if (!parsed) {
        return std::unexpected{parsed.error()};
    }
    if (parsed->kind != Kind::Array) {
        return std::unexpected{Error::InvalidResult};
    }
    // An empty result must not conceal an invalid caller schema.
    if (parsed->children.empty()) {
        for (std::size_t index{}; index < fields.size(); ++index) {
            const auto valid = validateProjectionField(fields, index);
            if (!valid) {
                return std::unexpected{valid.error()};
            }
        }
    }
    std::vector<ProjectedRow> output;
    output.reserve(parsed->children.size());
    for (const auto& child : parsed->children) {
        auto row = projectRow(child, fields);
        if (!row) {
            return std::unexpected{row.error()};
        }
        output.push_back(std::move(*row));
    }
    return output;
}

auto encodeRequest(RequestId id, std::string_view method, std::string_view params)
    -> std::expected<std::string, Error>
{
    if (!validMethod(method)) {
        return std::unexpected{Error::InvalidMethod};
    }
    const auto parsed = parse(params, maximumDepth - 1, maximumNodes - 4);
    if (!parsed) {
        return std::unexpected{parsed.error()};
    }
    if (parsed->kind != Kind::Object && parsed->kind != Kind::Array) {
        return std::unexpected{Error::InvalidParams};
    }
    std::string output{"{\"jsonrpc\":\"2.0\",\"id\":\""};
    if (!append(output, std::to_string(id.value)) || !append(output, "\",\"method\":\"") ||
        !append(output, method) || !append(output, "\",\"params\":") || !append(output, params) ||
        !append(output, "}")) {
        return std::unexpected{Error::SizeLimit};
    }
    return output;
}

auto decodeResponse(RequestId expectedId, std::string_view payload) -> std::expected<Reply, Error>
{
    auto parsed = parse(payload);
    if (!parsed) {
        return std::unexpected{parsed.error()};
    }
    const auto* version = field(*parsed, "jsonrpc");
    const auto* id = field(*parsed, "id");
    const auto* result = field(*parsed, "result");
    const auto* error = field(*parsed, "error");
    if (!version || version->kind != Kind::String || version->text != "2.0" || !id ||
        (result == nullptr) == (error == nullptr)) {
        return std::unexpected{Error::InvalidEnvelope};
    }
    if (id->kind != Kind::String || id->text != std::to_string(expectedId.value)) {
        return std::unexpected{Error::CorrelationMismatch};
    }
    return decodeReply(result, error);
}

auto decodeInbound(std::string_view payload) -> std::expected<Inbound, Error>
{
    const auto parsed = parse(payload);
    if (!parsed) {
        return std::unexpected{parsed.error()};
    }
    const auto* version = field(*parsed, "jsonrpc");
    if (!version || version->kind != Kind::String || version->text != "2.0") {
        return std::unexpected{Error::InvalidEnvelope};
    }
    const auto* id = field(*parsed, "id");
    const auto* result = field(*parsed, "result");
    const auto* error = field(*parsed, "error");
    const auto* method = field(*parsed, "method");
    const auto* params = field(*parsed, "params");
    if (method) {
        if (id || result || error || method->kind != Kind::String ||
            method->text != "eth_subscription" || !params || params->kind != Kind::Object) {
            return std::unexpected{Error::InvalidNotification};
        }
        const auto* subscription = field(*params, "subscription");
        const auto* notificationResult = field(*params, "result");
        if (!subscription || subscription->kind != Kind::String || !notificationResult ||
            field(*params, "error") || !validSubscription(subscription->text)) {
            return std::unexpected{Error::InvalidNotification};
        }
        auto output = serialize(*notificationResult);
        if (!output) {
            return std::unexpected{output.error()};
        }
        return Inbound{SubscriptionNotification{subscription->text, Success{std::move(*output)}}};
    }
    if (params || !id || (result == nullptr) == (error == nullptr)) {
        return std::unexpected{Error::InvalidEnvelope};
    }
    if (id->kind != Kind::String || id->text.empty() ||
        (id->text.size() > 1 && id->text.front() == '0')) {
        return std::unexpected{Error::InvalidResponseId};
    }
    std::uint64_t value{};
    const auto* last = id->text.data() + id->text.size();
    const auto [end, ec] = std::from_chars(id->text.data(), last, value);
    if (ec != std::errc{} || end != last) {
        return std::unexpected{Error::InvalidResponseId};
    }
    auto reply = decodeReply(result, error);
    if (!reply) {
        return std::unexpected{reply.error()};
    }
    return Inbound{Response{RequestId{value}, std::move(*reply)}};
}

SessionRouter::SessionRouter(std::uint64_t first) noexcept : m_next(first)
{
}

auto SessionRouter::begin(std::string_view method, std::string_view params)
    -> std::expected<PendingRequest, RoutingFailure>
{
    if (!m_active) {
        return std::unexpected{RoutingFailure{RoutingError::Closed}};
    }
    if (m_pending) {
        return std::unexpected{RoutingFailure{RoutingError::Busy}};
    }
    if (m_next == 0) {
        return std::unexpected{RoutingFailure{RoutingError::Exhausted}};
    }
    const RequestId id{m_next};
    try {
        auto wire = encodeRequest(id, method, params);
        if (!wire) {
            return std::unexpected{RoutingFailure{wire.error()}};
        }
        m_pending = id;
        m_next = m_next == std::numeric_limits<std::uint64_t>::max() ? 0 : m_next + 1;
        return PendingRequest{id, std::move(*wire)};
    } catch (...) {
        return std::unexpected{RoutingFailure{RoutingError::ResourceFailure}};
    }
}

auto SessionRouter::registerSubscription(std::string_view id) -> std::expected<void, RoutingError>
{
    if (!m_active) {
        return std::unexpected{RoutingError::Closed};
    }
    if (!validSubscription(id)) {
        return std::unexpected{RoutingError::InvalidSubscription};
    }
    if (std::ranges::find(m_subscriptions, id) != m_subscriptions.end()) {
        return std::unexpected{RoutingError::DuplicateSubscription};
    }
    if (m_subscriptions.size() == maximumSubscriptions) {
        return std::unexpected{RoutingError::SubscriptionLimit};
    }
    try {
        m_subscriptions.emplace_back(id);
        return {};
    } catch (...) {
        return std::unexpected{RoutingError::ResourceFailure};
    }
}

auto SessionRouter::removeSubscription(std::string_view id) -> std::expected<void, RoutingError>
{
    if (!m_active) {
        return std::unexpected{RoutingError::Closed};
    }
    const auto found = std::ranges::find(m_subscriptions, id);
    if (found == m_subscriptions.end()) {
        return std::unexpected{RoutingError::UnknownSubscription};
    }
    m_subscriptions.erase(found);
    return {};
}

auto SessionRouter::route(std::string_view payload) -> std::expected<Inbound, RoutingFailure>
{
    if (!m_active) {
        return std::unexpected{RoutingFailure{RoutingError::Closed}};
    }
    try {
        auto message = decodeInbound(payload);
        if (!message) {
            invalidate();
            return std::unexpected{RoutingFailure{message.error()}};
        }
        if (const auto* response = std::get_if<Response>(&*message)) {
            if (!m_pending || response->id != *m_pending) {
                invalidate();
                return std::unexpected{RoutingFailure{RoutingError::UnexpectedResponse}};
            }
            m_pending.reset();
        } else {
            const auto& notification = std::get<SubscriptionNotification>(*message);
            if (std::ranges::find(m_subscriptions, notification.subscription) ==
                m_subscriptions.end()) {
                invalidate();
                return std::unexpected{RoutingFailure{RoutingError::UnknownSubscription}};
            }
        }
        return std::move(*message);
    } catch (...) {
        invalidate();
        return std::unexpected{RoutingFailure{RoutingError::ResourceFailure}};
    }
}

void SessionRouter::invalidate() noexcept
{
    m_active = false;
    m_pending.reset();
    m_subscriptions.clear();
}

bool SessionRouter::active() const noexcept
{
    return m_active;
}

std::optional<RequestId> SessionRouter::pending() const noexcept
{
    return m_pending;
}

std::size_t SessionRouter::subscriptionCount() const noexcept
{
    return m_subscriptions.size();
}

auto NotificationQueue::push(const SubscriptionNotification& notification)
    -> std::expected<void, QueueError>
{
    if (!m_active) {
        return std::unexpected{QueueError::Closed};
    }
    const auto fail = [this](QueueError error) -> std::expected<void, QueueError> {
        m_active = false;
        m_failure = error;
        return std::unexpected{error};
    };
    if (!validSubscription(notification.subscription) || notification.result.json.empty()) {
        return fail(QueueError::InvalidNotification);
    }
    if (m_queue.size() == maximumQueuedNotifications) {
        return fail(QueueError::CountLimit);
    }
    const auto remaining = maximumQueuedNotificationBytes - m_bytes;
    const auto idBytes = notification.subscription.size();
    const auto resultBytes = notification.result.json.size();
    if (idBytes > remaining || resultBytes > remaining - idBytes) {
        return fail(QueueError::ByteLimit);
    }
    try {
        m_queue.push_back(notification);
    } catch (...) {
        return fail(QueueError::ResourceFailure);
    }
    m_bytes += idBytes + resultBytes;
    return {};
}

auto NotificationQueue::pop() noexcept -> std::optional<SubscriptionNotification>
{
    if (m_queue.empty()) {
        return std::nullopt;
    }
    auto notification = std::move(m_queue.front());
    m_bytes -= notification.subscription.size() + notification.result.json.size();
    m_queue.pop_front();
    return notification;
}

void NotificationQueue::close() noexcept
{
    m_active = false;
}

bool NotificationQueue::active() const noexcept
{
    return m_active;
}

auto NotificationQueue::failure() const noexcept -> std::optional<QueueError>
{
    return m_failure;
}

auto NotificationQueue::size() const noexcept -> std::size_t
{
    return m_queue.size();
}

auto NotificationQueue::queuedBytes() const noexcept -> std::size_t
{
    return m_bytes;
}

auto SubscriptionSession::subscribe(std::string_view params)
    -> std::expected<PendingRequest, SubscriptionFailure>
{
    if (m_phase != SubscriptionPhase::Ready) {
        return std::unexpected{SubscriptionFailure{SubscriptionError::InvalidState}};
    }
    try {
        const auto parsed = parse(params);
        if (!parsed || parsed->kind != Kind::Array) {
            abandon();
            return std::unexpected{SubscriptionFailure{
                RoutingFailure{parsed ? Error::InvalidParams : parsed.error()}}};
        }
        auto request = m_router.begin("eth_subscribe", params);
        if (!request) {
            abandon();
            return std::unexpected{SubscriptionFailure{request.error()}};
        }
        m_phase = SubscriptionPhase::SubscribePending;
        return std::move(*request);
    } catch (...) {
        abandon();
        return std::unexpected{SubscriptionFailure{SubscriptionError::ResourceFailure}};
    }
}

auto SubscriptionSession::unsubscribe() -> std::expected<PendingRequest, SubscriptionFailure>
{
    if (m_phase != SubscriptionPhase::Active) {
        return std::unexpected{SubscriptionFailure{SubscriptionError::InvalidState}};
    }
    try {
        std::string params{"["};
        if (!appendString(params, m_subscription)) {
            abandon();
            return std::unexpected{SubscriptionFailure{SubscriptionError::ResourceFailure}};
        }
        params += ']';
        auto request = m_router.begin("eth_unsubscribe", params);
        if (!request) {
            abandon();
            return std::unexpected{SubscriptionFailure{request.error()}};
        }
        m_phase = SubscriptionPhase::UnsubscribePending;
        return std::move(*request);
    } catch (...) {
        abandon();
        return std::unexpected{SubscriptionFailure{SubscriptionError::ResourceFailure}};
    }
}

auto SubscriptionSession::receive(std::string_view payload)
    -> std::expected<void, SubscriptionFailure>
{
    const auto fail =
        [this](SubscriptionFailure error) -> std::expected<void, SubscriptionFailure> {
        abandon();
        return std::unexpected{std::move(error)};
    };
    if (m_phase == SubscriptionPhase::Closed || m_phase == SubscriptionPhase::Failed) {
        return std::unexpected{SubscriptionFailure{SubscriptionError::InvalidState}};
    }
    if (m_phase == SubscriptionPhase::Ready) {
        return fail(SubscriptionError::InvalidState);
    }
    try {
        auto message = m_router.route(payload);
        if (!message) {
            return fail(message.error());
        }
        if (const auto* notification = std::get_if<SubscriptionNotification>(&*message)) {
            const auto queued = m_queue.push(*notification);
            if (!queued) {
                return fail(queued.error());
            }
            return {};
        }
        auto& response = std::get<Response>(*message);
        if (auto* remote = std::get_if<RemoteError>(&response.reply)) {
            return fail(std::move(*remote));
        }
        auto parsed = parse(std::get<Success>(response.reply).json);
        if (!parsed) {
            return fail(RoutingFailure{parsed.error()});
        }
        if (m_phase == SubscriptionPhase::SubscribePending) {
            if (parsed->kind != Kind::String || !validSubscription(parsed->text)) {
                return fail(SubscriptionError::InvalidReply);
            }
            const auto registered = m_router.registerSubscription(parsed->text);
            if (!registered) {
                return fail(RoutingFailure{registered.error()});
            }
            m_subscription = std::move(parsed->text);
            m_phase = SubscriptionPhase::Active;
            return {};
        }
        if (m_phase != SubscriptionPhase::UnsubscribePending || parsed->kind != Kind::Bool) {
            return fail(SubscriptionError::InvalidReply);
        }
        if (parsed->text != "true") {
            return fail(SubscriptionError::UnsubscribeRejected);
        }
        const auto removed = m_router.removeSubscription(m_subscription);
        if (!removed) {
            return fail(RoutingFailure{removed.error()});
        }
        m_router.invalidate();
        m_queue.close();
        m_subscription.clear();
        m_phase = SubscriptionPhase::Closed;
        return {};
    } catch (...) {
        return fail(SubscriptionError::ResourceFailure);
    }
}

auto SubscriptionSession::pop() noexcept -> std::optional<SubscriptionNotification>
{
    return m_queue.pop();
}

void SubscriptionSession::abandon() noexcept
{
    if (m_phase != SubscriptionPhase::Closed) {
        m_router.invalidate();
        m_queue.close();
        m_subscription.clear();
        m_phase = SubscriptionPhase::Failed;
    }
}

SubscriptionPhase SubscriptionSession::phase() const noexcept
{
    return m_phase;
}

std::size_t SubscriptionSession::queued() const noexcept
{
    return m_queue.size();
}

}
