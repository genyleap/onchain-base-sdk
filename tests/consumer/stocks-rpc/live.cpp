#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <expected>
#include <memory>
#include <optional>
#include <print>
#include <string_view>
#include <thread>
#include <utility>
#include <variant>

import onchain.core;
import onchain.base.stocks;
import onchain.base.stocks.rpc;
import onchain.evm.events;
import onchain.evm.events.rpc;
import onchain.rpc.client;
import onchain.rpc.codec;
import onchain.transport;
import onchain.transport.http;
import onchain.transport.https;

namespace {

namespace core = onchain::core;

namespace stocks = onchain::base::stocks;

namespace read = stocks::rpc;

namespace events = onchain::evm::events;

namespace rpc = onchain::rpc::client;

namespace codec = onchain::rpc::codec;

namespace transport = onchain::transport;

namespace http = transport::http;

using transport::Clock;

/** @brief Fixed public AAPLc identity and independently published B20 precision. */
auto policy() -> stocks::SupplyReadPolicy
{
    return {
        {core::UInt256::fromDecimal("8453").value(),
         core::Address::fromHex("0xb200000000000000000000c2e324d24d7eecd1fb").value()},
        8};
}

auto fetchSupply(const stocks::SupplyReadPolicy& expected, Clock::time_point deadline)
    -> std::optional<http::Response>
{
    auto backend = transport::HttpsHttpTransport::createResolved({.hostname = "api.coinbase.com"});
    const auto plan = stocks::ReadRequest::supply(expected.token);
    if (!backend || !plan) {
        return std::nullopt;
    }
    constexpr std::array fields{http::FieldView{"Accept", "application/json"}};
    auto request = http::Request::create(
        http::Method::Get,
        plan->target(),
        fields,
        {},
        {.deadline = deadline, .replyLimit = stocks::maximumCatalogSize},
        Clock::now());
    if (!request) {
        return std::nullopt;
    }

    struct Pending final {
        std::optional<http::Result> reply;
        unsigned calls{};
    };

    auto observed = std::make_shared<Pending>();
    if (!(*backend)->submit(std::move(*request), [observed](http::Result result) noexcept {
            ++observed->calls;
            observed->reply.emplace(std::move(result));
        })) {
        return std::nullopt;
    }
    while (Clock::now() < deadline && (!observed->reply || !(*backend)->idle())) {
        (*backend)->poll();
        std::this_thread::sleep_for(std::chrono::milliseconds{1});
    }
    if (!observed->reply || observed->calls != 1 || !(*backend)->idle()) {
        (*backend)->cancel();
        return std::nullopt;
    }
    if (!*observed->reply) {
        std::println(
            stderr, "Supply HTTP failure={}", static_cast<int>(observed->reply->error().code));
        return std::nullopt;
    }
    auto& reply = **observed->reply;
    if (reply.status() != 200) {
        std::println(stderr, "Supply HTTP status={}", reply.status());
        return std::nullopt;
    }
    const auto equalAscii = [](std::string_view a, std::string_view b) {
        const auto lower = [](char c) {
            return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c;
        };
        return std::ranges::equal(a, b, [&](char x, char y) {
            return lower(x) == lower(y);
        });
    };
    unsigned media{};
    for (const auto& field : reply.fields()) {
        if (equalAscii(field.name, "content-type")) {
            ++media;
            if (!equalAscii(field.value, "application/json") &&
                !equalAscii(field.value, "application/json; charset=utf-8")) {
                return std::nullopt;
            }
        }
    }
    if (media != 1) {
        return std::nullopt;
    }
    return std::move(reply);
}

auto query(
    rpc::Client& client,
    transport::HttpsTransport& backend,
    std::string_view method,
    std::string_view params,
    Clock::time_point deadline) -> std::optional<codec::Success>
{
    auto reply = std::make_shared<std::optional<rpc::Result>>();
    if (!client.submit(
            method, params, {.deadline = deadline}, [reply](rpc::Result result) noexcept {
                reply->emplace(std::move(result));
            })) {
        return std::nullopt;
    }
    while (Clock::now() < deadline && (!*reply || !backend.idle())) {
        backend.poll();
        std::this_thread::sleep_for(std::chrono::milliseconds{1});
    }
    if (!*reply || !backend.idle()) {
        backend.cancel();
        return std::nullopt;
    }
    if (!**reply) {
        std::println(stderr, "Preflight failure category={}", (**reply).error().cause.index());
        return std::nullopt;
    }
    if (const auto* success = std::get_if<codec::Success>(&***reply)) {
        return *success;
    }
    std::println(stderr, "Preflight remote code={}", std::get<codec::RemoteError>(***reply).code);
    return std::nullopt;
}

int live()
{
    const auto expected = policy();
    const auto deadline = Clock::now() + std::chrono::seconds{45};
    const auto reported = fetchSupply(expected, deadline);
    if (!reported) {
        return 1;
    }
    const auto decoded =
        stocks::decodeTotalSupply(reported->status(), reported->body(), expected.token);
    if (!decoded) {
        return 2;
    }
    const auto atomic = stocks::toAtomicSupply(*decoded, expected.decimals);
    if (!atomic) {
        std::println(
            stderr,
            "Exact normalized-to-atomic conversion rejected: {}",
            static_cast<int>(atomic.error()));
        return 3;
    }
    auto backend = transport::HttpsTransport::createResolved({.hostname = "mainnet.base.org"});
    if (!backend) {
        return 4;
    }
    rpc::Client client{**backend};
    const auto identity = query(client, **backend, "eth_chainId", "[]", deadline);
    if (!identity || identity->json != R"("0x2105")") {
        return 5;
    }
    const auto reply =
        query(client, **backend, "eth_getBlockByNumber", R"(["finalized",false])", deadline);
    if (!reply) {
        return 6;
    }
    const auto header = events::rpc::decodeHeader(expected.token.chainId, *reply);
    if (!header || header->position.number == 0) {
        return 7;
    }
    auto session = read::SupplyReadSession::createComparison(
        client,
        reported->status(),
        reported->body(),
        expected,
        header->position,
        {.deadline = deadline});
    if (!session) {
        std::println(stderr, "Supply comparison preparation failure={}", session.error().index());
        return 8;
    }
    while (Clock::now() < deadline) {
        (*backend)->poll();
        if ((*backend)->idle()) {
            auto result = (*session)->advance();
            if (!result) {
                std::println(stderr, "Stocks RPC failure category={}", result.error().index());
                if (const auto* remote = std::get_if<codec::RemoteError>(&result.error())) {
                    std::println(stderr, "Remote code={}", remote->code);
                }
                return 9;
            }
            if (*result) {
                const auto* value = std::get_if<stocks::SupplyComparison>(&**result);
                if (!value || value->chain.block != header->position ||
                    value->chain.token.contract != expected.token.contract ||
                    value->chain.token.chainId != expected.token.chainId ||
                    value->chain.decimals != expected.decimals ||
                    value->reportedAtomic != *atomic ||
                    value->equal != (*atomic == value->chain.totalSupply) ||
                    (*session)->phase() != read::Phase::Complete || (*session)->advance()) {
                    return 10;
                }
                std::println(
                    "AAPLc chain=8453 finalizedBlock={} hash={} decimals={}",
                    header->position.number,
                    header->position.hash.toHex(),
                    value->chain.decimals);
                std::println(
                    "reportedAtomic={} chainAtomic={} comparison={} (no common API block anchor)",
                    value->reportedAtomic.toDecimal(),
                    value->chain.totalSupply.toDecimal(),
                    value->equal ? "equal" : "different");
                return 0;
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds{1});
    }
    (*backend)->cancel();
    return 11;
}

}

int main(int argc, char** argv)
{
    return argc == 2 && std::string_view{argv[1]} == "--live" ? live() : 99;
}
