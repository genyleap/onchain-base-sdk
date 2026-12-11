#include <cstdint>
#include <cstdio>
#include <expected>
#include <limits>
#include <string>
#include <string_view>
#include <variant>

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
    if (test == "malformed") {
        return malformedTest();
    }
    if (test == "limits") {
        return limitsTest();
    }
    return 1;
}
