#include <charconv>
#include <chrono>
#include <cstddef>
#include <cstdio>
#include <format>
#include <memory>
#include <optional>
#include <print>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <variant>
#include <vector>

import onchain.core;
import onchain.crypto;
import onchain.crypto.keccak;
import onchain.evm.events;
import onchain.evm.events.rpc;
import onchain.rpc.client;
import onchain.rpc.codec;
import onchain.transport;
import onchain.transport.https;

namespace {

namespace core = onchain::core;

namespace events = onchain::evm::events;

namespace rpc = onchain::rpc::client;

namespace codec = onchain::rpc::codec;

namespace transport = onchain::transport;

using transport::Clock;

constexpr std::string_view registry{"0x4f15593fbf7e3491d15080e1610e7af8deba1a02"};

constexpr std::string_view implementation{"0x16617468cd2c249a85db54ee06b9f2df7771b384"};

constexpr std::string_view implementationSlot{
    "0x360894a13ba1a3210667c828492db98dca3e2076cc3735a920a3ca505d382bbc"};

auto query(
    rpc::Client& client,
    transport::HttpsTransport& backend,
    std::string_view method,
    std::string_view params,
    Clock::time_point deadline) -> std::optional<codec::Success>
{
    auto reply = std::make_shared<std::optional<rpc::Result>>();
    if (!client.submit(
            method,
            params,
            {.deadline = deadline, .replyLimit = 128 * 1024},
            [reply](rpc::Result result) noexcept {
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
        std::println(stderr, "Read failure category={}", (**reply).error().cause.index());
        return std::nullopt;
    }
    if (const auto* success = std::get_if<codec::Success>(&***reply)) {
        return *success;
    }
    std::println(stderr, "Remote error code={}", std::get<codec::RemoteError>(***reply).code);
    return std::nullopt;
}

auto codeDigest(const codec::Success& reply) -> std::optional<core::Hash256>
{
    const std::string_view json{reply.json};
    if (json.size() < 6 || json.size() > 128 * 1024 || !json.starts_with("\"0x") ||
        json.back() != '"' || (json.size() - 4) % 2 != 0) {
        return std::nullopt;
    }
    const auto data = json.substr(3, json.size() - 4);
    std::vector<std::byte> bytes;
    bytes.reserve(data.size() / 2);
    for (std::size_t offset{}; offset < data.size(); offset += 2) {
        unsigned byte{};
        const auto* start = data.data() + offset;
        const auto [end, error] = std::from_chars(start, start + 2, byte, 16);
        if (error != std::errc{} || end != start + 2 || byte > 255) {
            return std::nullopt;
        }
        bytes.push_back(static_cast<std::byte>(byte));
    }
    const onchain::crypto::EthashKeccak keccak;
    const auto hash = keccak.digest(bytes);
    return hash ? std::optional{*hash} : std::nullopt;
}

int live()
{
    auto backend = transport::HttpsTransport::createResolved({.hostname = "sepolia.base.org"});
    if (!backend) {
        return 1;
    }
    rpc::Client client{**backend};
    const auto deadline = Clock::now() + std::chrono::seconds{45};
    const auto chain = core::UInt256::fromDecimal("84532").value();
    const auto identity = query(client, **backend, "eth_chainId", "[]", deadline);
    if (!identity || identity->json != R"("0x14a34")") {
        return 2;
    }
    const auto initial =
        query(client, **backend, "eth_getBlockByNumber", R"(["finalized",false])", deadline);
    if (!initial) {
        return 3;
    }
    const auto header = events::rpc::decodeHeader(chain, *initial);
    if (!header || header->position.number == 0) {
        return 4;
    }
    const auto pinned = std::format(
        R"({{"blockHash":"{}","requireCanonical":true}})", header->position.hash.toHex());
    const auto linkage = query(
        client,
        **backend,
        "eth_getStorageAt",
        std::format(R"(["{}","{}",{}])", registry, implementationSlot, pinned),
        deadline);
    const auto expected = std::format("\"0x{}{}\"", std::string(24, '0'), implementation.substr(2));
    if (!linkage || linkage->json != expected) {
        std::println(stderr, "Published implementation association not confirmed");
        return 5;
    }
    const auto proxyCode = query(
        client, **backend, "eth_getCode", std::format(R"(["{}",{}])", registry, pinned), deadline);
    const auto proxyHash = proxyCode ? codeDigest(*proxyCode) : std::nullopt;
    if (!proxyHash) {
        return 6;
    }
    const auto implementationCode = query(
        client,
        **backend,
        "eth_getCode",
        std::format(R"(["{}",{}])", implementation, pinned),
        deadline);
    const auto implementationHash =
        implementationCode ? codeDigest(*implementationCode) : std::nullopt;
    if (!implementationHash || *implementationHash == *proxyHash) {
        return 7;
    }
    const auto height = core::UInt256::fromDecimal(std::to_string(header->position.number)).value();
    const auto last = query(
        client,
        **backend,
        "eth_getBlockByNumber",
        std::format(R"(["{}",false])", height.toQuantity()),
        deadline);
    if (!last) {
        return 8;
    }
    const auto checked = events::rpc::decodeHeader(chain, *last);
    if (!checked || checked->position != header->position ||
        checked->parentHash != header->parentHash) {
        return 8;
    }
    std::println(
        "Published registry implementation association observed; chain=84532 block={} hash={}",
        header->position.number,
        header->position.hash.toHex());
    std::println(
        "Observed runtime Keccak-256: registry={} implementation={}",
        proxyHash->toHex(),
        implementationHash->toHex());
    return 0;
}

}

int main(int argc, char** argv)
{
    return argc == 2 && std::string_view{argv[1]} == "--live" ? live() : 99;
}
