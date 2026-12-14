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
import onchain.identity.verify;
import onchain.identity.verify.rpc;
import onchain.base.finality;
import onchain.evm.contract;
import onchain.rpc.client;
import onchain.rpc.codec;
import onchain.transport;

namespace {

namespace core = onchain::core;

namespace verify = onchain::identity::verify;

namespace rpc = verify::rpc;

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

auto address(std::uint8_t last) -> core::Address
{
    core::Address::Bytes bytes{};
    bytes.back() = last;
    return core::Address{bytes};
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

using Result = std::expected<std::optional<verify::RegistryObservation>, rpc::Failure>;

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

auto heads() -> finality::Heads
{
    return {{chain(), 12, hash(12)}, {chain(), 11, hash(11)}, {chain(), 10, hash(10)}};
}

auto policy() -> verify::RegistryPolicy
{
    return {
        {84532, 1000, 600}, {chain(), address(1)}, address(2), address(3), heads().unsafe, 990, 30};
}

/** @brief Synthetic scalar values for ABI testing, not a service signature. */
auto body() -> std::string
{
    return R"({"identityHash":")" + hash(5).toHex() + R"(","expiration":1600,"signature":"0x)" +
           std::string(63, '0') + "1" + std::string(63, '0') + R"(11b"})";
}

auto replies() -> std::array<std::string, 4>
{
    return {
        R"("0x14a34")",
        header("0xc", 12, 11, "0x3de"),
        "\"" + hash(1).toHex() + "\"",
        header("0xc", 12, 11, "0x3de")};
}

auto expectedCallParams() -> std::string
{
    constexpr std::string_view digits{"0123456789abcdef"};
    const auto read = verify::prepareRegistryRead(200, body(), policy(), heads()).value();
    std::string params = R"([{"to":")" + address(1).toHex() + R"(","data":"0x)";
    for (const auto byte : read.call.calldata) {
        params += digits[byte >> 4u];
        params += digits[byte & 15u];
    }
    return params + R"("},{"blockHash":")" + hash(12).toHex() + R"(","requireCanonical":true}])";
}

int reads()
{
    ScriptedTransport io;
    client::Client endpoint{io};
    auto original = body();
    auto created =
        rpc::RegistryReadSession::create(endpoint, 200, original, policy(), heads(), controls());
    if (!created || !io.requests.empty()) {
        return 1;
    }
    original.clear();
    auto& session = **created;
    const auto callParams = expectedCallParams();
    const std::array<std::string_view, 4> methods{
        "eth_chainId", "eth_getBlockByNumber", "eth_call", "eth_getBlockByNumber"};
    const std::array<std::string_view, 4> params{
        "[]", R"(["latest",false])", callParams, R"(["latest",false])"};
    const std::array phases{
        rpc::Phase::ChainPending,
        rpc::Phase::HeadPending,
        rpc::Phase::CallPending,
        rpc::Phase::RecheckPending};
    auto result = session.advance(1000);
    const auto values = replies();
    for (std::size_t i{}; i < values.size(); ++i) {
        const auto request = codec::encodeRequest({i + 1}, methods[i], params[i]);
        if (!request || !pending(result) || session.phase() != phases[i] ||
            !pending(session.advance(1000)) || io.requests.size() != i + 1 ||
            io.requests.back() != *request || !io.finish(response(i + 1, values[i]))) {
            return 2;
        }
        result = session.advance(i + 1 == values.size() ? 1001 : 1000);
    }
    if (!result || !*result || session.phase() != rpc::Phase::Complete || io.pending) {
        return 4;
    }
    const auto& observed = **result;
    return observed.registry.address == address(1) && observed.consumer == address(2) &&
                   observed.wallet == address(3) && observed.identityHash == hash(5) &&
                   observed.block == heads().unsafe && observed.expiration == 1600 &&
                   !session.advance(1001) && io.requests.size() == 4
               ? 0
               : 5;
}

auto currentPolicy() -> rpc::CurrentRegistryPolicy
{
    const auto selected = policy();
    return {
        selected.response,
        selected.registry,
        selected.consumer,
        selected.wallet,
        selected.maximumBlockAgeSeconds};
}

int currentReads()
{
    const auto call = expectedCallParams();
    const std::array<std::string_view, 6> methods{
        "eth_chainId",
        "eth_getBlockByNumber",
        "eth_getBlockByNumber",
        "eth_getBlockByNumber",
        "eth_call",
        "eth_getBlockByNumber"};
    const std::array<std::string_view, 6> params{
        "[]",
        R"(["finalized",false])",
        R"(["safe",false])",
        R"(["latest",false])",
        call,
        R"(["latest",false])"};
    const std::array phases{
        rpc::Phase::ChainPending,
        rpc::Phase::FinalizedPending,
        rpc::Phase::SafePending,
        rpc::Phase::HeadPending,
        rpc::Phase::CallPending,
        rpc::Phase::RecheckPending};
    for (int mode{}; mode < 9; ++mode) {
        ScriptedTransport io;
        client::Client endpoint{io};
        auto original = body();
        auto created = rpc::RegistryReadSession::createCurrent(
            endpoint, 200, original, currentPolicy(), controls());
        if (!created || !io.requests.empty()) {
            return 30;
        }
        original.clear();
        auto& session = **created;
        const auto previous = replies();
        std::array values{
            previous[0],
            header("0xa", 10, 9),
            header("0xb", 11, 10),
            previous[1],
            previous[2],
            previous[3]};
        std::size_t last{5};
        switch (mode) {
        case 1:
            values[2] = header("0xb", 11, 99);
            last = 3;
            break;
        case 2:
            values[1] = header("0xd", 13, 12);
            last = 3;
            break;
        case 3:
            values[3] = header("0xc", 12, 11, "0x3c8");
            last = 3;
            break;
        case 4:
            values[3] = header("0xc", 12, 11, "0x3e9");
            last = 3;
            break;
        case 5:
            values[5] = header("0xc", 99, 11, "0x3de");
            break;
        case 6:
            values[4] = "\"" + hash(0).toHex() + "\"";
            last = 4;
            break;
        case 7:
            last = 3;
            break;
        case 8:
            values[2] = "null";
            last = 2;
            break;
        default:
            break;
        }
        auto result = session.advance(1000);
        for (std::size_t i{}; i <= last; ++i) {
            const auto request = codec::encodeRequest({i + 1}, methods[i], params[i]);
            if (!request || !pending(result) || session.phase() != phases[i] ||
                !pending(session.advance(1000)) || io.requests.size() != i + 1 ||
                io.requests.back() != *request || !io.finish(response(i + 1, values[i]))) {
                return 31;
            }
            result = session.advance(mode == 7 && i == last ? 1600 : 1000);
        }
        if (mode == 0) {
            if (!result || !*result || (**result).block != heads().unsafe ||
                (**result).identityHash != hash(5) || session.phase() != rpc::Phase::Complete) {
                return 32;
            }
        } else {
            if (result || session.phase() != rpc::Phase::Failed ||
                ((mode == 1 || mode == 2) && !fails(result, rpc::Error::InconsistentAncestry)) ||
                ((mode == 3 || mode == 4) &&
                 !fails(
                     result, verify::RegistryFailure{verify::RegistryError::InvalidBlockTime})) ||
                (mode == 5 && !fails(result, rpc::Error::ChangedHead)) ||
                (mode == 6 &&
                 !fails(result, verify::RegistryFailure{verify::RegistryError::Rejected}))) {
                return 33;
            }
        }
        if (io.pending || io.requests.size() != last + 1 ||
            !fails(session.advance(1600), rpc::Error::InvalidState)) {
            return 34;
        }
    }
    ScriptedTransport io;
    client::Client endpoint{io};
    auto invalid = currentPolicy();
    invalid.maximumBlockAgeSeconds = 0;
    if (rpc::RegistryReadSession::createCurrent(endpoint, 200, body(), invalid, controls()) ||
        rpc::RegistryReadSession::createCurrent(endpoint, 200, "{}", currentPolicy(), controls()) ||
        !io.requests.empty()) {
        return 35;
    }
    return 0;
}

int failures()
{
    for (int mode{}; mode < 10; ++mode) {
        ScriptedTransport io;
        client::Client endpoint{io};
        auto created =
            rpc::RegistryReadSession::create(endpoint, 200, body(), policy(), heads(), controls());
        if (!created) {
            return 10;
        }
        auto& session = **created;
        auto values = replies();
        std::size_t last{};
        switch (mode) {
        case 0:
            values[0] = R"("0x1")";
            break;
        case 1:
            values[0] = "null";
            break;
        case 2:
            values[1] = header("0xc", 99, 11, "0x3de");
            last = 1;
            break;
        case 3:
            values[1] = header("0xc", 12, 11, "0x3df");
            last = 1;
            break;
        case 4:
            values[2] = "\"" + hash(0).toHex() + "\"";
            last = 2;
            break;
        case 5:
            values[2] = R"("0x")";
            last = 2;
            break;
        case 6:
            values[3] = header("0xc", 12, 99, "0x3de");
            last = 3;
            break;
        case 7:
            values[3] = header("0xc", 12, 11, "0x3df");
            last = 3;
            break;
        case 8:
            last = 2;
            break;
        case 9:
            last = 3;
            break;
        }
        auto result = session.advance(1000);
        for (std::size_t i{}; i <= last; ++i) {
            if (!pending(result) || io.requests.size() != i + 1 ||
                !io.finish(response(mode == 8 && i == last ? 999 : i + 1, values[i]))) {
                return 11;
            }
            result = session.advance(mode == 9 && i == last ? 1021 : 1000);
        }
        if (result || session.phase() != rpc::Phase::Failed || io.pending ||
            io.requests.size() != last + 1 ||
            !fails(session.advance(1000), rpc::Error::InvalidState)) {
            return 12;
        }
        if ((mode == 0 && !fails(result, rpc::Error::ChainMismatch)) ||
            (mode == 1 && !fails(result, rpc::Error::InvalidChainReply)) ||
            ((mode == 2 || mode == 3 || mode == 6 || mode == 7) &&
             !fails(result, rpc::Error::ChangedHead)) ||
            (mode == 4 &&
             !fails(result, verify::RegistryFailure{verify::RegistryError::Rejected})) ||
            (mode == 5 && !fails(result, rpc::Error::InvalidResult)) ||
            (mode == 9 &&
             !fails(result, verify::RegistryFailure{verify::RegistryError::InvalidBlockTime}))) {
            return 13;
        }
        if (mode == 8) {
            const auto* failure = std::get_if<client::Failure>(&result.error());
            const auto* cause = failure ? std::get_if<codec::Error>(&failure->cause) : nullptr;
            if (!cause || *cause != codec::Error::CorrelationMismatch) {
                return 14;
            }
        }
    }
    return 0;
}

int lifecycle()
{
    ScriptedTransport io;
    client::Client endpoint{io};
    auto invalid = policy();
    invalid.registry.address = address(0);
    if (rpc::RegistryReadSession::create(endpoint, 200, body(), invalid, heads(), controls()) ||
        !io.requests.empty()) {
        return 20;
    }
    auto expired =
        rpc::RegistryReadSession::create(endpoint, 200, body(), policy(), heads(), controls())
            .value();
    if (expired->advance(1600) || !io.requests.empty()) {
        return 21;
    }
    auto rollback =
        rpc::RegistryReadSession::create(endpoint, 200, body(), policy(), heads(), controls())
            .value();
    if (!pending(rollback->advance(1000)) ||
        !fails(rollback->advance(999), rpc::Error::ClockRollback) ||
        !io.finish(response(1, R"("0x14a34")"))) {
        return 22;
    }
    std::stop_source stop;
    auto cancelled = rpc::RegistryReadSession::create(
                         endpoint, 200, body(), policy(), heads(), controls(stop.get_token()))
                         .value();
    if (!pending(cancelled->advance(1000))) {
        return 23;
    }
    stop.request_stop();
    if (!io.finish(response(2, R"("0x14a34")"))) {
        return 24;
    }
    const auto result = cancelled->advance(1000);
    const auto* failure = result ? nullptr : std::get_if<client::Failure>(&result.error());
    const auto* cause = failure ? std::get_if<transport::Error>(&failure->cause) : nullptr;
    if (!cause || *cause != transport::Error::Cancelled ||
        cancelled->phase() != rpc::Phase::Failed) {
        return 25;
    }
    {
        auto abandoned =
            rpc::RegistryReadSession::create(endpoint, 200, body(), policy(), heads(), controls())
                .value();
        if (!pending(abandoned->advance(1000))) {
            return 26;
        }
    }
    return io.finish(response(3, R"("0x14a34")")) && !io.pending && io.requests.size() == 3 ? 0
                                                                                            : 27;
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
    if (scenario == "current") {
        return currentReads();
    }
    return scenario == "lifecycle" ? lifecycle() : 98;
}
