#pragma once

#include <cstdio>
#include <expected>
#include <optional>
#include <print>
#include <string>
#include <string_view>
#include <utility>

// Included after importing onchain.transport; test-only caller-polled IPC.
namespace onchain::test::local_evm {

namespace transport = onchain::transport;
using transport::Clock;

// The test-only stdio bridge is bounded and caller-polled. submit never waits for I/O.
// The supervising Python test enforces process and RPC deadlines.
inline auto exchange(std::string_view request) -> std::optional<std::string>
{
    std::println("{}", request);
    if (std::fflush(stdout) != 0) {
        return std::nullopt;
    }
    std::string reply;
    while (reply.size() < transport::maximumPayloadSize) {
        const auto character = std::fgetc(stdin);
        if (character == EOF) {
            return std::nullopt;
        }
        if (character == '\n') {
            return reply;
        }
        reply.push_back(static_cast<char>(character));
    }
    return std::nullopt;
}

class Bridge final : public transport::Transport {
public:
    auto submit(transport::Request request, transport::Completion completion)
        -> std::expected<void, transport::Error> override
    {
        if (m_pending || !completion) {
            return std::unexpected{transport::Error::Unavailable};
        }
        const auto checked = request.check(Clock::now());
        if (!checked) {
            return std::unexpected{checked.error()};
        }
        m_pending.emplace(Pending{std::move(request), std::move(completion)});
        return {};
    }

    void poll()
    {
        if (!m_pending) {
            return;
        }
        auto pending = std::move(*m_pending);
        m_pending.reset();
        const auto checked = pending.request.check(Clock::now());
        if (!checked) {
            pending.completion(std::unexpected{
                transport::Failure{checked.error(), transport::Delivery::NotSent}});
            return;
        }
        const auto reply = exchange(pending.request.payload());
        if (!reply || *reply == "DISCONNECTED") {
            pending.completion(std::unexpected{
                transport::Failure{transport::Error::IoFailure, transport::Delivery::Unknown}});
            return;
        }
        pending.completion(transport::acceptReply(pending.request, *reply, Clock::now()));
    }

private:
    struct Pending final {
        transport::Request request;
        transport::Completion completion;
    };

    std::optional<Pending> m_pending{};
};

}
