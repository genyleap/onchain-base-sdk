#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <variant>
#include <vector>

#include "support/https_fixture.hpp"

import onchain.core;
import onchain.evm.account.bundler;
import onchain.evm.account.operation;
import onchain.rpc.client;
import onchain.rpc.codec;
import onchain.transport;
import onchain.transport.https;

namespace {

namespace core = onchain::core;
namespace bundler = onchain::evm::account::bundler;
namespace operation = onchain::evm::account::operation;
namespace rpc = onchain::rpc::client;

namespace codec = onchain::rpc::codec;

namespace transport = onchain::transport;

using onchain::test::https::Fixture;

using transport::Clock;

using transport::Delivery;

using transport::HttpsTransport;

struct Observation final {
    std::size_t calls{};
    std::optional<rpc::Result> result{};

    [[nodiscard]] rpc::Completion callback()
    {
        return [this](rpc::Result reply) noexcept {
            ++calls;
            result.emplace(std::move(reply));
        };
    }
};

std::string wire(std::string_view body)
{
    return "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nContent-Length: " +
           std::to_string(body.size()) + "\r\n\r\n" + std::string{body};
}

template <typename E>
bool failed(const Observation& observation, E error, Delivery delivery)
{
    return observation.calls == 1 && observation.result && !*observation.result &&
           observation.result->error().delivery == delivery &&
           std::holds_alternative<E>(observation.result->error().cause) &&
           std::get<E>(observation.result->error().cause) == error;
}

auto exchangeRequest(Fixture& server, Observation& observation, codec::RequestId id,
    std::string_view method, std::string_view params, std::string_view expectedBody,
    bool cancel = false) -> bool
{
    if (!server.good) {
        return false;
    }
    auto backend = HttpsTransport::create(
        {.address = "127.0.0.1",
         .hostname = "localhost",
         .target = "/rpc",
         .port = server.port(),
         .caFile = server.publicCertificate.string()});
    if (!backend || !(*backend)->matchesEndpoint("localhost", server.port(), "/rpc") ||
        (*backend)->matchesEndpoint("localhost", server.port(), "/unapproved") ||
        (*backend)->matchesEndpoint("wrong.invalid", server.port(), "/rpc")) {
        return false;
    }
    rpc::Client client{**backend, id};
    const auto accepted = client.submit(
        method,
        params,
        {.deadline = Clock::now() + std::chrono::seconds{5}},
        observation.callback());
    if (!accepted || accepted->value != id.value || observation.calls != 0) {
        return false;
    }
    const auto end = Clock::now() + std::chrono::seconds{3};
    while (Clock::now() < end && observation.calls == 0) {
        (*backend)->poll();
        server.poll();
        if (cancel && server.read) {
            (*backend)->cancel();
        }
        std::this_thread::sleep_for(std::chrono::milliseconds{1});
    }
    (*backend)->poll();
    return observation.calls == 1 && (*backend)->idle() && server.read &&
           server.request.get().body() == expectedBody;
}

auto exchange(Fixture& server, Observation& observation, bool cancel = false) -> bool
{
    return exchangeRequest(server, observation, {1}, "eth_chainId", "[]",
        R"({"jsonrpc":"2.0","id":"1","method":"eth_chainId","params":[]})", cancel);
}

auto sponsorExchange(const bundler::SponsorRequest& request, codec::RequestId id,
    std::string_view body, const std::filesystem::path& certificate, Observation& observed)
    -> bool
{
    const auto expected = codec::encodeRequest(id, request.method, request.params);
    if (!expected) {
        return false;
    }
    Fixture server{wire(body), certificate};
    return exchangeRequest(server, observed, id, request.method, request.params, *expected);
}

auto sponsorship(const std::filesystem::path& certificate) -> int
{
    const auto sender = core::Address::fromHex("0x0303030303030303030303030303030303030303").value();
    const auto entryPoint =
        core::Address::fromHex("0x0202020202020202020202020202020202020202").value();
    const auto paymaster =
        core::Address::fromHex("0x0404040404040404040404040404040404040404").value();
    const auto quantity = [](std::string_view value) {
        return core::UInt256::fromQuantity(value).value();
    };
    constexpr std::array<std::uint8_t, 3> callData{0x12, 0x00, 0xab};
    constexpr std::string_view context{R"({"policyId":"loopback-fixture"})"};
    const operation::PackedOperation input{sender, quantity("0x7"), {}, callData,
        quantity("0x100"), quantity("0x200"), quantity("0x300"), quantity("0x1"),
        quantity("0x2"), {}};
    constexpr std::array versions{
        bundler::Version::V07, bundler::Version::V08, bundler::Version::V09};
    // Each exchange uses a separate trusted test certificate and loopback endpoint.
    // No remote service, real sponsor, account signature or transaction submission.
    for (const auto version : versions) {
        const bundler::Domain domain{quantity("0x2105"), entryPoint, version};
        const auto stub = bundler::sponsorRequest(
            domain, input, bundler::SponsorStage::Stub, paymaster, context);
        if (!stub) {
            return 7;
        }
        const auto stubBody = R"({"jsonrpc":"2.0","id":"1","result":{"paymaster":")" +
            paymaster.toHex() +
            R"(","paymasterData":"0x00ab","paymasterVerificationGasLimit":"0x11","paymasterPostOpGasLimit":"0x22"}})";
        Observation stubObservation{};
        if (!sponsorExchange(*stub, {1}, stubBody, certificate, stubObservation) ||
            !stubObservation.result || !*stubObservation.result) {
            return 8;
        }
        const auto* stubResult = std::get_if<codec::Success>(&**stubObservation.result);
        if (!stubResult) {
            return 9;
        }
        const auto applied = bundler::applySponsorResponse(domain, input, *stub, *stubResult, context);
        constexpr std::array<std::uint8_t, 2> stubBytes{0x00, 0xab};
        const auto expectedStub = operation::packPaymaster(
            paymaster, quantity("0x11"), quantity("0x22"), stubBytes);
        if (!applied || !expectedStub || *applied != *expectedStub) {
            return 10;
        }
        auto sponsored = input;
        sponsored.paymasterAndData = *applied;
        const auto final = bundler::sponsorRequest(
            domain, sponsored, bundler::SponsorStage::Final, paymaster, context);
        if (!final) {
            return 11;
        }
        const auto finalBody = R"({"jsonrpc":"2.0","id":"2","result":{"paymaster":")" +
            paymaster.toHex() + R"(","paymasterData":"0x1234"}})";
        Observation finalObservation{};
        if (!sponsorExchange(*final, {2}, finalBody, certificate, finalObservation) ||
            !finalObservation.result || !*finalObservation.result) {
            return 12;
        }
        const auto* finalResult = std::get_if<codec::Success>(&**finalObservation.result);
        if (!finalResult) {
            return 13;
        }
        const auto finalData = bundler::applySponsorResponse(
            domain, sponsored, *final, *finalResult, context);
        constexpr std::array<std::uint8_t, 2> finalBytes{0x12, 0x34};
        const auto expectedFinal = operation::packPaymaster(
            paymaster, quantity("0x11"), quantity("0x22"), finalBytes);
        if (!finalData || !expectedFinal || *finalData != *expectedFinal) {
            return 14;
        }
        Observation mismatch{};
        if (!sponsorExchange(*final, {3}, finalBody, certificate, mismatch) ||
            !failed(mismatch, codec::Error::CorrelationMismatch, Delivery::ReplyReceived)) {
            return 15;
        }
        const auto wrongBody =
            R"({"jsonrpc":"2.0","id":"4","result":{"paymaster":"0x0505050505050505050505050505050505050505","paymasterData":"0x1234"}})";
        Observation wrongSponsor{};
        if (!sponsorExchange(*final, {4}, wrongBody, certificate, wrongSponsor) ||
            !wrongSponsor.result || !*wrongSponsor.result) {
            return 16;
        }
        const auto* wrongResult = std::get_if<codec::Success>(&**wrongSponsor.result);
        if (!wrongResult) {
            return 17;
        }
        const auto rejected = bundler::applySponsorResponse(
            domain, sponsored, *final, *wrongResult, context);
        if (rejected || rejected.error() != bundler::Failure{bundler::Error::SponsorMismatch}) {
            return 18;
        }
    }
    return 0;
}

}

int main(int argc, char** argv)
{
    if (argc != 3) {
        return 1;
    }
    const std::string_view test{argv[1]};
    const std::filesystem::path certificate{argv[2]};
    Observation observation{};
    if (test == "sponsorship") {
        return sponsorship(certificate);
    }
    if (test == "success") {
        // Mock Base Sepolia response, not a live network identity assertion.
        Fixture server{wire(R"({"jsonrpc":"2.0","id":"1","result":"0x14a34"})"), certificate};
        return exchange(server, observation) && observation.result && *observation.result &&
                       std::holds_alternative<codec::Success>(**observation.result) &&
                       std::get<codec::Success>(**observation.result).json == R"("0x14a34")"
                   ? 0
                   : 2;
    }
    if (test == "remote-error") {
        Fixture server{
            wire(R"({"jsonrpc":"2.0","id":"1","error":{"code":-32601,"message":"Missing"}})"),
            certificate};
        return exchange(server, observation) && observation.result && *observation.result &&
                       std::holds_alternative<codec::RemoteError>(**observation.result) &&
                       std::get<codec::RemoteError>(**observation.result).code == -32601
                   ? 0
                   : 3;
    }
    if (test == "correlation") {
        Fixture server{wire(R"({"jsonrpc":"2.0","id":"2","result":null})"), certificate};
        return exchange(server, observation) &&
                       failed(
                           observation, codec::Error::CorrelationMismatch, Delivery::ReplyReceived)
                   ? 0
                   : 4;
    }
    if (test == "cancel") {
        Fixture server{"", certificate};
        return exchange(server, observation, true) &&
                       failed(observation, transport::Error::Cancelled, Delivery::Unknown)
                   ? 0
                   : 5;
    }
    if (test == "rate-limit") {
        Fixture server{
            "HTTP/1.1 429 Too Many Requests\r\nContent-Length: 4\r\n\r\nnull", certificate};
        return exchange(server, observation) &&
                       failed(observation, transport::Error::RateLimited, Delivery::ReplyReceived)
                   ? 0
                   : 6;
    }
    return 1;
}
