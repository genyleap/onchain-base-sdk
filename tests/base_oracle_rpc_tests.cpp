#include <array>
#include <chrono>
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
import onchain.evm.contract;
import onchain.base.gas_price_oracle;
import onchain.base.gas_price_oracle.rpc;
import onchain.rpc.client;
import onchain.rpc.codec;
import onchain.transport;

namespace {

namespace oracle = onchain::base::gas_price_oracle;
namespace rpc = oracle::rpc;
namespace client = onchain::rpc::client;
namespace codec = onchain::rpc::codec;
namespace transport = onchain::transport;
using onchain::core::UInt256;
using onchain::core::Hash256;

auto quantity(std::string_view text) -> UInt256
{
    return UInt256::fromQuantity(text).value();
}

auto hash(std::uint8_t last) -> Hash256
{
    Hash256::Bytes bytes{};
    bytes.back() = last;
    return Hash256{bytes};
}

auto block() -> rpc::Block
{
    return {quantity("0xa"), hash(2)};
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

std::string header(Hash256 value, std::string_view number = "0xa")
{
    return R"({"number":")" + std::string{number} + R"(","hash":")" + value.toHex() + R"("})";
}

auto controls(std::stop_token cancellation = {}) -> transport::Options
{
    return {.deadline = transport::Clock::now() + std::chrono::seconds{30}, .cancellation = cancellation};
}

bool pending(const std::expected<std::optional<rpc::Observation>, rpc::ReadFailure>& result)
{
    return result && !*result;
}

bool failed(
    const std::expected<std::optional<rpc::Observation>, rpc::ReadFailure>& result, rpc::Error expected)
{
    if (result) {
        return false;
    }
    const auto* error = std::get_if<rpc::Error>(&result.error());
    return error && *error == expected;
}

int reads()
{
    std::array<std::uint8_t, 3> wire{0x02, 0xc1, 0x80};
    const std::array<rpc::Query, 3> queries{
        rpc::L1Fee{wire}, rpc::L1UpperBound{quantity("0x3")}, rpc::OperatorFee{quantity("0x3")}};
    const std::array<std::string_view, 3> selectors{"49948e0e", "f1c7a58b", "275aedd2"};
    for (std::size_t i{}; i < queries.size(); ++i) {
        ScriptedTransport io;
        client::Client endpoint{io};
        auto made = rpc::ReadSession::create(
            endpoint, quantity("0x14a34"), oracle::Profile::Isthmus, block(), queries[i], controls());
        if (!made) {
            return 1;
        }
        auto& session = **made;
        wire.fill(0xff);
        if (!pending(session.advance()) || !pending(session.advance()) || io.requests.size() != 1 ||
            !io.finish(response(1, R"("0x14a34")")) || !pending(session.advance()) ||
            !io.finish(response(2, "\"" + hash(7).toHex() + "\"")) || !pending(session.advance()) ||
            !io.finish(response(3, header(hash(2))))) {
            return 2;
        }
        auto result = session.advance();
        if (!result || !*result || (**result).fee != quantity("0x7") || (**result).block.hash != hash(2) ||
            (**result).block.number != quantity("0xa") ||
            (**result).call.target.chainId != quantity("0x14a34") ||
            (**result).profile != oracle::Profile::Isthmus || session.advance() ||
            session.phase() != rpc::Phase::Complete || io.requests.size() != 3) {
            return 3;
        }
        const auto chainRequest = codec::encodeRequest({1}, "eth_chainId", "[]");
        const auto checkRequest = codec::encodeRequest({3}, "eth_getBlockByNumber", R"(["0xa",false])");
        std::string data = "0x" + std::string{selectors[i]};
        if (i == 0) {
            data +=
                std::string(62, '0') + "20" + std::string(63, '0') + "3" + "02c180" + std::string(58, '0');
        } else {
            data += std::string(63, '0') + "3";
        }
        const auto callRequest = codec::encodeRequest({2}, "eth_call",
            R"([{"to":"0x420000000000000000000000000000000000000f","data":")" + data +
                R"("},{"blockHash":")" + hash(2).toHex() + R"(","requireCanonical":true}])");
        if (!chainRequest || !callRequest || !checkRequest ||
            io.requests != std::vector<std::string>{*chainRequest, *callRequest, *checkRequest}) {
            return 4;
        }
    }
    return 0;
}

int failures()
{
    for (int mode{}; mode < 6; ++mode) {
        ScriptedTransport io;
        client::Client endpoint{io};
        auto made = rpc::ReadSession::create(endpoint, quantity("0x14a34"), oracle::Profile::Isthmus, block(),
            rpc::OperatorFee{quantity("0x1")}, controls());
        if (!made) {
            return 10;
        }
        auto& session = **made;
        if (!pending(session.advance()) || !io.finish(response(1, mode == 0   ? R"("0x1")"
                                                                  : mode == 1 ? "null"
                                                                              : R"("0x14a34")"))) {
            return 11;
        }
        auto result = session.advance();
        if (mode == 0 || mode == 1) {
            if (!failed(result, mode == 0 ? rpc::Error::ChainMismatch : rpc::Error::InvalidChainReply) ||
                io.requests.size() != 1) {
                return 12;
            }
        } else {
            if (!pending(result) ||
                !io.finish(
                    mode == 2 ? response(2, R"("0x")")
                    : mode == 3
                        ? R"({"jsonrpc":"2.0","id":"2","error":{"code":-32000,"message":"unavailable"}})"
                        : response(2, "\"" + hash(7).toHex() + "\""))) {
                return 13;
            }
            result = session.advance();
            if (mode == 2) {
                if (!failed(result, rpc::Error::InvalidFeeReply) || io.requests.size() != 2) {
                    return 14;
                }
            } else if (mode == 3) {
                if (result || !std::get_if<codec::RemoteError>(&result.error()) || io.requests.size() != 2) {
                    return 15;
                }
            } else {
                if (!pending(result) ||
                    !io.finish(response(3, mode == 4 ? header(hash(9)) : header(hash(2), "0xb")))) {
                    return 16;
                }
                result = session.advance();
                if (!failed(result, rpc::Error::NoncanonicalBlock) || io.requests.size() != 3) {
                    return 17;
                }
            }
        }
        if (session.phase() != rpc::Phase::Failed || session.advance()) {
            return 18;
        }
    }
    ScriptedTransport io;
    client::Client endpoint{io};
    const auto unavailable = rpc::ReadSession::create(endpoint, quantity("0x14a34"), oracle::Profile::Bedrock,
        block(), rpc::OperatorFee{quantity("0x1")}, controls());
    return !unavailable && io.requests.empty() ? 0 : 19;
}

int cancellation()
{
    ScriptedTransport io;
    client::Client endpoint{io};
    std::stop_source stop;
    auto made = rpc::ReadSession::create(endpoint, quantity("0x14a34"), oracle::Profile::Isthmus, block(),
        rpc::OperatorFee{quantity("0x1")}, controls(stop.get_token()));
    if (!made || !pending((*made)->advance()) || !io.finish(response(1, R"("0x14a34")"))) {
        return 20;
    }
    stop.request_stop();
    const auto result = (*made)->advance();
    if (result || !std::get_if<client::Failure>(&result.error()) || io.requests.size() != 1 ||
        (*made)->phase() != rpc::Phase::Failed) {
        return 21;
    }
    auto abandoned = rpc::ReadSession::create(endpoint, quantity("0x14a34"), oracle::Profile::Isthmus,
        block(), rpc::OperatorFee{quantity("0x1")}, controls());
    if (!abandoned || !pending((*abandoned)->advance())) {
        return 22;
    }
    abandoned->reset();
    return io.finish(response(2, R"("0x14a34")")) && io.requests.size() == 2 ? 0 : 23;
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
    if (test == "cancellation") {
        return cancellation();
    }
    return 101;
}
