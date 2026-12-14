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
import onchain.crypto;
import onchain.crypto.keccak;
import onchain.evm.contract;
import onchain.evm.events;
import onchain.evm.events.rpc;
import onchain.identity.basenames;
import onchain.identity.basenames.resolver.rpc;
import onchain.rpc.client;
import onchain.rpc.codec;
import onchain.transport;
import onchain.transport.https;

namespace {

namespace core = onchain::core;

namespace names = onchain::identity::basenames;

namespace read = names::resolver::rpc;

namespace contract = onchain::evm::contract;

namespace events = onchain::evm::events;

namespace rpc = onchain::rpc::client;

namespace codec = onchain::rpc::codec;

namespace transport = onchain::transport;

using transport::Clock;

constexpr std::string_view sample{"jesse.base.eth"};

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
    std::println(
        stderr, "Preflight RPC error code={}", std::get<codec::RemoteError>(***reply).code);
    return std::nullopt;
}

template <class Session, class Observation>
auto finish(Session& session, transport::HttpsTransport& backend, Clock::time_point deadline)
    -> std::optional<Observation>
{
    while (Clock::now() < deadline) {
        backend.poll();
        if (backend.idle()) {
            auto result = session.advance();
            if (!result) {
                std::println(stderr, "Read failure category={}", result.error().index());
                return std::nullopt;
            }
            if (*result) {
                return std::move(**result);
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds{1});
    }
    backend.cancel();
    return std::nullopt;
}

auto observe(
    rpc::Client& client,
    transport::HttpsTransport& backend,
    contract::Target target,
    const core::Hash256& node,
    read::Method method,
    read::Block block,
    Clock::time_point deadline) -> std::optional<read::Observation>
{
    auto session =
        read::ReadSession::create(client, target, node, method, block, {.deadline = deadline});
    if (!session) {
        std::println(stderr, "Read preparation failure category={}", session.error().index());
        return std::nullopt;
    }
    auto value = finish<read::ReadSession, read::Observation>(**session, backend, deadline);
    if (!value || (*session)->phase() != read::Phase::Complete || (*session)->advance()) {
        return std::nullopt;
    }
    return value;
}

int live()
{
    const auto chain = core::UInt256::fromDecimal("8453").value();
    const contract::Target registry{
        chain, core::Address::fromHex("0xb94704422c2a1e396835a571837aa5ae53285a95").value()};
    const contract::Target registrar{
        chain, core::Address::fromHex("0x0000000000d8e504002cc26e3ec46d81971c1664").value()};
    const auto oldResolver =
        core::Address::fromHex("0xc6d566a56a1aff6508b41f6c90ff131615583bcd").value();
    const auto proxy = core::Address::fromHex("0x426fa03fb86e510d0dd9f70335cf102a98b10875").value();
    const onchain::crypto::EthashKeccak keccak;
    const auto node = names::nameHash(sample, keccak);
    auto backend = transport::HttpsTransport::createResolved({.hostname = "mainnet.base.org"});
    if (!node || !backend) {
        return 1;
    }
    rpc::Client client{**backend};
    const auto deadline = Clock::now() + std::chrono::seconds{60};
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
        return 4;
    }
    const auto height = core::UInt256::fromDecimal(std::to_string(header->position.number)).value();
    const read::Block block{height, header->position.hash};
    const auto discovered = observe(
        client, **backend, registry, *node, read::Method::RegistryResolver, block, deadline);
    const auto* resolver =
        discovered ? std::get_if<read::RegistryRecord>(&discovered->record) : nullptr;
    if (!resolver || !resolver->address ||
        (*resolver->address != oldResolver && *resolver->address != proxy)) {
        std::println(stderr, "No resolver matching published deployment");
        return 5;
    }
    const auto forward = observe(
        client,
        **backend,
        {chain, *resolver->address},
        *node,
        read::Method::ForwardAddress,
        block,
        deadline);
    const auto* record = forward ? std::get_if<read::AddressRecord>(&forward->record) : nullptr;
    if (!record || !record->address) {
        std::println(stderr, "No native Base address record");
        return 6;
    }
    std::println(
        "Native forward resolution passed; finalizedBlock={} resolver={}",
        header->position.number,
        resolver->address->toHex());
    auto session = read::RegistrarPrimaryNameSession::create(
        client,
        registrar,
        registry,
        *record->address,
        block,
        {.deadline = deadline},
        read::AsciiNameProfile::Alphanumeric,
        keccak);
    if (!session) {
        return 7;
    }
    const auto confirmed = finish<read::RegistrarPrimaryNameSession, read::RegistrarPrimaryName>(
        **session, **backend, deadline);
    if (!confirmed || confirmed->primary.name != sample ||
        confirmed->primary.account != *record->address ||
        confirmed->primary.block.hash != block.hash ||
        confirmed->primary.block.number != block.number ||
        confirmed->primary.registry.address != registry.address ||
        confirmed->registrar.address != registrar.address ||
        (*session)->phase() != read::PrimaryReadPhase::Complete || (*session)->advance()) {
        std::println(stderr, "Primary record not confirmed");
        return 8;
    }
    // No account address or identity ownership claim is logged.
    std::println(
        "Same-block registrar/forward correlation passed; chain=8453 block={} hash={}",
        header->position.number,
        block.hash.toHex());
    return 0;
}

}

int main(int argc, char** argv)
{
    return argc == 2 && std::string_view{argv[1]} == "--live" ? live() : 99;
}
