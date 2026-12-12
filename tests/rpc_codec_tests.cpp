#include <array>
#include <cstdint>
#include <cstdio>
#include <expected>
#include <optional>
#include <limits>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

import onchain.rpc.codec;

namespace {

namespace rpc = onchain::rpc::codec;

using rpc::Error;

constexpr rpc::RequestId id{18446744073709551615ull};

template <typename T>
bool fails(const std::expected<T, Error>& result, Error error)
{
    return !result && result.error() == error;
}

std::string response(std::string_view value)
{
    return std::string{R"({"jsonrpc":"2.0","id":"18446744073709551615","result":)"} +
           std::string{value} + "}";
}

bool resultEquals(std::string_view input, std::string_view expected)
{
    const auto reply = rpc::decodeResponse(id, response(input));
    if (!reply || !std::holds_alternative<rpc::Success>(*reply)) {
        std::fprintf(stderr, "Expected a successful response for a public test vector.\n");
        return false;
    }
    const auto& actual = std::get<rpc::Success>(*reply).json;
    if (actual != expected) {
        std::fprintf(
            stderr,
            "Normalized JSON mismatch: actual size %zu, expected size %zu\n",
            actual.size(),
            expected.size());
        return false;
    }
    return true;
}

int requestTest()
{
    const auto wire = rpc::encodeRequest(id, "eth_chainId");
    if (!wire ||
        *wire !=
            R"({"jsonrpc":"2.0","id":"18446744073709551615","method":"eth_chainId","params":[]})") {
        return 1;
    }
    constexpr std::string_view params{R"({"x":9007199254740993,"y":1.234567890123456789e-10})"};
    const auto named = rpc::encodeRequest({0}, "example.method", params);
    if (!named ||
        *named !=
            R"({"jsonrpc":"2.0","id":"0","method":"example.method","params":{"x":9007199254740993,"y":1.234567890123456789e-10}})") {
        return 2;
    }
    if (!fails(rpc::encodeRequest(id, "rpc.internal"), Error::InvalidMethod) ||
        !fails(rpc::encodeRequest(id, "bad\"method"), Error::InvalidMethod) ||
        !fails(rpc::encodeRequest(id, ""), Error::InvalidMethod) ||
        !fails(rpc::encodeRequest(id, std::string(129, 'a')), Error::InvalidMethod) ||
        !fails(rpc::encodeRequest(id, "method", "null"), Error::InvalidParams) ||
        !fails(rpc::encodeRequest(id, "method", "[]{}"), Error::InvalidJson) ||
        !fails(rpc::encodeRequest(id, "method", R"({"a":1,"a":2})"), Error::DuplicateKey)) {
        return 3;
    }
    return 0;
}

int responseTest()
{
    if (!resultEquals("null", "null") || !resultEquals("true", "true") ||
        !resultEquals(R"("0x14a34")", R"("0x14a34")") ||
        !resultEquals(
            R"([9007199254740993,18446744073709551616,0.1234567890123456789,1e300,-0,1E-9])",
            R"([9007199254740993,18446744073709551616,0.1234567890123456789,1e300,-0,1E-9])") ||
        !resultEquals(
            R"({"x": [1, {"x":false}], "y": "\u0061"})", R"({"x":[1,{"x":false}],"y":"a"})") ||
        !resultEquals(R"("\u0000")", R"("\u0000")")) {
        return 10;
    }

    const auto error = rpc::decodeResponse(
        id,
        R"({"jsonrpc":"2.0","id":"18446744073709551615","error":{"code":-32601,"message":"Not found","data":{"n":18446744073709551616}}})");
    if (!error || !std::holds_alternative<rpc::RemoteError>(*error)) {
        return 11;
    }
    const auto& remote = std::get<rpc::RemoteError>(*error);
    if (remote.code != -32601 || remote.message != "Not found" || !remote.data ||
        *remote.data != R"({"n":18446744073709551616})") {
        return 12;
    }
    const auto nullData = rpc::decodeResponse(
        {0},
        R"({"jsonrpc":"2.0","id":"0","error":{"code":-9223372036854775808,"message":"","data":null}})");
    if (!nullData || !std::holds_alternative<rpc::RemoteError>(*nullData)) {
        return 13;
    }
    const auto& item = std::get<rpc::RemoteError>(*nullData);
    if (item.code != std::numeric_limits<std::int64_t>::min() || !item.data ||
        *item.data != "null") {
        return 14;
    }
    const auto absentData = rpc::decodeResponse(
        {0}, R"({"jsonrpc":"2.0","id":"0","error":{"code":1,"message":"error"}})");
    return absentData && std::holds_alternative<rpc::RemoteError>(*absentData) &&
                   !std::get<rpc::RemoteError>(*absentData).data
               ? 0
               : 15;
}

int projectionTest()
{
    constexpr std::array<std::string_view, 2> keys{"hash", "number"};
    const auto result = rpc::projectStrings(
        rpc::Success{
            R"({"number":"0xffffffffffffffff","hash":"0xabc","other":{"n":18446744073709551616}})"},
        keys);
    if (!result || *result != std::vector<std::string>{"0xabc", "0xffffffffffffffff"}) {
        return 70;
    }
    for (const std::string_view value :
         {"null",
          "[]",
          R"({"hash":"x"})",
          R"({"hash":null,"number":"1"})",
          R"({"hash":"x","number":1})"}) {
        if (!fails(
                rpc::projectStrings(rpc::Success{std::string{value}}, keys),
                Error::InvalidResult)) {
            return 71;
        }
    }
    constexpr std::array<std::string_view, 2> duplicate{"hash", "hash"};
    if (!fails(
            rpc::projectStrings(rpc::Success{R"({"hash":"x"})"}, duplicate),
            Error::InvalidResult) ||
        !fails(
            rpc::projectStrings(
                rpc::Success{R"({"hash":"x","number":"1","other":{"x":1,"x":2}})"}, keys),
            Error::DuplicateKey)) {
        return 72;
    }
    const std::array<std::string_view, 17> tooMany{};
    if (!fails(rpc::projectStrings(rpc::Success{"{}"}, tooMany), Error::SizeLimit)) {
        return 73;
    }
    const auto optional = rpc::projectOptionalStrings(
        rpc::Success{R"({"number":"0x0","other":true})"}, keys);
    if (!optional || optional->size() != 2 || (*optional)[0] ||
        (*optional)[1] != "0x0") {
        return 74;
    }
    for (const std::string_view value :
         {"null", "[]", R"({"hash":null})", R"({"number":0})", R"({"hash":true})"}) {
        if (!fails(rpc::projectOptionalStrings({std::string{value}}, keys),
                   Error::InvalidResult)) {
            return 75;
        }
    }
    if (!fails(rpc::projectOptionalStrings({"{}"}, duplicate), Error::InvalidResult) ||
        !fails(rpc::projectOptionalStrings({"{}"}, tooMany), Error::SizeLimit) ||
        !fails(rpc::projectOptionalStrings({R"({"other":{"x":1,"x":2}})"}, keys),
               Error::DuplicateKey)) {
        return 76;
    }
    return 0;
}

int rowProjectionTest()
{
    using rpc::ProjectionKind;
    constexpr std::array fields{
        rpc::ProjectionField{"hash", ProjectionKind::String},
        rpc::ProjectionField{"removed", ProjectionKind::Boolean}};
    const auto result = rpc::projectRows(
        rpc::Success{
            R"([{"removed":false,"hash":"first","other":{"n":18446744073709551616}},{"hash":"second","removed":true}])"},
        fields);
    if (!result || result->size() != 2 || (*result)[0].size() != 2 || (*result)[1].size() != 2 ||
        (*result)[0][0] != rpc::ProjectedValue{std::string{"first"}} ||
        (*result)[0][1] != rpc::ProjectedValue{false} ||
        (*result)[1][0] != rpc::ProjectedValue{std::string{"second"}} ||
        (*result)[1][1] != rpc::ProjectedValue{true}) {
        return 80;
    }
    const auto single =
        rpc::projectFields(rpc::Success{R"({"hash":"second","removed":true})"}, fields);
    const auto empty = rpc::projectRows(rpc::Success{"[]"}, fields);
    if (!single || *single != (*result)[1] || !empty || !empty->empty()) {
        return 81;
    }
    for (const std::string_view value :
         {"null",
          "{}",
          "[null]",
          R"([{"hash":"x","removed":false},{"hash":"y"}])",
          R"([{"hash":"x","removed":"false"}])",
          R"([{"hash":"x","removed":0}])",
          R"([{"hash":false,"removed":true}])",
          R"([{"hash":"x","removed":null}])"}) {
        if (!fails(
                rpc::projectRows(rpc::Success{std::string{value}}, fields), Error::InvalidResult)) {
            return 82;
        }
    }
    constexpr std::array duplicate{
        rpc::ProjectionField{"hash", ProjectionKind::String},
        rpc::ProjectionField{"hash", ProjectionKind::Boolean}};
    const std::array invalid{rpc::ProjectionField{"hash", static_cast<ProjectionKind>(99)}};
    const std::array<rpc::ProjectionField, 17> tooMany{};
    const std::string oversizedKey(257, 'a');
    const std::array longKey{rpc::ProjectionField{oversizedKey, ProjectionKind::String}};
    if (!fails(rpc::projectRows(rpc::Success{"[]"}, duplicate), Error::InvalidResult) ||
        !fails(rpc::projectRows(rpc::Success{"[]"}, invalid), Error::InvalidResult) ||
        !fails(rpc::projectRows(rpc::Success{"[]"}, tooMany), Error::SizeLimit) ||
        !fails(rpc::projectRows(rpc::Success{"[]"}, longKey), Error::SizeLimit) ||
        !fails(rpc::projectFields(rpc::Success{"[]"}, fields), Error::InvalidResult) ||
        !fails(
            rpc::projectRows(
                rpc::Success{R"([{"hash":"x","removed":false,"unknown":{"x":1,"x":2}}])"}, fields),
            Error::DuplicateKey)) {
        return 83;
    }
    std::string large{"["};
    for (std::size_t index{}; index < 1025; ++index) {
        if (index != 0) {
            large += ',';
        }
        large += R"({"hash":"x","removed":false})";
    }
    large += ']';
    if (!fails(rpc::projectRows(rpc::Success{large}, fields), Error::SizeLimit)) {
        return 84;
    }
    return 0;
}

int malformedTest()
{
    const auto check = [](std::string_view input, Error error) {
        return fails(rpc::decodeResponse({1}, input), error);
    };
    if (!check(R"({"jsonrpc":"1.0","id":"1","result":null})", Error::InvalidEnvelope) ||
        !check(R"({"jsonrpc":"2.0","id":"1"})", Error::InvalidEnvelope) ||
        !check(
            R"({"jsonrpc":"2.0","id":"1","result":null,"error":null})", Error::InvalidEnvelope) ||
        !check(R"({"jsonrpc":"2.0","id":1,"result":null})", Error::CorrelationMismatch) ||
        !check(R"({"jsonrpc":"2.0","id":null,"result":null})", Error::CorrelationMismatch) ||
        !check(R"({"jsonrpc":"2.0","id":"01","result":null})", Error::CorrelationMismatch) ||
        !check(R"({"jsonrpc":"2.0","id":"1","\u0069d":"1","result":null})", Error::DuplicateKey) ||
        !check(R"({"jsonrpc":"2.0","id":"1","result":{"a":1,"\u0061":2}})", Error::DuplicateKey) ||
        !check(
            R"({"jsonrpc":"2.0","id":"1","error":{"code":-1.0,"message":""}})",
            Error::InvalidRemoteError) ||
        !check(
            R"({"jsonrpc":"2.0","id":"1","error":{"code":9223372036854775808,"message":""}})",
            Error::InvalidRemoteError) ||
        !check(
            R"({"jsonrpc":"2.0","id":"1","error":{"code":1,"message":null}})",
            Error::InvalidRemoteError) ||
        !check(R"({"jsonrpc":"2.0","id":"1","result":null} {})", Error::InvalidJson) ||
        !check(R"({"jsonrpc":"2.0","id":"1","result":[1,]})", Error::InvalidJson) ||
        !check(R"({"jsonrpc":"2.0","id":"1","result":/*comment*/null})", Error::InvalidJson) ||
        !check(R"({"jsonrpc":"2.0","id":"1","result":"\ud800"})", Error::InvalidJson) ||
        !check("[]", Error::InvalidEnvelope)) {
        return 20;
    }
    std::string invalidUtf8{"\""};
    invalidUtf8.push_back(static_cast<char>(0xc0));
    invalidUtf8.push_back(static_cast<char>(0x80));
    invalidUtf8 += "\"";
    return fails(rpc::decodeResponse(id, response(invalidUtf8)), Error::InvalidJson) ? 0 : 21;
}

int limitsTest()
{
    const auto nested = [](std::size_t depth) {
        return std::string(depth, '[') + "0" + std::string(depth, ']');
    };
    if (!rpc::encodeRequest(id, "method", nested(rpc::maximumDepth - 1)) ||
        !fails(rpc::encodeRequest(id, "method", nested(rpc::maximumDepth)), Error::DepthLimit) ||
        !resultEquals(nested(rpc::maximumDepth - 1), nested(rpc::maximumDepth - 1)) ||
        !fails(rpc::decodeResponse(id, response(nested(rpc::maximumDepth))), Error::DepthLimit) ||
        !fails(
            rpc::decodeResponse(id, std::string(rpc::maximumMessageSize + 1, ' ')),
            Error::SizeLimit)) {
        return 30;
    }
    std::string array{"["};
    for (std::size_t index{}; index < 1024; ++index) {
        if (index != 0) {
            array += ",";
        }
        array += "0";
    }
    array += "]";
    if (!rpc::encodeRequest(id, "method", array) ||
        !fails(
            rpc::encodeRequest(id, "method", array.substr(0, array.size() - 1) + ",0]"),
            Error::SizeLimit)) {
        return 31;
    }
    const auto many = "[" + array + "," + array + "," + array + "," + array + "]";
    if (!fails(rpc::encodeRequest(id, "method", many), Error::NodeLimit) ||
        !fails(rpc::decodeResponse(id, response(many)), Error::NodeLimit) ||
        !fails(rpc::decodeResponse(id, response(std::string(129, '9'))), Error::SizeLimit) ||
        !fails(
            rpc::decodeResponse(id, response("\"" + std::string(262145, 'a') + "\"")),
            Error::SizeLimit)) {
        return 32;
    }
    return 0;
}

int inboundTest()
{
    const auto response = rpc::decodeInbound(
        R"({"jsonrpc":"2.0","id":"18446744073709551615","result":[9007199254740993,1E-9]})");
    if (!response || !std::holds_alternative<rpc::Response>(*response)) {
        return 40;
    }
    const auto& correlated = std::get<rpc::Response>(*response);
    if (correlated.id != id || !std::holds_alternative<rpc::Success>(correlated.reply) ||
        std::get<rpc::Success>(correlated.reply).json != "[9007199254740993,1E-9]") {
        return 41;
    }
    const auto remote = rpc::decodeInbound(
        R"({"jsonrpc":"2.0","id":"0","error":{"code":-32601,"message":"Missing","data":null}})");
    if (!remote || !std::holds_alternative<rpc::Response>(*remote)) {
        return 42;
    }
    const auto& rejected = std::get<rpc::Response>(*remote);
    if (rejected.id.value != 0 || !std::holds_alternative<rpc::RemoteError>(rejected.reply) ||
        std::get<rpc::RemoteError>(rejected.reply).code != -32601 ||
        !std::get<rpc::RemoteError>(rejected.reply).data ||
        *std::get<rpc::RemoteError>(rejected.reply).data != "null") {
        return 43;
    }
    std::string wire{
        R"({"jsonrpc":"2.0","method":"eth_subscription","params":{"subscription":"0x00\u0041","result":{"n":18446744073709551616,"s":"\u0061"}}})"};
    const auto event = rpc::decodeInbound(wire);
    wire.clear();
    if (!event || !std::holds_alternative<rpc::SubscriptionNotification>(*event)) {
        return 44;
    }
    const auto& notification = std::get<rpc::SubscriptionNotification>(*event);
    if (notification.subscription != "0x00A" ||
        notification.result.json != R"({"n":18446744073709551616,"s":"a"})") {
        return 45;
    }
    const auto note = [](std::string_view subscription, std::string_view value) {
        return std::string{
                   R"({"jsonrpc":"2.0","method":"eth_subscription","params":{"subscription":)"} +
               std::string{subscription} + ",\"result\":" + std::string{value} + "}}";
    };
    const auto maxId = "\"" + std::string(rpc::maximumSubscriptionIdSize, 'a') + "\"";
    if (!rpc::decodeInbound(note(maxId, "null")) ||
        !fails(
            rpc::decodeInbound(note(maxId.substr(0, maxId.size() - 1) + "a\"", "null")),
            Error::InvalidNotification)) {
        return 46;
    }
    for (const std::string_view invalidId :
         {"null",
          "1",
          "\"\"",
          "\"01\"",
          "\"-1\"",
          "\"+1\"",
          "\"1 \"",
          "\"18446744073709551616\"",
          "\"1e0\""}) {
        const auto message =
            std::string{R"({"jsonrpc":"2.0","id":)"} + std::string{invalidId} + ",\"result\":null}";
        if (!fails(rpc::decodeInbound(message), Error::InvalidResponseId)) {
            return 47;
        }
    }
    for (const std::string_view invalidSubscription :
         {"null", "1", "\"\"", "\"a b\"", "\"a\\u0000\"", "\"\\u0080\""}) {
        if (!fails(
                rpc::decodeInbound(note(invalidSubscription, "null")),
                Error::InvalidNotification)) {
            return 48;
        }
    }
    if (!fails(
            rpc::decodeInbound(
                R"({"jsonrpc":"2.0","method":"eth_subscription","id":"1","params":{"subscription":"0x1","result":null}})"),
            Error::InvalidNotification) ||
        !fails(
            rpc::decodeInbound(
                R"({"jsonrpc":"2.0","method":"eth_subscription","result":null,"params":{"subscription":"0x1","result":null}})"),
            Error::InvalidNotification) ||
        !fails(
            rpc::decodeInbound(
                R"({"jsonrpc":"2.0","method":"eth_subscription","params":{"subscription":"0x1","result":null,"error":null}})"),
            Error::InvalidNotification) ||
        !fails(
            rpc::decodeInbound(
                R"({"jsonrpc":"2.0","method":"eth_subscription","params":{"subscription":"0x1"}})"),
            Error::InvalidNotification) ||
        !fails(
            rpc::decodeInbound(R"({"jsonrpc":"2.0","method":"eth_subscription","params":[]})"),
            Error::InvalidNotification) ||
        !fails(
            rpc::decodeInbound(R"({"jsonrpc":"2.0","method":"unknown","params":{}})"),
            Error::InvalidNotification) ||
        !fails(
            rpc::decodeInbound(R"({"jsonrpc":"2.0","id":"1","params":[],"result":null})"),
            Error::InvalidEnvelope) ||
        !fails(
            rpc::decodeInbound(R"({"jsonrpc":"2.0","id":"1","result":null,"error":null})"),
            Error::InvalidEnvelope) ||
        !fails(
            rpc::decodeInbound(R"({"jsonrpc":"2.0","id":"1","error":{"code":1.0,"message":""}})"),
            Error::InvalidRemoteError) ||
        !fails(rpc::decodeInbound(note("\"0x1\"", R"({"a":1,"\u0061":2})")), Error::DuplicateKey) ||
        !fails(
            rpc::decodeInbound(note("\"0x1\"", std::string(32, '[') + "0" + std::string(32, ']'))),
            Error::DepthLimit) ||
        !fails(
            rpc::decodeInbound(std::string(rpc::maximumMessageSize + 1, ' ')), Error::SizeLimit) ||
        !fails(rpc::decodeInbound("[]"), Error::InvalidEnvelope)) {
        return 49;
    }
    return 0;
}

bool routingFailed(const auto& result, rpc::RoutingError error)
{
    return !result && std::holds_alternative<rpc::RoutingError>(result.error()) &&
           std::get<rpc::RoutingError>(result.error()) == error;
}

int routerTest()
{
    using rpc::RoutingError;
    using rpc::SessionRouter;
    SessionRouter router{};
    const auto rejected = router.begin("");
    if (rejected || !std::holds_alternative<Error>(rejected.error()) ||
        std::get<Error>(rejected.error()) != Error::InvalidMethod || router.pending()) {
        return 50;
    }
    std::string subscription{"0x00A"};
    if (!router.registerSubscription(subscription)) {
        return 51;
    }
    subscription.clear();
    const auto first = router.begin("eth_chainId");
    if (!first || first->id.value != 1 ||
        first->wire != R"({"jsonrpc":"2.0","id":"1","method":"eth_chainId","params":[]})" ||
        !routingFailed(router.begin("eth_chainId"), RoutingError::Busy)) {
        return 52;
    }
    const auto note = router.route(
        R"({"jsonrpc":"2.0","method":"eth_subscription","params":{"subscription":"0x00\u0041","result":18446744073709551616}})");
    if (!note || !std::holds_alternative<rpc::SubscriptionNotification>(*note) ||
        std::get<rpc::SubscriptionNotification>(*note).result.json != "18446744073709551616" ||
        !router.pending() || router.pending()->value != 1) {
        return 53;
    }
    const auto reply = router.route(R"({"jsonrpc":"2.0","id":"1","result":"0x14a34"})");
    if (!reply || !std::holds_alternative<rpc::Response>(*reply) || router.pending() ||
        !router.active() || router.subscriptionCount() != 1) {
        return 54;
    }
    const auto next = router.begin("eth_chainId");
    if (!next || next->id.value != 2) {
        return 55;
    }
    const auto remote =
        router.route(R"({"jsonrpc":"2.0","id":"2","error":{"code":-32601,"message":"Missing"}})");
    if (!remote || !std::holds_alternative<rpc::Response>(*remote) ||
        !std::holds_alternative<rpc::RemoteError>(std::get<rpc::Response>(*remote).reply) ||
        router.pending()) {
        return 56;
    }
    if (!router.removeSubscription("0x00A") || router.subscriptionCount() != 0 ||
        !routingFailed(
            router.route(
                R"({"jsonrpc":"2.0","method":"eth_subscription","params":{"subscription":"0x00A","result":null}})"),
            RoutingError::UnknownSubscription) ||
        router.active() || !routingFailed(router.begin("eth_chainId"), RoutingError::Closed)) {
        return 57;
    }

    SessionRouter capacity{};
    for (std::size_t i{}; i < rpc::maximumSubscriptions; ++i) {
        if (!capacity.registerSubscription("sub" + std::to_string(i))) {
            return 58;
        }
    }
    const auto duplicate = capacity.registerSubscription("sub0");
    const auto overflow = capacity.registerSubscription("new");
    const auto invalid = capacity.registerSubscription("a b");
    const auto longId =
        capacity.registerSubscription(std::string(rpc::maximumSubscriptionIdSize + 1, 'a'));
    if (duplicate || duplicate.error() != RoutingError::DuplicateSubscription || overflow ||
        overflow.error() != RoutingError::SubscriptionLimit || invalid ||
        invalid.error() != RoutingError::InvalidSubscription || longId ||
        longId.error() != RoutingError::InvalidSubscription ||
        !capacity.removeSubscription("sub0") || !capacity.registerSubscription("new")) {
        return 59;
    }
    capacity.invalidate();
    if (capacity.active() || capacity.pending() || capacity.subscriptionCount() != 0) {
        return 60;
    }

    SessionRouter exhausted{std::numeric_limits<std::uint64_t>::max()};
    const auto last = exhausted.begin("eth_chainId");
    if (!last || last->id != id ||
        !exhausted.route(R"({"jsonrpc":"2.0","id":"18446744073709551615","result":null})") ||
        !routingFailed(exhausted.begin("eth_chainId"), RoutingError::Exhausted)) {
        return 61;
    }
    SessionRouter wrong{};
    if (!wrong.begin("eth_chainId") || !wrong.registerSubscription("sub") ||
        !routingFailed(
            wrong.route(R"({"jsonrpc":"2.0","id":"2","result":null})"),
            RoutingError::UnexpectedResponse) ||
        wrong.active() || wrong.pending() || wrong.subscriptionCount() != 0) {
        return 62;
    }
    SessionRouter unsolicited{};
    if (!routingFailed(
            unsolicited.route(R"({"jsonrpc":"2.0","id":"1","result":null})"),
            RoutingError::UnexpectedResponse) ||
        unsolicited.active()) {
        return 63;
    }
    SessionRouter malformed{};
    const auto bad = malformed.route("[]");
    if (bad || !std::holds_alternative<Error>(bad.error()) ||
        std::get<Error>(bad.error()) != Error::InvalidEnvelope || malformed.active()) {
        return 64;
    }
    return 0;
}

int queueTest()
{
    using rpc::NotificationQueue;
    using rpc::QueueError;
    using rpc::SubscriptionNotification;
    const auto rejected = [](const auto& result, QueueError error) {
        return !result && result.error() == error;
    };
    NotificationQueue queue;
    if (!queue.active() || queue.failure() || queue.size() != 0 || queue.queuedBytes() != 0 ||
        queue.pop()) {
        return 80;
    }
    rpc::SessionRouter router;
    if (!router.registerSubscription("sub") || !router.begin("eth_chainId")) {
        return 81;
    }
    auto note = router.route(
        R"({"jsonrpc":"2.0","method":"eth_subscription","params":{"subscription":"sub","result":18446744073709551616}})");
    if (!note || !std::holds_alternative<SubscriptionNotification>(*note) ||
        !queue.push(std::get<SubscriptionNotification>(*note)) ||
        !queue.push(std::get<SubscriptionNotification>(*note))) {
        return 82;
    }
    std::get<SubscriptionNotification>(*note).result.json.clear();
    const auto second = router.route(
        R"({"jsonrpc":"2.0","method":"eth_subscription","params":{"subscription":"sub","result":null}})");
    if (!second || !queue.push(std::get<SubscriptionNotification>(*second)) ||
        !router.route(R"({"jsonrpc":"2.0","id":"1","result":"0x14a34"})") || router.pending() ||
        queue.size() != 3 || queue.queuedBytes() != 53) {
        return 83;
    }
    for (const auto expected : {"18446744073709551616", "18446744073709551616", "null"}) {
        const auto item = queue.pop();
        if (!item || item->subscription != "sub" || item->result.json != expected) {
            return 84;
        }
    }
    if (queue.size() != 0 || queue.queuedBytes() != 0 || queue.pop()) {
        return 85;
    }
    for (std::size_t i{}; i < rpc::maximumQueuedNotifications; ++i) {
        if (!queue.push(SubscriptionNotification{"sub", rpc::Success{std::to_string(i)}})) {
            return 86;
        }
    }
    const auto bytes = queue.queuedBytes();
    if (!rejected(queue.push({"sub", rpc::Success{"null"}}), QueueError::CountLimit) ||
        queue.active() || queue.failure() != QueueError::CountLimit ||
        queue.queuedBytes() != bytes || queue.size() != rpc::maximumQueuedNotifications) {
        return 87;
    }
    queue.close();
    for (std::size_t i{}; i < rpc::maximumQueuedNotifications; ++i) {
        const auto item = queue.pop();
        if (!item || item->result.json != std::to_string(i)) {
            return 88;
        }
    }
    if (queue.pop() || queue.queuedBytes() != 0 ||
        !rejected(queue.push({"sub", rpc::Success{"null"}}), QueueError::Closed) ||
        queue.failure() != QueueError::CountLimit) {
        return 89;
    }
    NotificationQueue capacity;
    const auto large = SubscriptionNotification{
        "a",
        rpc::Success{"\"" + std::string(rpc::maximumQueuedNotificationBytes / 4 - 3, 'x') + "\""}};
    for (int i{}; i < 4; ++i) {
        if (!capacity.push(large)) {
            return 90;
        }
    }
    if (capacity.queuedBytes() != rpc::maximumQueuedNotificationBytes ||
        !rejected(capacity.push({"a", rpc::Success{"0"}}), QueueError::ByteLimit) ||
        capacity.size() != 4 || capacity.failure() != QueueError::ByteLimit) {
        return 91;
    }
    for (int i{}; i < 4; ++i) {
        const auto item = capacity.pop();
        if (!item || item->result.json != large.result.json) {
            return 92;
        }
    }
    if (capacity.queuedBytes() != 0 || capacity.active()) {
        return 93;
    }
    NotificationQueue malformed;
    if (!rejected(
            malformed.push({"bad id", rpc::Success{"null"}}), QueueError::InvalidNotification) ||
        malformed.active() || malformed.size() != 0) {
        return 94;
    }
    NotificationQueue empty;
    if (!rejected(empty.push({"a", rpc::Success{""}}), QueueError::InvalidNotification)) {
        return 95;
    }
    NotificationQueue closed;
    if (!closed.push({"a", rpc::Success{"0"}})) {
        return 96;
    }
    closed.close();
    if (!rejected(closed.push({"a", rpc::Success{"0"}}), QueueError::Closed) || closed.failure() ||
        !closed.pop() || closed.pop() || closed.queuedBytes() != 0) {
        return 97;
    }
    return 0;
}

int subscriptionTest()
{
    using rpc::SubscriptionError;
    using rpc::SubscriptionPhase;
    using rpc::SubscriptionSession;

    constexpr std::string_view notification{
        R"({"jsonrpc":"2.0","method":"eth_subscription","params":{"subscription":"a\"b\\c","result":{"n":1}}})"};
    constexpr std::string_view second{
        R"({"jsonrpc":"2.0","method":"eth_subscription","params":{"subscription":"a\"b\\c","result":{"n":2}}})"};
    constexpr std::string_view subscribed{R"({"jsonrpc":"2.0","id":"1","result":"a\"b\\c"})"};
    constexpr std::string_view unsubscribed{R"({"jsonrpc":"2.0","id":"2","result":true})"};

    SubscriptionSession session;
    const auto request = session.subscribe(R"(["logs"])");
    const auto expected = rpc::encodeRequest({1}, "eth_subscribe", R"(["logs"])");
    if (!request || !expected || request->wire != *expected ||
        session.phase() != SubscriptionPhase::SubscribePending || session.subscribe("[]") ||
        session.unsubscribe() || !session.receive(subscribed) ||
        session.phase() != SubscriptionPhase::Active || !session.receive(notification)) {
        return 101;
    }
    const auto stop = session.unsubscribe();
    const auto expectedStop = rpc::encodeRequest({2}, "eth_unsubscribe", R"(["a\"b\\c"])");
    if (!stop || !expectedStop || stop->wire != *expectedStop ||
        session.phase() != SubscriptionPhase::UnsubscribePending || !session.receive(second) ||
        !session.receive(unsubscribed) || session.phase() != SubscriptionPhase::Closed ||
        session.queued() != 2 || session.receive(notification) || session.unsubscribe()) {
        return 102;
    }
    const auto firstItem = session.pop();
    const auto secondItem = session.pop();
    if (!firstItem || !secondItem || firstItem->subscription != "a\"b\\c" ||
        firstItem->result.json != R"({"n":1})" || secondItem->result.json != R"({"n":2})" ||
        session.pop()) {
        return 103;
    }
    session.abandon();
    if (session.phase() != SubscriptionPhase::Closed) {
        return 104;
    }

    const auto start = [&](SubscriptionSession& candidate) {
        return candidate.subscribe(R"(["logs"])") && candidate.receive(subscribed);
    };
    SubscriptionSession early;
    if (!early.subscribe(R"(["logs"])") || early.receive(notification) ||
        early.phase() != SubscriptionPhase::Failed || early.queued() != 0) {
        return 105;
    }
    for (const std::string_view invalid :
         {R"({"jsonrpc":"2.0","id":"1","result":false})",
          R"({"jsonrpc":"2.0","id":"1","result":""})",
          R"({"jsonrpc":"2.0","id":"1","result":"bad id"})",
          R"({"jsonrpc":"2.0","id":"2","result":"ok"})"}) {
        SubscriptionSession candidate;
        if (!candidate.subscribe(R"(["logs"])") || candidate.receive(invalid) ||
            candidate.phase() != SubscriptionPhase::Failed) {
            return 106;
        }
    }
    SubscriptionSession reject;
    if (!start(reject) || !reject.receive(notification) || !reject.unsubscribe()) {
        return 107;
    }
    const auto rejected = reject.receive(R"({"jsonrpc":"2.0","id":"2","result":false})");
    if (rejected || std::get_if<SubscriptionError>(&rejected.error()) == nullptr ||
        std::get<SubscriptionError>(rejected.error()) != SubscriptionError::UnsubscribeRejected ||
        reject.phase() != SubscriptionPhase::Failed || reject.queued() != 1 || !reject.pop()) {
        return 108;
    }
    SubscriptionSession overflow;
    if (!start(overflow)) {
        return 109;
    }
    for (std::size_t index{}; index < rpc::maximumQueuedNotifications; ++index) {
        if (!overflow.receive(notification)) {
            return 110;
        }
    }
    const auto full = overflow.receive(second);
    if (full || std::get_if<rpc::QueueError>(&full.error()) == nullptr ||
        std::get<rpc::QueueError>(full.error()) != rpc::QueueError::CountLimit ||
        overflow.phase() != SubscriptionPhase::Failed ||
        overflow.queued() != rpc::maximumQueuedNotifications) {
        return 111;
    }
    SubscriptionSession abandoned;
    if (!start(abandoned) || !abandoned.receive(notification) || !abandoned.unsubscribe()) {
        return 112;
    }
    abandoned.abandon();
    if (abandoned.phase() != SubscriptionPhase::Failed || abandoned.receive(unsubscribed) ||
        !abandoned.pop() || abandoned.subscribe("[]")) {
        return 113;
    }
    SubscriptionSession remote;
    if (!remote.subscribe(R"(["logs"])")) {
        return 114;
    }
    const auto error = remote.receive(
        R"({"jsonrpc":"2.0","id":"1","error":{"code":-32601,"message":"unsupported"}})");
    if (error || std::get_if<rpc::RemoteError>(&error.error()) == nullptr ||
        std::get<rpc::RemoteError>(error.error()).code != -32601 ||
        remote.phase() != SubscriptionPhase::Failed) {
        return 115;
    }
    SubscriptionSession wrongParams;
    if (wrongParams.subscribe("{}") || wrongParams.phase() != SubscriptionPhase::Failed) {
        return 116;
    }
    return 0;
}

}

int main(int argc, char** argv)
{
    if (argc != 2) {
        return 1;
    }
    const std::string_view test{argv[1]};
    if (test == "request") {
        return requestTest();
    }
    if (test == "response") {
        return responseTest();
    }
    if (test == "projection") {
        return projectionTest();
    }
    if (test == "rows") {
        return rowProjectionTest();
    }
    if (test == "malformed") {
        return malformedTest();
    }
    if (test == "limits") {
        return limitsTest();
    }
    if (test == "inbound") {
        return inboundTest();
    }
    if (test == "router") {
        return routerTest();
    }
    if (test == "queue") {
        return queueTest();
    }
    if (test == "subscription") {
        return subscriptionTest();
    }
    return 1;
}
