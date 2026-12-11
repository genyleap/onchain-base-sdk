#include <chrono>
#include <cstddef>
#include <cstdio>
#include <expected>
#include <memory>
#include <optional>
#include <print>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <variant>

import onchain.core;
import onchain.rpc.client;
import onchain.rpc.codec;
import onchain.transport;
import onchain.transport.https;

namespace {

namespace rpc = onchain::rpc::client;

namespace codec = onchain::rpc::codec;

namespace transport = onchain::transport;

using onchain::core::Address;

using onchain::core::UInt256;

using transport::Clock;

constexpr std::string_view hostname{"sepolia.base.org"};

constexpr std::string_view account{"0x0000000000000000000000000000000000000000"};

constexpr std::string_view chainId{"0x14a34"};

enum class SmokeError {
    Factory,
    Submission,
    Completion,
    Remote,
    Quantity,
    ChainMismatch,
    Address,
    Drain
};

struct Snapshot final {
    UInt256 chain;
    UInt256 balance;
};

/** @brief Extract an exact quantity from the codec's normalized JSON string. */
auto quantity(const codec::Reply& reply) -> std::expected<UInt256, SmokeError>
{
    const auto* success = std::get_if<codec::Success>(&reply);
    if (!success) {
        return std::unexpected{SmokeError::Remote};
    }
    const std::string_view json{success->json};
    if (json.size() < 2 || json.front() != '"' || json.back() != '"') {
        return std::unexpected{SmokeError::Quantity};
    }
    const auto value = UInt256::fromQuantity(json.substr(1, json.size() - 2));
    if (!value) {
        return std::unexpected{SmokeError::Quantity};
    }
    return *value;
}

auto readSnapshot(auto&& query) -> std::expected<Snapshot, SmokeError>
{
    const auto expected = UInt256::fromQuantity(chainId);
    const auto address = Address::fromHex(account);
    if (!expected || !address) {
        return std::unexpected{SmokeError::Address};
    }
    const auto chain = query("eth_chainId", "[]");
    if (!chain) {
        return std::unexpected{chain.error()};
    }
    if (*chain != *expected) {
        return std::unexpected{SmokeError::ChainMismatch};
    }
    const auto params = "[\"" + address->toHex() + "\",\"latest\"]";
    const auto balance = query("eth_getBalance", params);
    if (!balance) {
        return std::unexpected{balance.error()};
    }
    return Snapshot{*chain, *balance};
}

struct Observation final {
    std::optional<rpc::Result> reply{};
};

int live()
{
    auto backend = transport::HttpsTransport::createResolved({.hostname = std::string{hostname}});
    if (!backend) {
        std::println(stderr, "Factory rejected: {}", static_cast<int>(backend.error()));
        return 2;
    }
    rpc::Client client{**backend};
    const auto query = [&](std::string_view method,
                           std::string_view params) -> std::expected<UInt256, SmokeError> {
        auto observation = std::make_shared<Observation>();
        const auto deadline = Clock::now() + std::chrono::seconds{15};
        const auto accepted = client.submit(
            method,
            params,
            {.deadline = deadline, .replyLimit = 4096},
            [observation](rpc::Result result) noexcept {
                observation->reply.emplace(std::move(result));
            });
        if (!accepted) {
            std::println(stderr, "{} submission rejected", method);
            return std::unexpected{SmokeError::Submission};
        }
        const auto drain = deadline + std::chrono::seconds{2};
        while (Clock::now() < drain && (!observation->reply || !(*backend)->idle())) {
            (*backend)->poll();
            std::this_thread::sleep_for(std::chrono::milliseconds{1});
        }
        if (!observation->reply || !(*backend)->idle()) {
            (*backend)->cancel();
            return std::unexpected{SmokeError::Drain};
        }
        if (!*observation->reply) {
            const auto& failure = observation->reply->error();
            std::visit(
                [&](auto cause) {
                    std::println(
                        stderr,
                        "{} failure: category={} code={} delivery={}",
                        method,
                        failure.cause.index(),
                        static_cast<int>(cause),
                        static_cast<int>(failure.delivery));
                },
                failure.cause);
            return std::unexpected{SmokeError::Completion};
        }
        return quantity(**observation->reply);
    };
    const auto snapshot = readSnapshot(query);
    if (!snapshot) {
        std::println(stderr, "Base Sepolia smoke failed: {}", static_cast<int>(snapshot.error()));
        return 3;
    }
    std::println(
        "endpoint=https://{} chainId={} address={} block=latest balanceWei={}",
        hostname,
        snapshot->chain.toQuantity(),
        account,
        snapshot->balance.toQuantity());
    return 0;
}

int offline()
{
    for (const std::string_view invalid : {"null", "1", "\"0x00\"", "\"0x\"", "\"0xgg\""}) {
        if (quantity(codec::Success{std::string{invalid}})) {
            return 10;
        }
    }
    if (quantity(codec::RemoteError{})) {
        return 11;
    }
    std::size_t calls{};
    const auto mismatch = readSnapshot([&](std::string_view, std::string_view) {
        ++calls;
        return quantity(codec::Success{"\"0x2105\""});
    });
    if (mismatch || mismatch.error() != SmokeError::ChainMismatch || calls != 1) {
        return 12;
    }
    calls = 0;
    const auto result = readSnapshot(
        [&](std::string_view method,
            std::string_view params) -> std::expected<UInt256, SmokeError> {
            ++calls;
            if (calls == 1 && method == "eth_chainId" && params == "[]") {
                return quantity(codec::Success{"\"0x14a34\""});
            }
            if (calls == 2 && method == "eth_getBalance" &&
                params == R"(["0x0000000000000000000000000000000000000000","latest"])") {
                return quantity(codec::Success{"\"0x20000000000001\""});
            }
            return std::unexpected{SmokeError::Submission};
        });
    return result && calls == 2 && result->balance.toQuantity() == "0x20000000000001" ? 0 : 13;
}

}

int main(int argc, char** argv)
{
    if (argc == 2 && std::string_view{argv[1]} == "--live") {
        return live();
    }
    if (argc == 2 && std::string_view{argv[1]} == "--offline") {
        return offline();
    }
    return 1;
}
