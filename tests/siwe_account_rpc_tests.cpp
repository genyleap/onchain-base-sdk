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
import onchain.identity.siwe.account;
import onchain.identity.siwe.account.rpc;
import onchain.base.finality;
import onchain.rpc.client;
import onchain.rpc.codec;
import onchain.transport;

namespace {

namespace core = onchain::core;

namespace account = onchain::identity::siwe::account;

namespace rpc = account::rpc;

namespace finality = onchain::base::finality;

namespace client = onchain::rpc::client;

namespace codec = onchain::rpc::codec;

namespace transport = onchain::transport;

namespace time = std::chrono;

auto hash(std::uint8_t last) -> core::Hash256
{
    core::Hash256::Bytes bytes{};
    bytes.back() = last;
    return core::Hash256{bytes};
}

auto chain() -> core::UInt256
{
    return core::UInt256::fromQuantity("0x14a34").value();
}

auto address() -> core::Address
{
    return core::Address::fromHex("0x0000000000000000000000000000000000000044").value();
}

class ScriptedTransport final : public transport::Transport {
public:
    auto submit(transport::Request request, transport::Completion completion)
        -> std::expected<void, transport::Error> override
    {
        if (pending || !completion) {
            return std::unexpected{transport::Error::Unavailable};
        }
        if (const auto checked = request.check(transport::Clock::now()); !checked) {
            return std::unexpected{checked.error()};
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

auto response(std::uint64_t id, std::string_view value) -> std::string
{
    return R"({"jsonrpc":"2.0","id":")" + std::to_string(id) + R"(","result":)" +
           std::string{value} + "}";
}

auto header(
    std::string_view number,
    std::uint8_t last,
    std::uint8_t parent,
    std::string_view timestamp = "0x65dfc000") -> std::string
{
    return R"({"number":")" + std::string{number} + R"(","hash":")" + hash(last).toHex() +
           R"(","parentHash":")" + hash(parent).toHex() + R"(","timestamp":")" +
           std::string{timestamp} + R"("})";
}

auto controls(std::stop_token cancellation = {}) -> transport::Options
{
    return {.deadline = transport::Clock::now() + time::seconds{30}, .cancellation = cancellation};
}

using Result = std::expected<std::optional<rpc::Evidence>, rpc::Failure>;

bool pending(const Result& result)
{
    return result && !*result;
}

template <typename E>
bool fails(const Result& result, E expected)
{
    if (result) {
        return false;
    }
    const auto* actual = std::get_if<E>(&result.error());
    return actual && *actual == expected;
}

auto replies() -> std::array<std::string, 6>
{
    return {
        R"("0x14a34")",
        header("0xa", 10, 9),
        header("0xb", 11, 10),
        header("0xc", 12, 11),
        R"("0x")",
        header("0xc", 12, 11)};
}

int reads()
{
    ScriptedTransport io;
    client::Client endpoint{io};
    rpc::ReadSession session{endpoint, chain(), address(), controls()};
    const auto codeParams = R"([")" + address().toHex() + R"(",{"blockHash":")" + hash(12).toHex() +
                            R"(","requireCanonical":true}])";
    const std::array<std::string_view, 6> methods{
        "eth_chainId",
        "eth_getBlockByNumber",
        "eth_getBlockByNumber",
        "eth_getBlockByNumber",
        "eth_getCode",
        "eth_getBlockByNumber"};
    const std::array<std::string_view, 6> params{
        "[]",
        R"(["finalized",false])",
        R"(["safe",false])",
        R"(["latest",false])",
        codeParams,
        R"(["latest",false])"};
    const std::array phases{
        rpc::Phase::ChainPending,
        rpc::Phase::FinalizedPending,
        rpc::Phase::SafePending,
        rpc::Phase::LatestPending,
        rpc::Phase::CodePending,
        rpc::Phase::RecheckPending};
    if (!io.requests.empty() || session.phase() != rpc::Phase::Ready) {
        return 1;
    }
    auto result = session.advance();
    const auto values = replies();
    for (std::size_t i{}; i < values.size(); ++i) {
        const auto request = codec::encodeRequest({i + 1}, methods[i], params[i]);
        if (!request || !pending(result) || session.phase() != phases[i] ||
            !pending(session.advance()) || io.requests.size() != i + 1 ||
            io.requests.back() != *request || !io.finish(response(i + 1, values[i]))) {
            return 2;
        }
        result = session.advance();
    }
    if (!result || !*result || session.phase() != rpc::Phase::Complete || io.pending) {
        return 3;
    }
    const auto evidence = **result;
    const auto observed = evidence.observation();
    if (observed.account != address() ||
        observed.block != finality::BlockPosition{chain(), 12, hash(12)} ||
        evidence.heads.safe != finality::BlockPosition{chain(), 11, hash(11)} ||
        evidence.heads.finalized != finality::BlockPosition{chain(), 10, hash(10)} ||
        observed.blockTime.time_since_epoch().count() != 0x65dfc000 || observed.code != "0x" ||
        !fails(session.advance(), rpc::Error::InvalidState) || io.requests.size() != 6) {
        return 4;
    }
    return 0;
}

int failures()
{
    for (int mode{}; mode < 11; ++mode) {
        ScriptedTransport io;
        client::Client endpoint{io};
        rpc::ReadSession session{endpoint, chain(), address(), controls()};
        auto values = replies();
        std::size_t last{};
        switch (mode) {
        case 0:
            values[0] = R"("0x1")";
            last = 0;
            break;
        case 1:
            values[0] = "null";
            last = 0;
            break;
        case 2:
            values[1] = "null";
            last = 1;
            break;
        case 3:
            values[2] = header("0x9", 9, 8);
            last = 3;
            break;
        case 4:
            values[2] = header("0xb", 11, 99);
            last = 3;
            break;
        case 5:
            values[3] = header("0xc", 12, 11, "0x8000000000000000");
            last = 3;
            break;
        case 6:
            values[4] = R"("0x00")";
            last = 4;
            break;
        case 7:
            values[4] = "null";
            last = 4;
            break;
        case 8:
            values[5] = header("0xc", 99, 11);
            last = 5;
            break;
        case 9:
            values[5] = header("0xc", 12, 11, "0x65dfc001");
            last = 5;
            break;
        case 10:
            last = 4;
            break;
        }
        auto result = session.advance();
        for (std::size_t i{}; i <= last; ++i) {
            if (!pending(result) || io.requests.size() != i + 1 ||
                !io.finish(response(mode == 10 && i == last ? 999 : i + 1, values[i]))) {
                return 10;
            }
            result = session.advance();
        }
        if (result || session.phase() != rpc::Phase::Failed || io.requests.size() != last + 1 ||
            io.pending || !fails(session.advance(), rpc::Error::InvalidState)) {
            return 11;
        }
        if ((mode == 0 && !fails(result, rpc::Error::ChainMismatch)) ||
            (mode == 1 && !fails(result, rpc::Error::InvalidChainReply)) ||
            (mode == 3 && !fails(result, finality::Error::InconsistentHeads)) ||
            (mode == 4 && !fails(result, rpc::Error::InconsistentAncestry)) ||
            (mode == 5 && !fails(result, rpc::Error::InvalidTimestamp)) ||
            ((mode == 6 || mode == 7) && !fails(result, rpc::Error::InvalidCode)) ||
            ((mode == 8 || mode == 9) && !fails(result, rpc::Error::ChangedHead))) {
            return 12;
        }
        if (mode == 10) {
            const auto* failure = std::get_if<client::Failure>(&result.error());
            const auto* cause = failure ? std::get_if<codec::Error>(&failure->cause) : nullptr;
            if (!cause || *cause != codec::Error::CorrelationMismatch) {
                return 13;
            }
        }
    }
    return 0;
}

int lifecycle()
{
    ScriptedTransport io;
    client::Client endpoint{io};
    rpc::ReadSession invalidChain{endpoint, core::UInt256{}, address(), controls()};
    rpc::ReadSession invalidAccount{
        endpoint, chain(), core::Address{core::Address::Bytes{}}, controls()};
    if (!fails(invalidChain.advance(), finality::Error::UnsupportedChain) ||
        !fails(invalidAccount.advance(), rpc::Error::InvalidAccount) || !io.requests.empty()) {
        return 20;
    }
    std::stop_source stop;
    rpc::ReadSession cancelled{endpoint, chain(), address(), controls(stop.get_token())};
    if (!pending(cancelled.advance())) {
        return 21;
    }
    stop.request_stop();
    if (!io.finish(response(1, R"("0x14a34")"))) {
        return 22;
    }
    const auto result = cancelled.advance();
    const auto* failure = result ? nullptr : std::get_if<client::Failure>(&result.error());
    const auto* cause = failure ? std::get_if<transport::Error>(&failure->cause) : nullptr;
    if (!cause || *cause != transport::Error::Cancelled || io.requests.size() != 1 ||
        cancelled.phase() != rpc::Phase::Failed) {
        return 23;
    }
    {
        rpc::ReadSession abandoned{endpoint, chain(), address(), controls()};
        if (!pending(abandoned.advance())) {
            return 24;
        }
    }
    return io.finish(response(2, R"("0x14a34")")) && !io.pending && io.requests.size() == 2 ? 0
                                                                                            : 25;
}

}

int main(int argc, char** argv)
{
    if (argc != 2) {
        return 99;
    }
    const std::string_view scenario{argv[1]};
    if (scenario == "reads") {
        return reads();
    }
    if (scenario == "failures") {
        return failures();
    }
    return scenario == "lifecycle" ? lifecycle() : 98;
}
