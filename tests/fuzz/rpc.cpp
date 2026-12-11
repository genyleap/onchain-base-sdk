#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <variant>

import onchain.rpc.codec;

namespace {

namespace rpc = onchain::rpc::codec;

constexpr rpc::RequestId id{42};

void require(bool condition)
{
    if (!condition) {
        std::abort();
    }
}

std::string response(std::string_view value)
{
    return std::string{R"({"jsonrpc":"2.0","id":"42","result":)"} + std::string{value} + "}";
}

void checkNormalized(std::string_view json)
{
    const auto reply = rpc::decodeResponse(id, response(json));
    require(reply && std::holds_alternative<rpc::Success>(*reply));
    require(std::get<rpc::Success>(*reply).json == json);
}

}

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size)
{
    if (size > 4096) {
        return 0;
    }
    const std::string_view input =
        size == 0 ? std::string_view{}
                  : std::string_view{reinterpret_cast<const char*>(data), size};
    if (const auto reply = rpc::decodeResponse(id, input)) {
        if (const auto* success = std::get_if<rpc::Success>(&*reply)) {
            checkNormalized(success->json);
        }
    }
    if (const auto inbound = rpc::decodeInbound(input)) {
        if (const auto* correlated = std::get_if<rpc::Response>(&*inbound)) {
            const auto reply = rpc::decodeResponse(correlated->id, input);
            require(reply && reply->index() == correlated->reply.index());
            if (const auto* success = std::get_if<rpc::Success>(&correlated->reply)) {
                require(std::get<rpc::Success>(*reply).json == success->json);
                checkNormalized(success->json);
            } else {
                const auto& actual = std::get<rpc::RemoteError>(*reply);
                const auto& expected = std::get<rpc::RemoteError>(correlated->reply);
                require(
                    actual.code == expected.code && actual.message == expected.message &&
                    actual.data == expected.data);
            }
        } else {
            const auto& notification = std::get<rpc::SubscriptionNotification>(*inbound);
            require(
                !notification.subscription.empty() &&
                notification.subscription.size() <= rpc::maximumSubscriptionIdSize);
            require(!rpc::decodeResponse(id, input));
            checkNormalized(notification.result.json);
        }
    }
    if (const auto encoded = rpc::encodeRequest(id, "eth_chainId", input)) {
        require(encoded->size() <= rpc::maximumMessageSize);
        const auto reply = rpc::decodeResponse(id, response(input));
        require(reply && std::holds_alternative<rpc::Success>(*reply));
        checkNormalized(std::get<rpc::Success>(*reply).json);
    }
    return 0;
}
