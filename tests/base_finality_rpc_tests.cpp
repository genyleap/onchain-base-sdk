#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <stop_token>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

import onchain.core;
import onchain.evm.events;
import onchain.base.finality;
import onchain.base.finality.rpc;
import onchain.rpc.client;
import onchain.rpc.codec;
import onchain.transport;

namespace {

namespace finality = onchain::base::finality;
namespace rpc = finality::rpc;
namespace client = onchain::rpc::client;
namespace codec = onchain::rpc::codec;
namespace transport = onchain::transport;
using onchain::core::Hash256;
using onchain::core::UInt256;

auto hash(std::uint8_t last) -> Hash256
{
    Hash256::Bytes bytes{};
    bytes.back() = last;
    return Hash256{bytes};
}

auto candidate(std::uint64_t number, std::uint8_t last) -> finality::BlockPosition
{
    return {UInt256::fromQuantity("0x14a34").value(), number, hash(last)};
}

class ScriptedTransport final : public transport::Transport {
public:
    auto submit(transport::Request request,
        transport::Completion completion) -> std::expected<void, transport::Error> override
    {
        if (pending || !completion) {
            return std::unexpected{transport::Error::Unavailable};
        }
        if (const auto valid = request.check(transport::Clock::now()); !valid) {
            return std::unexpected{valid.error()};
        }
        requests.emplace_back(request.payload());
        pending.emplace(std::move(completion));
        return {};
    }

    bool finish(transport::Result result)
    {
        if (!pending) {
            return false;
        }
        auto completion = std::move(*pending);
        pending.reset();
        completion(std::move(result));
        return true;
    }

    std::vector<std::string> requests;
    std::optional<transport::Completion> pending;
};

std::string response(std::uint64_t id, std::string_view value)
{
    return R"({"jsonrpc":"2.0","id":")" + std::to_string(id) + R"(","result":)" + std::string{value} + "}";
}

auto controls(std::stop_token cancellation = {}) -> transport::Options
{
    return {.deadline = transport::Clock::now() + std::chrono::seconds{30}, .cancellation = cancellation};
}

std::string header(std::string_view number, std::uint8_t last, std::uint8_t parent)
{
    return R"({"number":")" + std::string{number} + R"(","hash":")" + hash(last).toHex() +
           R"(","parentHash":")" + hash(parent).toHex() + R"("})";
}

using Result = std::expected<std::optional<rpc::Observation>, rpc::Failure>;

bool pending(const Result& result)
{
    return result && !*result;
}

template <class E>
bool fails(const Result& result, E expected)
{
    if (result) {
        return false;
    }
    const auto* error = std::get_if<E>(&result.error());
    return error && *error == expected;
}

int reads()
{
    const auto finalized = header("0xa", 10, 9);
    const auto safe = header("0x14", 20, 19);
    const auto latest = header("0x1e", 30, 29);
    for (const auto& target :
        {candidate(5, 5), candidate(15, 99), candidate(20, 20), candidate(30, 30), candidate(31, 31)}) {
        ScriptedTransport io;
        client::Client endpoint{io};
        rpc::ReadSession session{endpoint, target, controls()};
        const bool historical = target.number < 20;
        std::vector<std::string> replies{R"("0x14a34")", finalized, safe, latest};
        std::vector<std::string> params{
            "[]", R"(["finalized",false])", R"(["safe",false])", R"(["latest",false])"};
        const auto atHeight = target.number == 5 ? header("0x5", 5, 4) : header("0xf", 15, 14);
        const std::string atParams = target.number == 5 ? R"(["0x5",false])" : R"(["0xf",false])";
        if (historical) {
            replies.push_back(atHeight);
            params.push_back(atParams);
        }
        replies.insert(replies.end(), {finalized, safe, latest});
        params.insert(params.end(), {R"(["0xa",false])", R"(["0x14",false])", R"(["0x1e",false])"});
        if (historical) {
            replies.push_back(atHeight);
            params.push_back(atParams);
        }
        auto result = session.advance();
        for (std::size_t i{}; i < replies.size(); ++i) {
            if (!pending(result) || !pending(session.advance()) || io.requests.size() != i + 1 ||
                !io.finish(response(i + 1, replies[i]))) {
                return 1;
            }
            const auto request =
                codec::encodeRequest({i + 1}, i == 0 ? "eth_chainId" : "eth_getBlockByNumber", params[i]);
            if (!request || io.requests.back() != *request) {
                return 2;
            }
            result = session.advance();
        }
        const auto expected = target.number == 5    ? finality::Status::Finalized
                              : target.number == 15 ? finality::Status::Noncanonical
                              : target.number == 20 ? finality::Status::Safe
                              : target.number == 30 ? finality::Status::Unsafe
                                                    : finality::Status::Unknown;
        if (!result || !*result || (**result).status != expected || (**result).candidate != target ||
            (**result).heads.finalized != candidate(10, 10) || (**result).heads.safe != candidate(20, 20) ||
            (**result).heads.unsafe != candidate(30, 30) ||
            (**result).canonicalAtHeight.has_value() != historical ||
            session.phase() != rpc::Phase::Complete || session.advance()) {
            return 3;
        }
    }
    return 0;
}

int failures()
{
    for (int mode{}; mode < 7; ++mode) {
        ScriptedTransport io;
        client::Client endpoint{io};
        rpc::ReadSession session{endpoint, candidate(15, 15), controls()};
        std::vector<std::string> replies{R"("0x14a34")", header("0xa", 10, 9), header("0x14", 20, 19),
            header("0x1e", 30, 29), header("0xf", 15, 14), header("0xa", 10, 9), header("0x14", 20, 19),
            header("0x1e", 30, 29), header("0xf", 15, 14)};
        if (mode == 0) {
            replies[0] = R"("0x1")";
        } else if (mode == 1) {
            replies[1] = "null";
        } else if (mode == 2) {
            replies[2] = header("0x9", 9, 8);
        } else if (mode == 3) {
            replies[2] = header("0xb", 11, 99);
        } else if (mode == 4) {
            replies[4] = header("0x10", 16, 15);
        } else if (mode == 5) {
            replies[6] = header("0x14", 99, 19);
        } else {
            replies[8] = header("0xf", 99, 14);
        }
        auto result = session.advance();
        for (std::size_t i{}; i < replies.size() && pending(result); ++i) {
            if (!io.finish(response(i + 1, replies[i]))) {
                return 4;
            }
            result = session.advance();
        }
        const bool correct = mode == 0   ? fails(result, rpc::Error::ChainMismatch)
                             : mode == 1 ? (!result && result.error().index() == 2)
                             : mode == 2 ? fails(result, finality::Error::InconsistentHeads)
                             : mode == 3 ? fails(result, rpc::Error::InconsistentAncestry)
                             : mode == 4 ? fails(result, finality::Error::InconsistentCanonical)
                             : mode == 5 ? fails(result, rpc::Error::ChangedHead)
                                         : fails(result, rpc::Error::ChangedCandidate);
        const std::array<std::size_t, 7> counts{1, 2, 4, 4, 5, 7, 9};
        if (!correct || io.requests.size() != counts[static_cast<std::size_t>(mode)] ||
            session.phase() != rpc::Phase::Failed || session.advance()) {
            return 5;
        }
    }
    return 0;
}

int lifecycle()
{
    ScriptedTransport io;
    client::Client endpoint{io};
    std::stop_source stop;
    rpc::ReadSession cancelled{endpoint, candidate(15, 15), controls(stop.get_token())};
    if (!pending(cancelled.advance()) || !io.finish(response(1, R"("0x14a34")"))) {
        return 6;
    }
    stop.request_stop();
    const auto result = cancelled.advance();
    if (result || !std::get_if<client::Failure>(&result.error()) || io.requests.size() != 1 ||
        cancelled.phase() != rpc::Phase::Failed) {
        return 7;
    }
    {
        rpc::ReadSession abandoned{endpoint, candidate(15, 15), controls()};
        if (!pending(abandoned.advance())) {
            return 8;
        }
    }
    if (!io.finish(response(2, R"("0x14a34")"))) {
        return 9;
    }
    rpc::ReadSession invalid{endpoint, candidate(15, 0), controls()};
    return fails(invalid.advance(), finality::Error::InvalidIdentity) && io.requests.size() == 2 ? 0 : 10;
}

}

int main(int argc, char** argv)
{
    if (argc != 2) {
        return 100;
    }
    const std::string_view test{argv[1]};
    if (test == "reads") {
        return reads();
    }
    if (test == "failures") {
        return failures();
    }
    if (test == "lifecycle") {
        return lifecycle();
    }
    return 101;
}
