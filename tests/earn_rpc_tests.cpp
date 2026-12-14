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
import onchain.base.earn;
import onchain.base.earn.rpc;
import onchain.base.finality;
import onchain.evm.contract;
import onchain.rpc.client;
import onchain.rpc.codec;
import onchain.transport;

namespace {

namespace core = onchain::core;

namespace earn = onchain::base::earn;

namespace rpc = earn::rpc;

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
    return core::UInt256::fromQuantity("0x2105").value();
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

using Result = std::expected<std::optional<rpc::Observation>, rpc::Failure>;

auto policy(std::string_view id) -> earn::VaultPolicy
{
    return {id, earn::Provider::Morpho, address(0x22), address(0x11), address(0x22), 6, 18};
}

auto block() -> finality::BlockPosition
{
    return {chain(), 42, hash(42)};
}

auto word(std::string_view value) -> std::string
{
    return "\"" + core::Hash256{core::UInt256::fromDecimal(value).value().bytes()}.toHex() + "\"";
}

auto body() -> std::string
{
    return R"({"vault":{"vaultId":"11111111-2222-4333-8444-555555555555","network":"base","name":"Fixture","provider":"morpho","withdrawalMode":"synchronous","asset":{"address":"0x0000000000000000000000000000000000000011","symbol":"ASSET","decimals":6},"share":{"address":"0x0000000000000000000000000000000000000022","symbol":"SHARE","decimals":18},"vaultAddress":"0x0000000000000000000000000000000000000022","totalAssets":"1000061","sharePrice":"1000061"}})";
}

constexpr std::string_view fixtureId{"11111111-2222-4333-8444-555555555555"};

auto replies() -> std::array<std::string, 9>
{
    const auto head = header("0x2a", 42, 41);
    return {
        R"("0x2105")",
        head,
        word("17"),
        word("6"),
        word("18"),
        word("1000061"),
        word("1000000000000000000"),
        word("1000060"),
        head};
}

auto callParams(std::size_t index) -> std::string
{
    constexpr std::array<std::string_view, 6> data{
        "38d52e0f",
        "313ce567",
        "313ce567",
        "01e1d114",
        "18160ddd",
        "07a2d13a0000000000000000000000000000000000000000000000000de0b6b3a7640000"};
    return R"([{"to":")" + address(index == 1 ? 0x11 : 0x22).toHex() + R"(","data":"0x)" +
           std::string{data[index]} + R"("},{"blockHash":")" + hash(42).toHex() +
           R"(","requireCanonical":true}])";
}

bool pending(const Result& value)
{
    return value && !*value;
}

template <typename E>
bool fails(const Result& value, E expected)
{
    if (value) {
        return false;
    }
    const auto* error = std::get_if<E>(&value.error());
    return error && *error == expected;
}

int reads(bool comparison)
{
    ScriptedTransport io;
    client::Client endpoint{io};
    std::string id{fixtureId};
    auto json = body();
    auto session = comparison
                       ? rpc::VaultReadSession::createComparison(
                             endpoint, 200, json, policy(id), block(), controls())
                       : rpc::VaultReadSession::create(endpoint, policy(id), block(), controls());
    if (!session || !io.requests.empty()) {
        return 1;
    }
    id.clear();
    json.clear();
    auto& read = **session;
    auto result = read.advance();
    const auto values = replies();
    for (std::size_t i{}; i < values.size(); ++i) {
        const auto method = i == 0               ? "eth_chainId"
                            : (i == 1 || i == 8) ? "eth_getBlockByNumber"
                                                 : "eth_call";
        const auto params = i == 0               ? std::string{"[]"}
                            : (i == 1 || i == 8) ? std::string{R"(["0x2a",false])"}
                                                 : callParams(i - 2);
        const auto expected = codec::encodeRequest({i + 1}, method, params);
        if (!expected || !pending(result) || !pending(read.advance()) ||
            io.requests.size() != i + 1 || io.requests.back() != *expected ||
            !io.finish(response(i + 1, values[i]))) {
            return 2;
        }
        result = read.advance();
    }
    if (!result || !*result || read.phase() != rpc::Phase::Complete || io.pending ||
        !fails(read.advance(), rpc::Error::InvalidState)) {
        return 3;
    }
    const auto* compared = std::get_if<earn::VaultComparison>(&**result);
    if (comparison && (!compared || compared->totalAssets != earn::ValueComparison::Equal ||
                       compared->totalSupply != earn::ValueComparison::Unavailable ||
                       compared->sharePrice != earn::ValueComparison::Different)) {
        return 4;
    }
    const auto* observed =
        comparison ? &compared->chain : std::get_if<earn::VaultChainObservation>(&**result);
    return observed && observed->block == block() && observed->asset == address(0x11) &&
                   observed->vault == address(0x22) && observed->assetDecimals == 6 &&
                   observed->shareDecimals == 18 &&
                   observed->totalAssets.toDecimal() == "1000061" &&
                   observed->totalSupply.toDecimal() == "1000000000000000000" &&
                   observed->assetsPerWholeShare.toDecimal() == "1000060"
               ? 0
               : 5;
}

constexpr std::string_view positionBody{
    R"({"vaultId":"11111111-2222-4333-8444-555555555555","address":"0x0000000000000000000000000000000000000033","network":"base","asset":{"address":"0x0000000000000000000000000000000000000011","symbol":"ASSET","decimals":6},"share":{"address":"0x0000000000000000000000000000000000000022","symbol":"SHARE","decimals":18},"shares":"123","assets":"42"})"};

int positionReads()
{
    for (int mode{}; mode < 8; ++mode) {
        ScriptedTransport io;
        client::Client endpoint{io};
        std::string id{fixtureId};
        std::string json{positionBody};
        auto session =
            mode == 1 ? rpc::VaultReadSession::createPositionComparison(
                            endpoint, 200, json, address(0x33), policy(id), block(), controls())
                      : rpc::VaultReadSession::createPosition(
                            endpoint, address(0x33), policy(id), block(), controls());
        if (!session || !io.requests.empty()) {
            return 30;
        }
        id.clear();
        json.clear();
        const auto base = replies();
        const auto shareValue = mode == 2 || mode == 4 ? "0"
                                : mode == 3            ? "1000000000000000001"
                                                       : "123";
        const auto assetValue = mode == 2 ? "0" : "41";
        std::array values{
            base[0],
            base[1],
            base[2],
            base[3],
            base[4],
            base[5],
            base[6],
            base[7],
            word(shareValue),
            word(assetValue),
            base[8]};
        std::size_t last{10};
        if (mode == 3) {
            last = 8;
        } else if (mode == 4) {
            last = 9;
        } else if (mode == 5) {
            values[10] = header("0x2a", 99, 41);
        } else if (mode == 6) {
            values[9] = R"("0x")";
            last = 9;
        } else if (mode == 7) {
            last = 9;
        }
        auto& read = **session;
        auto result = read.advance();
        for (std::size_t i{}; i <= last; ++i) {
            const auto method = i == 0              ? "eth_chainId"
                                : i == 1 || i == 10 ? "eth_getBlockByNumber"
                                                    : "eth_call";
            std::string params;
            if (i == 0) {
                params = "[]";
            } else if (i == 1 || i == 10) {
                params = R"(["0x2a",false])";
            } else if (i < 8) {
                params = callParams(i - 2);
            } else {
                const auto data = i == 8 ? "70a08231" + std::string(62, '0') + "33"
                                         : "07a2d13a" + std::string(62, '0') +
                                               (mode == 2 || mode == 4 ? "00" : "7b");
                params = R"([{"to":")" + address(0x22).toHex() + R"(","data":"0x)" + data +
                         R"("},{"blockHash":")" + hash(42).toHex() +
                         R"(","requireCanonical":true}])";
            }
            const auto expected = codec::encodeRequest({i + 1}, method, params);
            if (!expected || !pending(result) || !pending(read.advance()) ||
                io.requests.size() != i + 1 || io.requests.back() != *expected ||
                !io.finish(response(mode == 7 && i == last ? 99 : i + 1, values[i]))) {
                return 31;
            }
            result = read.advance();
        }
        if (mode <= 2) {
            if (!result || !*result || read.phase() != rpc::Phase::Complete) {
                return 32;
            }
            const auto* compared = std::get_if<rpc::PositionComparison>(&**result);
            if (mode == 1 && (!compared || compared->shares != earn::ValueComparison::Equal ||
                              compared->grossAssets != earn::ValueComparison::Different ||
                              compared->reported.position.vaultId != fixtureId)) {
                return 33;
            }
            const auto* position = mode == 1
                                       ? &compared->chain
                                       : std::get_if<rpc::PositionChainObservation>(&**result);
            if (!position || position->wallet != address(0x33) ||
                position->vault.block != block() || position->shares.toDecimal() != shareValue ||
                position->convertedAssets.toDecimal() != assetValue) {
                return 34;
            }
        } else {
            if (result || read.phase() != rpc::Phase::Failed ||
                ((mode == 3 || mode == 4) && !fails(result, rpc::Error::InconsistentPosition)) ||
                (mode == 5 && !fails(result, rpc::Error::ChangedBlock)) ||
                (mode == 6 && !fails(result, rpc::Error::InvalidWord))) {
                return 35;
            }
            if (mode == 7) {
                const auto* failure = std::get_if<client::Failure>(&result.error());
                const auto* cause = failure ? std::get_if<codec::Error>(&failure->cause) : nullptr;
                if (!cause || *cause != codec::Error::CorrelationMismatch) {
                    return 36;
                }
            }
        }
        if (io.pending || io.requests.size() != last + 1 ||
            !fails(read.advance(), rpc::Error::InvalidState)) {
            return 37;
        }
    }
    ScriptedTransport io;
    client::Client endpoint{io};
    if (rpc::VaultReadSession::createPosition(
            endpoint, address(0), policy(fixtureId), block(), controls()) ||
        rpc::VaultReadSession::createPositionComparison(
            endpoint, 200, positionBody, address(0x44), policy(fixtureId), block(), controls()) ||
        !io.requests.empty()) {
        return 38;
    }
    return 0;
}

int queueReads()
{
    constexpr std::string_view queueBody{
        R"({"vault":{"vaultId":"11111111-2222-4333-8444-555555555555","network":"base","name":"Fixture","provider":"upshift","withdrawalMode":"queued","asset":{"address":"0x0000000000000000000000000000000000000011","symbol":"ASSET","decimals":6},"share":{"address":"0x0000000000000000000000000000000000000022","symbol":"SHARE","decimals":18},"vaultAddress":"0x0000000000000000000000000000000000000033","depositsPaused":false,"redemptionLagSeconds":"259201"}})"};
    for (int mode{}; mode < 7; ++mode) {
        ScriptedTransport io;
        client::Client endpoint{io};
        std::string id{fixtureId};
        std::string json{queueBody};
        auto selected = policy(id);
        selected.provider = earn::Provider::Upshift;
        selected.vault = address(0x33);
        auto session =
            mode == 1 ? rpc::VaultReadSession::createQueueComparison(
                            endpoint, 200, json, selected, block(), controls())
                      : rpc::VaultReadSession::createQueue(endpoint, selected, block(), controls());
        if (!session || !io.requests.empty()) {
            return 40;
        }
        id.clear();
        json.clear();
        selected.vault = address(0x44);
        const auto head = header("0x2a", 42, 41);
        std::array values{
            std::string{R"("0x2105")"},
            head,
            word("17"),
            word("34"),
            word("6"),
            word("18"),
            word("0"),
            word("1"),
            word("259200"),
            head};
        std::size_t count = values.size();
        switch (mode) {
        case 2:
            values[9] = header("0x2a", 42, 40);
            break;
        case 3:
            values[3] = word("51");
            break;
        case 4:
            values[6] = word("2");
            break;
        case 5:
            values[8] = R"("0x")";
            count = 9;
            break;
        case 6:
            count = 6;
            break;
        }
        constexpr std::array<std::string_view, 7> selectors{
            "38d52e0f", "f5ae497a", "313ce567", "313ce567", "60da3e83", "e9f2838e", "24e86d67"};
        auto& read = **session;
        auto result = read.advance();
        for (std::size_t i{}; i < count; ++i) {
            const auto method = i == 0             ? "eth_chainId"
                                : i == 1 || i == 9 ? "eth_getBlockByNumber"
                                                   : "eth_call";
            std::string params;
            if (i == 0) {
                params = "[]";
            } else if (i == 1 || i == 9) {
                params = R"(["0x2a",false])";
            } else {
                params = R"([{"to":")" +
                         address(
                             i == 4   ? 0x11
                             : i == 5 ? 0x22
                                      : 0x33)
                             .toHex() +
                         R"(","data":"0x)" + std::string{selectors[i - 2]} +
                         R"("},{"blockHash":")" + hash(42).toHex() +
                         R"(","requireCanonical":true}])";
            }
            const auto expected = codec::encodeRequest({i + 1}, method, params);
            if (!expected || !pending(result) || !pending(read.advance()) ||
                io.requests.size() != i + 1 || io.requests.back() != *expected ||
                !io.finish(response(mode == 6 && i + 1 == count ? 99 : i + 1, values[i]))) {
                return 41;
            }
            result = read.advance();
        }
        if (mode <= 1) {
            if (!result || !*result || read.phase() != rpc::Phase::Complete) {
                return 42;
            }
            const auto* compared = std::get_if<earn::QueueComparison>(&**result);
            using C = earn::ValueComparison;
            if (mode == 1 && (!compared || compared->depositsPaused != C::Equal ||
                              compared->withdrawalsPaused != C::Unavailable ||
                              compared->lagSeconds != C::Different ||
                              compared->reported.vault.id != fixtureId)) {
                return 43;
            }
            const auto* observed =
                mode == 1 ? &compared->chain : std::get_if<earn::QueueChainObservation>(&**result);
            if (!observed || observed->block != block() || observed->vault != address(0x33) ||
                observed->asset != address(0x11) || observed->share != address(0x22) ||
                observed->assetDecimals != 6 || observed->shareDecimals != 18 ||
                observed->depositsPaused || !observed->withdrawalsPaused ||
                observed->lagSeconds.toDecimal() != "259200") {
                return 44;
            }
        } else {
            if (result || read.phase() != rpc::Phase::Failed ||
                (mode == 2 && !fails(result, rpc::Error::ChangedBlock)) ||
                (mode == 3 &&
                 !fails(result, earn::VaultReadFailure{earn::VaultReadError::ShareMismatch})) ||
                (mode == 4 && !std::get_if<earn::VaultReadFailure>(&result.error())) ||
                (mode == 5 && !fails(result, rpc::Error::InvalidWord))) {
                return 45;
            }
            if (mode == 6) {
                const auto* failure = std::get_if<client::Failure>(&result.error());
                const auto* cause = failure ? std::get_if<codec::Error>(&failure->cause) : nullptr;
                if (!cause || *cause != codec::Error::CorrelationMismatch) {
                    return 46;
                }
            }
        }
        if (io.pending || io.requests.size() != count ||
            !fails(read.advance(), rpc::Error::InvalidState)) {
            return 47;
        }
    }
    ScriptedTransport io;
    client::Client endpoint{io};
    auto selected = policy(fixtureId);
    selected.provider = earn::Provider::Upshift;
    selected.vault = address(0x33);
    if (rpc::VaultReadSession::createQueue(endpoint, policy(fixtureId), block(), controls()) ||
        rpc::VaultReadSession::createQueueComparison(
            endpoint, 200, "{}", selected, block(), controls()) ||
        !io.requests.empty()) {
        return 48;
    }
    return 0;
}

int failures()
{
    for (int mode{}; mode < 8; ++mode) {
        ScriptedTransport io;
        client::Client endpoint{io};
        auto session =
            rpc::VaultReadSession::create(endpoint, policy(fixtureId), block(), controls());
        if (!session) {
            return 10;
        }
        auto values = replies();
        std::size_t last{8};
        switch (mode) {
        case 0:
            values[0] = R"("0x1")";
            last = 0;
            break;
        case 1:
            values[1] = header("0x2a", 99, 41);
            last = 1;
            break;
        case 2:
            values[4] = R"("0x")";
            last = 4;
            break;
        case 3:
            values[8] = header("0x2a", 42, 99);
            break;
        case 4:
            values[2] = word("34");
            break;
        case 5:
            values[3] = word("7");
            break;
        case 6:
            last = 5;
            break;
        case 7:
            values[8] = "null";
            break;
        }
        auto& read = **session;
        auto result = read.advance();
        for (std::size_t i{}; i <= last; ++i) {
            if (!pending(result) || io.requests.size() != i + 1 ||
                !io.finish(response(mode == 6 && i == last ? 99 : i + 1, values[i]))) {
                return 11;
            }
            result = read.advance();
        }
        if (result || read.phase() != rpc::Phase::Failed || io.pending ||
            io.requests.size() != last + 1 || !fails(read.advance(), rpc::Error::InvalidState)) {
            return 12;
        }
        if ((mode == 0 && !fails(result, rpc::Error::ChainMismatch)) ||
            ((mode == 1 || mode == 3) && !fails(result, rpc::Error::ChangedBlock)) ||
            (mode == 2 && !fails(result, rpc::Error::InvalidWord)) ||
            (mode == 4 &&
             !fails(result, earn::VaultReadFailure{earn::VaultReadError::AssetMismatch})) ||
            (mode == 5 &&
             !fails(result, earn::VaultReadFailure{earn::VaultReadError::DecimalsMismatch}))) {
            return 13;
        }
        if (mode == 6) {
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
    auto invalid = policy(fixtureId);
    invalid.provider = earn::Provider::Upshift;
    if (rpc::VaultReadSession::create(endpoint, invalid, block(), controls()) ||
        rpc::VaultReadSession::createComparison(
            endpoint, 200, "{}", policy(fixtureId), block(), controls()) ||
        !io.requests.empty()) {
        return 20;
    }
    std::stop_source stop;
    auto session = rpc::VaultReadSession::create(
                       endpoint, policy(fixtureId), block(), controls(stop.get_token()))
                       .value();
    if (!pending(session->advance())) {
        return 21;
    }
    stop.request_stop();
    if (!io.finish(response(1, R"("0x2105")"))) {
        return 22;
    }
    const auto result = session->advance();
    const auto* failure = result ? nullptr : std::get_if<client::Failure>(&result.error());
    const auto* cause = failure ? std::get_if<transport::Error>(&failure->cause) : nullptr;
    if (!cause || *cause != transport::Error::Cancelled || session->phase() != rpc::Phase::Failed ||
        io.requests.size() != 1) {
        return 23;
    }
    {
        auto abandoned =
            rpc::VaultReadSession::create(endpoint, policy(fixtureId), block(), controls()).value();
        if (!pending(abandoned->advance())) {
            return 24;
        }
    }
    return io.finish(response(2, R"("0x2105")")) && !io.pending && io.requests.size() == 2 ? 0 : 25;
}

}

int main(int argc, char** argv)
{
    if (argc != 2) {
        return 99;
    }
    const std::string_view scenario{argv[1]};
    if (scenario == "reads" || scenario == "comparison") {
        return reads(scenario == "comparison");
    }
    if (scenario == "queue") {
        return queueReads();
    }
    if (scenario == "position") {
        return positionReads();
    }
    if (scenario == "failures") {
        return failures();
    }
    return scenario == "lifecycle" ? lifecycle() : 98;
}
