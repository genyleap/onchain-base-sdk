#include <chrono>
#include <cstdint>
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
import onchain.evm.events;
import onchain.evm.events.rpc;
import onchain.base.finality;
import onchain.base.finality.rpc;
import onchain.rpc.client;
import onchain.rpc.codec;
import onchain.transport;
import onchain.transport.https;

namespace {

namespace finality = onchain::base::finality;
namespace read = finality::rpc;
namespace events = onchain::evm::events;
namespace rpc = onchain::rpc::client;
namespace codec = onchain::rpc::codec;
namespace transport = onchain::transport;
using onchain::core::Hash256;
using onchain::core::UInt256;
using transport::Clock;

auto chain() -> UInt256
{
    return UInt256::fromQuantity("0x14a34").value();
}

auto query(rpc::Client& client, transport::HttpsTransport& backend, std::string_view method,
    std::string_view params, Clock::time_point deadline) -> std::optional<codec::Success>
{
    auto reply = std::make_shared<std::optional<rpc::Result>>();
    if (!client.submit(method, params, {.deadline = deadline}, [reply](rpc::Result result) noexcept {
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
        return std::nullopt;
    }
    if (const auto* success = std::get_if<codec::Success>(&***reply)) {
        return *success;
    }
    return std::nullopt;
}

auto observe(rpc::Client& client, transport::HttpsTransport& backend, const events::BlockPosition& candidate,
    Clock::time_point deadline) -> std::optional<read::Observation>
{
    read::ReadSession session{client, candidate, {.deadline = deadline}};
    while (Clock::now() < deadline) {
        backend.poll();
        if (backend.idle()) {
            auto result = session.advance();
            if (!result) {
                std::println(stderr, "finality failure category={}", result.error().index());
                if (const auto* remote = std::get_if<codec::RemoteError>(&result.error())) {
                    std::println(stderr, "remote code={} message={}", remote->code, remote->message);
                }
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

auto different(const events::BlockPosition& block) -> events::BlockPosition
{
    auto bytes = block.hash.bytes();
    bytes.front() ^= 0x80u;
    if (Hash256{bytes} == Hash256{Hash256::Bytes{}}) {
        bytes.back() = 1;
    }
    return {block.chainId, block.number, Hash256{bytes}};
}

int offline()
{
    Hash256::Bytes bytes{};
    bytes.back() = 1;
    const events::BlockPosition block{chain(), 1, Hash256{bytes}};
    const finality::Heads heads{block, block, block};
    return finality::classify(heads, block) == finality::Status::Finalized &&
                   finality::classify(heads, different(block)) == finality::Status::Noncanonical
               ? 0
               : 1;
}

int live()
{
    auto backend = transport::HttpsTransport::createResolved({.hostname = "sepolia.base.org"});
    if (!backend) {
        return 2;
    }
    rpc::Client client{**backend};
    const auto deadline = Clock::now() + std::chrono::seconds{85};
    const auto identity = query(client, **backend, "eth_chainId", "[]", deadline);
    if (!identity || identity->json != R"("0x14a34")") {
        return 3;
    }
    const auto reply = query(client, **backend, "eth_getBlockByNumber", R"(["finalized",false])", deadline);
    if (!reply) {
        return 4;
    }
    const auto head = events::rpc::decodeHeader(chain(), *reply);
    if (!head || head->position.number == 0) {
        return 5;
    }
    const events::BlockPosition historical{chain(), head->position.number - 1, head->parentHash};
    const auto canonical = observe(client, **backend, historical, deadline);
    if (!canonical || canonical->status != finality::Status::Finalized ||
        canonical->candidate != historical || canonical->canonicalAtHeight != historical) {
        return 6;
    }
    const auto mismatch = different(historical);
    const auto conflicting = observe(client, **backend, mismatch, deadline);
    if (!conflicting || conflicting->status != finality::Status::Noncanonical ||
        conflicting->candidate != mismatch || conflicting->canonicalAtHeight != historical) {
        return 7;
    }
    std::println(
        "chain=84532 historical={} hash={} finalized={} safe={} unsafe={} status=Finalized syntheticMismatch=Noncanonical",
        historical.number, historical.hash.toHex(), canonical->heads.finalized.number,
        canonical->heads.safe.number, canonical->heads.unsafe.number);
    std::println("finalizedHash={} safeHash={} unsafeHash={}", canonical->heads.finalized.hash.toHex(),
        canonical->heads.safe.hash.toHex(), canonical->heads.unsafe.hash.toHex());
    return 0;
}

}

int main(int argc, char** argv)
{
    if (argc == 2 && std::string_view{argv[1]} == "--offline") {
        return offline();
    }
    if (argc == 2 && std::string_view{argv[1]} == "--live") {
        return live();
    }
    return 100;
}
