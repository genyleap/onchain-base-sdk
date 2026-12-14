#include <chrono>
#include <cstdio>
#include <expected>
#include <memory>
#include <optional>
#include <print>
#include <string_view>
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

namespace {

namespace core = onchain::core;

namespace earn = onchain::base::earn;

namespace read = earn::rpc;

namespace events = onchain::evm::events;

namespace rpc = onchain::rpc::client;

namespace codec = onchain::rpc::codec;

namespace transport = onchain::transport;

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

int live()
{
    auto backend = transport::HttpsTransport::createResolved({.hostname = "mainnet.base.org"});
    if (!backend) {
        std::println(stderr, "TLS factory failure");
        return 1;
    }
    rpc::Client client{**backend};
    const auto deadline = Clock::now() + std::chrono::seconds{45};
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
    const auto expected = policy();
    auto session =
        read::VaultReadSession::create(client, expected, header->position, {.deadline = deadline});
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
                const auto* value = std::get_if<earn::VaultChainObservation>(&**result);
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
    return argc == 2 && std::string_view{argv[1]} == "--live" ? live() : 99;
}
