#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <expected>
#include <memory>
#include <optional>
#include <print>
#include <string_view>
#include <utility>
#include <thread>
#include <variant>

import onchain.core;
import onchain.base.earn;
import onchain.base.earn.rpc;
import onchain.base.finality;
import onchain.evm.events;
import onchain.evm.events.rpc;
import onchain.rpc.client;
import onchain.rpc.codec;
import onchain.transport;
import onchain.transport.https;
import onchain.transport.http;

namespace {

namespace core = onchain::core;

namespace earn = onchain::base::earn;

namespace read = earn::rpc;

namespace events = onchain::evm::events;

namespace rpc = onchain::rpc::client;

namespace codec = onchain::rpc::codec;

namespace transport = onchain::transport;

namespace http = transport::http;

using transport::Clock;

/** @brief Independently published Morpho V2 example on Base, not a Base Earn catalog ID.
 * Local UUID is solely a test policy label and is never sent to a service.
 */
auto policy() -> earn::VaultPolicy
{
    const auto vault = core::Address::fromHex("0x050ce30b927da55177a4914ec73480238bad56f0").value();
    const auto asset = core::Address::fromHex("0x833589fcd6edb6e08f4c7c32d4f71b54bda02913").value();
    return {
        "11111111-2222-4333-8444-555555555555", earn::Provider::Morpho, vault, asset, vault, 6, 18};
}

/** @brief Fixed policy from the separately published Get Vault example. */
auto servicePolicy() -> earn::VaultPolicy
{
    const auto vault = core::Address::fromHex("0x0c7bca9e3dd98396ffff130e5e03097e3701e815").value();
    const auto asset = core::Address::fromHex("0x833589fcd6edb6e08f4c7c32d4f71b54bda02913").value();
    return {
        "01a23de5-1ff9-7bbd-af0d-f534e0ea628b", earn::Provider::Morpho, vault, asset, vault, 6, 18};
}

/** @brief Fixed separate-share Upshift policy from the published Get Vault example. */
auto queuePolicy() -> earn::VaultPolicy
{
    return {
        "8d068ba8-072e-421c-b553-6cf989cefeec",
        earn::Provider::Upshift,
        core::Address::fromHex("0x2c4198361f5af870ec2be0fffe243610cde7f84b").value(),
        core::Address::fromHex("0xcb585250f852c6c6bf90434ab21a00f02833a4af").value(),
        core::Address::fromHex("0xf7cf01e5d58b3f1ba228920978c47b5b79b67bf4").value(),
        6,
        6};
}

auto fetchVault(const earn::VaultPolicy& expected, Clock::time_point deadline)
    -> std::optional<http::Response>
{
    auto backend = transport::HttpsHttpTransport::createResolved({.hostname = "api.base.org"});
    if (!backend) {
        return std::nullopt;
    }
    const auto plan = earn::ReadRequest::vault(expected);
    if (!plan) {
        return std::nullopt;
    }
    constexpr std::array fields{http::FieldView{"Accept", "application/json"}};
    auto request = http::Request::create(
        http::Method::Get,
        plan->target(),
        fields,
        {},
        {.deadline = deadline, .replyLimit = earn::maximumCatalogSize},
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
            stderr,
            "Vault HTTP transport error={}",
            static_cast<int>(observed->reply->error().code));
        return std::nullopt;
    }
    auto& reply = **observed->reply;
    if (reply.status() != 200) {
        std::println(stderr, "Vault HTTP status={}", reply.status());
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
    const auto accepted =
        client.submit(method, params, {.deadline = deadline}, [reply](rpc::Result value) noexcept {
            reply->emplace(std::move(value));
        });
    if (!accepted) {
        std::println(
            stderr, "Preflight submission rejected, category={}", accepted.error().cause.index());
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
    const auto& error = std::get<codec::RemoteError>(***reply);
    std::println(stderr, "Preflight RPC error code={}", error.code);
    return std::nullopt;
}

auto label(earn::ValueComparison state) -> std::string_view
{
    switch (state) {
    case earn::ValueComparison::Equal:
        return "equal";
    case earn::ValueComparison::Different:
        return "different";
    case earn::ValueComparison::Unavailable:
        return "unavailable";
    }
    return "invalid";
}

int live(bool comparison, bool queue = false)
{
    const auto deadline = Clock::now() + std::chrono::seconds{45};
    const auto expected = queue ? queuePolicy() : comparison ? servicePolicy() : policy();
    const auto reported = comparison ? fetchVault(expected, deadline) : std::nullopt;
    if (comparison && !reported) {
        std::println(stderr, "Get Vault response unavailable");
        return 9;
    }
    if (reported) {
        const auto detail = earn::decodeVault(reported->status(), reported->body(), expected);
        if (!detail ||
            (queue ? !detail->vault.depositsPaused || !detail->vault.withdrawalsPaused ||
                         !detail->vault.redemptionLagSeconds
                   : !detail->totalAssets || !detail->totalSupply || !detail->sharePrice)) {
            std::println(stderr, "Reported vault identity or quantity fields invalid");
            return 10;
        }
        std::println("Get Vault response identity and quantities validated");
    }
    auto backend = transport::HttpsTransport::createResolved({.hostname = "mainnet.base.org"});
    if (!backend) {
        std::println(stderr, "TLS factory failure");
        return 1;
    }
    rpc::Client client{**backend};
    const auto chain = core::UInt256::fromQuantity("0x2105").value();
    const auto identity = query(client, **backend, "eth_chainId", "[]", deadline);
    if (!identity || identity->json != R"("0x2105")") {
        return 2;
    }
    const auto reply =
        query(client, **backend, "eth_getBlockByNumber", R"(["finalized",false])", deadline);
    if (!reply) {
        return 3;
    }
    const auto header = events::rpc::decodeHeader(chain, *reply);
    if (!header || header->position.number == 0) {
        std::println(stderr, "Finalized header invalid");
        return 4;
    }
    auto session = queue ? read::VaultReadSession::createQueueComparison(
                               client,
                               reported->status(),
                               reported->body(),
                               expected,
                               header->position,
                               {.deadline = deadline})
                   : reported ? read::VaultReadSession::createComparison(
                                    client,
                                    reported->status(),
                                    reported->body(),
                                    expected,
                                    header->position,
                                    {.deadline = deadline})
                              : read::VaultReadSession::create(
                                    client, expected, header->position, {.deadline = deadline});
    if (!session) {
        std::println(stderr, "Vault plan rejected");
        return 5;
    }
    while (Clock::now() < deadline) {
        (*backend)->poll();
        if ((*backend)->idle()) {
            auto result = (*session)->advance();
            if (!result) {
                std::println(stderr, "Earn RPC failure category={}", result.error().index());
                if (const auto* remote = std::get_if<codec::RemoteError>(&result.error())) {
                    std::println(stderr, "Remote code={}", remote->code);
                }
                if (const auto* failure = std::get_if<rpc::Failure>(&result.error())) {
                    std::println(stderr, "Transport/codec category={}", failure->cause.index());
                }
                return 6;
            }
            if (*result) {
                if (queue) {
                    const auto* compared = std::get_if<earn::QueueComparison>(&**result);
                    if (!compared || compared->chain.block != header->position ||
                        compared->chain.vault != expected.vault ||
                        compared->chain.asset != expected.asset ||
                        compared->chain.share != expected.share ||
                        compared->chain.assetDecimals != expected.assetDecimals ||
                        compared->chain.shareDecimals != expected.shareDecimals ||
                        compared->depositsPaused == earn::ValueComparison::Unavailable ||
                        compared->withdrawalsPaused == earn::ValueComparison::Unavailable ||
                        compared->lagSeconds == earn::ValueComparison::Unavailable ||
                        (*session)->phase() != read::Phase::Complete || (*session)->advance()) {
                        return 13;
                    }
                    const auto& value = compared->chain;
                    std::println(
                        "Upshift chain=8453 finalizedBlock={} hash={}",
                        value.block.number,
                        value.block.hash.toHex());
                    std::println(
                        "depositsPaused={} withdrawalsPaused={} lagSeconds={}",
                        value.depositsPaused,
                        value.withdrawalsPaused,
                        value.lagSeconds.toDecimal());
                    std::println(
                        "API/chain comparison: deposits={} withdrawals={} lag={} (no common API block anchor)",
                        label(compared->depositsPaused),
                        label(compared->withdrawalsPaused),
                        label(compared->lagSeconds));
                    return 0;
                }
                const auto* compared = std::get_if<earn::VaultComparison>(&**result);
                if (comparison && !compared) {
                    return 11;
                }
                const auto* value = compared ? &compared->chain
                                             : std::get_if<earn::VaultChainObservation>(&**result);
                if (!value || value->block != header->position || value->vault != expected.vault ||
                    value->asset != expected.asset ||
                    value->assetDecimals != expected.assetDecimals ||
                    value->shareDecimals != expected.shareDecimals ||
                    (*session)->phase() != read::Phase::Complete || (*session)->advance()) {
                    return 7;
                }
                // Public block identity and aggregate read-only values, not a withdrawal quote.
                std::println(
                    "chain=8453 finalizedBlock={} hash={} vault={} asset={} assetDecimals={} shareDecimals={}",
                    value->block.number,
                    value->block.hash.toHex(),
                    value->vault.toHex(),
                    value->asset.toHex(),
                    value->assetDecimals,
                    value->shareDecimals);
                std::println(
                    "totalAssetsAtomic={} totalSupplyAtomic={} assetsPerWholeShareAtomic={}",
                    value->totalAssets.toDecimal(),
                    value->totalSupply.toDecimal(),
                    value->assetsPerWholeShare.toDecimal());
                if (compared) {
                    if (compared->totalAssets == earn::ValueComparison::Unavailable ||
                        compared->totalSupply == earn::ValueComparison::Unavailable ||
                        compared->sharePrice == earn::ValueComparison::Unavailable) {
                        return 12;
                    }
                    std::println(
                        "API/chain comparison: assets={} supply={} price={} (no common API block anchor)",
                        label(compared->totalAssets),
                        label(compared->totalSupply),
                        label(compared->sharePrice));
                }
                return 0;
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds{1});
    }
    (*backend)->cancel();
    std::println(stderr, "Read deadline exceeded");
    return 8;
}

}

int main(int argc, char** argv)
{
    if (argc != 2) {
        return 99;
    }
    const std::string_view mode{argv[1]};
    if (mode == "--queue-comparison") {
        return live(true, true);
    }
    return mode == "--live" || mode == "--comparison" ? live(mode == "--comparison") : 99;
}
