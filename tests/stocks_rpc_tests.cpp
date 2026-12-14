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
import onchain.base.stocks;
import onchain.base.stocks.rpc;
import onchain.base.finality;
import onchain.rpc.client;
import onchain.rpc.codec;
import onchain.transport;

namespace {

namespace core = onchain::core;

namespace stocks = onchain::base::stocks;

namespace rpc = stocks::rpc;

namespace finality = onchain::base::finality;

namespace client = onchain::rpc::client;

namespace codec = onchain::rpc::codec;

namespace transport = onchain::transport;

using Result = std::expected<std::optional<rpc::Observation>, rpc::Failure>;

auto hash(std::uint8_t last) -> core::Hash256
{
    core::Hash256::Bytes bytes{};
    bytes.back() = last;
    return core::Hash256{bytes};
}

auto policy() -> stocks::SupplyReadPolicy
{
    return {
        {core::UInt256::fromQuantity("0x2105").value(),
         core::Address::fromHex("0x00000000000000000000000000000000000000ab").value()},
        6};
}

auto block() -> finality::BlockPosition
{
    return {policy().token.chainId, 42, hash(42)};
}

auto options(std::stop_token stop = {}) -> transport::Options
{
    return {.deadline = transport::Clock::now() + std::chrono::seconds{30}, .cancellation = stop};
}

class ScriptedTransport final : public transport::Transport {
public:
    auto submit(transport::Request request, transport::Completion completion)
        -> std::expected<void, transport::Error> override
    {
        if (m_pending || !completion) {
            return std::unexpected{transport::Error::Unavailable};
        }
        if (const auto checked = request.check(transport::Clock::now()); !checked) {
            return std::unexpected{checked.error()};
        }
        requests.emplace_back(request.payload());
        m_pending.emplace(std::move(completion));
        return {};
    }

    bool finish(transport::Result result)
    {
        if (!m_pending) {
            return false;
        }
        auto completion = std::move(*m_pending);
        m_pending.reset();
        completion(std::move(result));
        return true;
    }

    std::vector<std::string> requests;

private:
    std::optional<transport::Completion> m_pending;
};

auto response(std::size_t id, std::string_view value) -> std::string
{
    return R"({"jsonrpc":"2.0","id":")" + std::to_string(id) + R"(","result":)" +
           std::string{value} + "}";
}

auto header(std::uint8_t parent = 41) -> std::string
{
    return R"({"number":"0x2a","hash":")" + hash(42).toHex() + R"(","parentHash":")" +
           hash(parent).toHex() + R"(","timestamp":"0x65dfc000"})";
}

auto word(std::string_view amount) -> std::string
{
    return "\"" + core::Hash256{core::UInt256::fromDecimal(amount).value().bytes()}.toHex() + "\"";
}

auto replies() -> std::array<std::string, 5>
{
    return {R"("0x2105")", header(), word("6"), word("9007199254740993123456"), header()};
}

auto callParams(std::size_t index) -> std::string
{
    return R"([{"to":"0x00000000000000000000000000000000000000ab","data":"0x)" +
           std::string{index == 0 ? "313ce567" : "18160ddd"} + R"("},{"blockHash":")" +
           hash(42).toHex() + R"(","requireCanonical":true}])";
}

bool pending(const Result& value)
{
    return value && !*value;
}

bool failed(const Result& value, rpc::Error error)
{
    return !value && std::get_if<rpc::Error>(&value.error()) &&
           std::get<rpc::Error>(value.error()) == error;
}

int reads(bool comparison, bool equal = true)
{
    ScriptedTransport io;
    client::Client endpoint{io};
    std::string body{equal ? "9007199254740993.123456" : "9007199254740993.123455"};
    auto selected = policy();
    auto session = comparison
                       ? rpc::SupplyReadSession::createComparison(
                             endpoint, 200, body, selected, block(), options())
                       : rpc::SupplyReadSession::create(endpoint, selected, block(), options());
    if (!session || !io.requests.empty()) {
        return 1;
    }
    selected.decimals = 18;
    body.clear();
    auto& read = **session;
    auto result = read.advance();
    const auto values = replies();
    for (std::size_t i{}; i < values.size(); ++i) {
        const auto method = i == 0               ? "eth_chainId"
                            : (i == 1 || i == 4) ? "eth_getBlockByNumber"
                                                 : "eth_call";
        const auto params = i == 0               ? std::string{"[]"}
                            : (i == 1 || i == 4) ? std::string{R"(["0x2a",false])"}
                                                 : callParams(i - 2);
        const auto expected = codec::encodeRequest({i + 1}, method, params);
        if (!expected || !pending(result) || !pending(read.advance()) ||
            io.requests.size() != i + 1 || io.requests.back() != *expected ||
            !io.finish(response(i + 1, values[i]))) {
            return 2;
        }
        result = read.advance();
    }
    if (!result || !*result || read.phase() != rpc::Phase::Complete ||
        !failed(read.advance(), rpc::Error::InvalidState) || io.requests.size() != 5) {
        return 3;
    }
    const auto* chain = std::get_if<stocks::SupplyChainObservation>(&**result);
    if (comparison) {
        const auto* observed = std::get_if<stocks::SupplyComparison>(&**result);
        if (!observed || observed->equal != equal ||
            observed->reportedAtomic.toDecimal() !=
                (equal ? "9007199254740993123456" : "9007199254740993123455")) {
            return 4;
        }
        chain = &observed->chain;
    }
    return chain && chain->block == block() && chain->decimals == 6 &&
                   chain->token.contract == policy().token.contract &&
                   chain->totalSupply.toDecimal() == "9007199254740993123456"
               ? 0
               : 5;
}

int failures()
{
    for (unsigned mode{}; mode < 6; ++mode) {
        ScriptedTransport io;
        client::Client endpoint{io};
        auto session = rpc::SupplyReadSession::create(endpoint, policy(), block(), options());
        if (!session) {
            return 10;
        }
        auto& read = **session;
        auto values = replies();
        std::size_t count = 5;
        auto expected = rpc::Error::ChangedBlock;
        switch (mode) {
        case 0:
            values[0] = R"("0x1")";
            count = 1;
            expected = rpc::Error::ChainMismatch;
            break;
        case 1:
            values[0] = R"("0x02105")";
            count = 1;
            expected = rpc::Error::InvalidChainReply;
            break;
        case 2:
            values[2] = R"("0x06")";
            count = 3;
            expected = rpc::Error::InvalidWord;
            break;
        case 3:
            values[4] = header(40);
            break;
        case 4:
            values[2] = word("18");
            break;
        case 5:
            values[0] = R"("0x2105")";
            count = 1;
            break;
        }
        auto result = read.advance();
        for (std::size_t i{}; i < count; ++i) {
            if (!pending(result) || !io.finish(response(mode == 5 ? 999 : i + 1, values[i]))) {
                return 11;
            }
            result = read.advance();
        }
        if (result || read.phase() != rpc::Phase::Failed ||
            !failed(read.advance(), rpc::Error::InvalidState) || io.requests.size() != count) {
            return 12;
        }
        if (mode == 4) {
            const auto* error = std::get_if<stocks::SupplyReadFailure>(&result.error());
            if (!error ||
                *error != stocks::SupplyReadFailure{stocks::SupplyReadError::DecimalsMismatch}) {
                return 13;
            }
        } else if (mode == 5) {
            if (!std::get_if<client::Failure>(&result.error())) {
                return 14;
            }
        } else if (!failed(result, expected)) {
            return 15;
        }
    }
    ScriptedTransport io;
    client::Client endpoint{io};
    const auto invalid = rpc::SupplyReadSession::createComparison(
        endpoint, 200, "0.0000001", policy(), block(), options());
    return !invalid &&
                   invalid.error() ==
                       stocks::SupplyReadFailure{
                           stocks::SupplyConversionError::FractionalAtomicUnit} &&
                   io.requests.empty()
               ? 0
               : 16;
}

int lifecycle()
{
    ScriptedTransport io;
    client::Client endpoint{io};
    std::stop_source cancellation;
    auto session = rpc::SupplyReadSession::create(
        endpoint, policy(), block(), options(cancellation.get_token()));
    if (!session || !pending((*session)->advance())) {
        return 20;
    }
    cancellation.request_stop();
    if (!io.finish(response(1, R"("0x2105")"))) {
        return 21;
    }
    const auto stopped = (*session)->advance();
    if (stopped || (*session)->phase() != rpc::Phase::Failed ||
        !std::get_if<client::Failure>(&stopped.error()) || io.requests.size() != 1) {
        return 22;
    }
    session = rpc::SupplyReadSession::create(endpoint, policy(), block(), options());
    if (!session || !pending((*session)->advance())) {
        return 23;
    }
    session->reset();
    return io.finish(response(2, R"("0x2105")")) && io.requests.size() == 2 ? 0 : 24;
}

}

int main(int argc, char** argv)
{
    if (argc != 2) {
        return 99;
    }
    const std::string_view scenario{argv[1]};
    if (scenario == "reads") {
        return reads(false);
    }
    if (scenario == "comparison") {
        const auto first = reads(true);
        return first == 0 ? reads(true, false) : first;
    }
    if (scenario == "failures") {
        return failures();
    }
    if (scenario == "lifecycle") {
        return lifecycle();
    }
    return 99;
}
