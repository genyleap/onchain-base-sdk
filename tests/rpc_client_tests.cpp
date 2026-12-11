#include <chrono>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <functional>
#include <limits>
#include <memory>
#include <optional>
#include <stop_token>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

import onchain.rpc.codec;
import onchain.rpc.client;
import onchain.transport;

namespace {

namespace rpc = onchain::rpc::client;

namespace codec = onchain::rpc::codec;

namespace transport = onchain::transport;

using transport::Delivery;

static_assert(!std::is_copy_constructible_v<rpc::Client>);
static_assert(!std::is_move_constructible_v<rpc::Client>);

struct Pending final {
    transport::Request request;
    transport::Completion completion;
};

/** @brief Manually driven deterministic fixture; no actual network or scheduling. */
class ScriptedTransport final : public transport::Transport {
public:
    std::size_t attempts{};
    bool reject{};
    std::optional<transport::Result> inlineReply{};
    std::vector<Pending> pending{};

    [[nodiscard]] auto submit(transport::Request request, transport::Completion completion)
        -> std::expected<void, transport::Error> override
    {
        ++attempts;
        if (!completion) {
            return std::unexpected{transport::Error::InvalidCompletion};
        }
        if (const auto valid = request.check(transport::Clock::now()); !valid) {
            return std::unexpected{valid.error()};
        }
        if (reject) {
            return std::unexpected{transport::Error::Unavailable};
        }
        if (inlineReply) {
            auto reply = std::move(*inlineReply);
            inlineReply.reset();
            completion(std::move(reply));
        } else {
            pending.push_back(Pending{std::move(request), std::move(completion)});
        }
        return {};
    }

    [[nodiscard]] bool finish(std::size_t index, transport::Result result)
    {
        if (index >= pending.size()) {
            return false;
        }
        auto completion = std::move(pending[index].completion);
        pending.erase(pending.begin() + static_cast<std::ptrdiff_t>(index));
        completion(std::move(result));
        return true;
    }
};

struct Observation final {
    std::size_t calls{};
    std::optional<rpc::Result> result{};

    [[nodiscard]] rpc::Completion capture()
    {
        return [this, owner = std::make_unique<int>(42)](rpc::Result reply) noexcept {
            if (*owner == 42) {
                ++calls;
                result.emplace(std::move(reply));
            }
        };
    }
};

[[nodiscard]] transport::Options options()
{
    return {.deadline = transport::Clock::now() + std::chrono::seconds{30}};
}

[[nodiscard]] std::string response(codec::RequestId id, std::string_view result)
{
    return std::string{R"({"jsonrpc":"2.0","id":")"} + std::to_string(id.value) + R"(","result":)" +
           std::string{result} + "}";
}

template <typename T, typename E>
bool failure(const std::expected<T, rpc::Failure>& value, E code, Delivery delivery)
{
    return !value && value.error().delivery == delivery &&
           std::holds_alternative<E>(value.error().cause) &&
           std::get<E>(value.error().cause) == code;
}

bool success(const Observation& observation, std::string_view expected)
{
    return observation.calls == 1 && observation.result && *observation.result &&
           std::holds_alternative<codec::Success>(**observation.result) &&
           std::get<codec::Success>(**observation.result).json == expected;
}

int deferredTest()
{
    ScriptedTransport backend{};
    rpc::Client client{backend};
    Observation first{}, second{};
    std::string params{R"(["0x1234"])"};
    const auto a = client.submit("eth_chainId", "[]", options(), first.capture());
    const auto b = client.submit("eth_getBalance", params, options(), second.capture());
    params.clear();
    if (!a || !b || a->value != 1 || b->value != 2 || backend.attempts != 2 ||
        backend.pending.size() != 2 || first.calls != 0 || second.calls != 0 ||
        backend.pending[0].request.payload() !=
            R"({"jsonrpc":"2.0","id":"1","method":"eth_chainId","params":[]})" ||
        backend.pending[1].request.payload() !=
            R"({"jsonrpc":"2.0","id":"2","method":"eth_getBalance","params":["0x1234"]})") {
        return 1;
    }
    if (!backend.finish(1, response(*b, R"("0x100")")) || !success(second, R"("0x100")") ||
        first.calls != 0 || !backend.finish(0, response(*a, R"("0x14a34")")) ||
        !success(first, R"("0x14a34")") || backend.finish(0, "unused") || backend.attempts != 2) {
        return 2;
    }
    return 0;
}

int failuresTest()
{
    ScriptedTransport backend{};
    rpc::Client client{backend};
    Observation observation{};
    backend.reject = true;
    const auto rejected = client.submit("eth_chainId", "[]", options(), observation.capture());
    if (!failure(rejected, transport::Error::Unavailable, Delivery::NotSent) ||
        observation.calls != 0 || backend.attempts != 1) {
        return 10;
    }
    backend.reject = false;
    const auto invalid = client.submit("rpc.invalid", "[]", options(), observation.capture());
    if (!failure(invalid, codec::Error::InvalidMethod, Delivery::NotSent) ||
        observation.calls != 0 || backend.attempts != 1) {
        return 11;
    }
    const auto accepted = client.submit("eth_chainId", "[]", options(), observation.capture());
    if (!accepted || accepted->value != 3 ||
        !backend.finish(
            0,
            std::unexpected{transport::Failure{transport::Error::IoFailure, Delivery::Unknown}}) ||
        observation.calls != 1 || !observation.result ||
        !failure(*observation.result, transport::Error::IoFailure, Delivery::Unknown) ||
        backend.attempts != 2) {
        return 12;
    }

    Observation wrong{};
    const auto next = client.submit("eth_chainId", "[]", options(), wrong.capture());
    if (!next || !backend.finish(0, response(*accepted, "null")) || wrong.calls != 1 ||
        !wrong.result ||
        !failure(*wrong.result, codec::Error::CorrelationMismatch, Delivery::ReplyReceived) ||
        backend.attempts != 3) {
        return 13;
    }

    Observation remote{};
    const auto last = client.submit("eth_chainId", "[]", options(), remote.capture());
    if (!last || last->value != 5 ||
        !backend.finish(
            0,
            std::string{
                R"({"jsonrpc":"2.0","id":"5","error":{"code":-32601,"message":"Missing"}})"}) ||
        remote.calls != 1 || !remote.result || !*remote.result ||
        !std::holds_alternative<codec::RemoteError>(**remote.result) ||
        std::get<codec::RemoteError>(**remote.result).code != -32601 || backend.attempts != 4) {
        return 14;
    }
    return 0;
}

int controlsTest()
{
    ScriptedTransport backend{};
    rpc::Client client{backend};
    Observation observation{};
    std::stop_source stop{};
    auto cancelled = options();
    cancelled.cancellation = stop.get_token();
    if (!stop.request_stop() ||
        !failure(
            client.submit("eth_chainId", "[]", cancelled, observation.capture()),
            transport::Error::Cancelled,
            Delivery::NotSent) ||
        !failure(
            client.submit("eth_chainId", "[]", options(), {}),
            rpc::LocalError::InvalidCompletion,
            Delivery::NotSent) ||
        !failure(
            client.submit(
                "eth_chainId", "[]", {.deadline = transport::Clock::now()}, observation.capture()),
            transport::Error::DeadlineExceeded,
            Delivery::NotSent) ||
        !failure(
            client.submit(
                "eth_chainId",
                "[]",
                {.deadline = options().deadline, .replyLimit = 0},
                observation.capture()),
            transport::Error::InvalidLimit,
            Delivery::NotSent) ||
        backend.attempts != 0 || observation.calls != 0) {
        return 20;
    }

    std::stop_source deferredStop{};
    auto deferred = options();
    deferred.cancellation = deferredStop.get_token();
    const auto id = client.submit("eth_chainId", "[]", deferred, observation.capture());
    if (!id || id->value != 1 || !deferredStop.request_stop() ||
        !backend.finish(0, response(*id, "null")) || observation.calls != 1 ||
        !observation.result ||
        !failure(*observation.result, transport::Error::Cancelled, Delivery::ReplyReceived)) {
        return 21;
    }

    Observation oversized{};
    auto bounded = options();
    bounded.replyLimit = 1;
    const auto second = client.submit("eth_chainId", "[]", bounded, oversized.capture());
    if (!second || !backend.finish(0, response(*second, "null")) || oversized.calls != 1 ||
        !oversized.result ||
        !failure(*oversized.result, transport::Error::SizeLimit, Delivery::ReplyReceived)) {
        return 22;
    }

    Observation uncertain{};
    std::stop_source uncertainStop{};
    auto control = options();
    control.cancellation = uncertainStop.get_token();
    const auto third = client.submit("eth_chainId", "[]", control, uncertain.capture());
    if (!third || !uncertainStop.request_stop() ||
        !backend.finish(
            0,
            std::unexpected{
                transport::Failure{transport::Error::DeadlineExceeded, Delivery::Unknown}}) ||
        uncertain.calls != 1 || !uncertain.result ||
        !failure(*uncertain.result, transport::Error::DeadlineExceeded, Delivery::Unknown)) {
        return 23;
    }
    return 0;
}

int lifecycleTest()
{
    ScriptedTransport backend{};
    Observation deferred{};
    {
        rpc::Client client{backend, {std::numeric_limits<std::uint64_t>::max()}};
        const auto id = client.submit("eth_chainId", "[]", options(), deferred.capture());
        if (!id || id->value != std::numeric_limits<std::uint64_t>::max() ||
            !failure(
                client.submit("eth_chainId", "[]", options(), deferred.capture()),
                rpc::LocalError::IdExhausted,
                Delivery::NotSent) ||
            backend.attempts != 1) {
            return 30;
        }
    }
    if (!backend.finish(0, response({std::numeric_limits<std::uint64_t>::max()}, "null")) ||
        !success(deferred, "null")) {
        return 31;
    }

    rpc::Client client{backend};
    Observation immediate{};
    backend.inlineReply.emplace(response({1}, "true"));
    const auto id = client.submit("eth_chainId", "[]", options(), immediate.capture());
    if (!id || id->value != 1 || !success(immediate, "true") || !backend.pending.empty()) {
        return 32;
    }
    Observation next{};
    const auto second = client.submit("eth_chainId", "[]", options(), next.capture());
    if (!second || second->value != 2 || !backend.finish(0, response(*second, "null")) ||
        !success(next, "null")) {
        return 33;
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
    if (test == "deferred") {
        return deferredTest();
    }
    if (test == "failures") {
        return failuresTest();
    }
    if (test == "controls") {
        return controlsTest();
    }
    if (test == "lifecycle") {
        return lifecycleTest();
    }
    return 1;
}
