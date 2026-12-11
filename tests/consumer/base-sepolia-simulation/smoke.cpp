#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <expected>
#include <limits>
#include <memory>
#include <optional>
#include <print>
#include <span>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <variant>
#include <vector>

#include <boost/json/parse.hpp>
#include <boost/json/value.hpp>

import onchain.core;
import onchain.crypto.keccak;
import onchain.evm.transaction;
import onchain.evm.transaction.signing;
import onchain.evm.transaction.rpc;
import onchain.rpc.client;
import onchain.rpc.codec;
import onchain.transport;
import onchain.transport.https;

namespace {

namespace tx = onchain::evm::transaction;
namespace signing = tx::signing;
namespace simulation = tx::rpc;
namespace rpc = onchain::rpc::client;
namespace codec = onchain::rpc::codec;
namespace transport = onchain::transport;
namespace json = boost::json;

using onchain::core::Address;
using onchain::core::Hash256;
using onchain::core::UInt256;
using transport::Clock;

constexpr std::string_view hostname{"sepolia.base.org"};
constexpr std::string_view chainId{"0x14a34"};
constexpr std::array<std::uint8_t, 4> input{0x00, 0x12, 0xab, 0xff};

enum class SmokeError {
    Dispatch,
    Drain,
    Reply,
    InvalidBlock,
    WrongChain
};

auto blockObservation(const codec::Reply& reply, const UInt256& chain)
    -> std::expected<signing::BlockObservation, SmokeError>
{
    const auto* success = std::get_if<codec::Success>(&reply);
    if (!success) {
        return std::unexpected{SmokeError::Reply};
    }
    // The SDK codec already rejected malformed JSON, duplicate keys and excessive
    // depth/node count. Extract only the two string-valued fields used here.
    json::error_code error;
    const auto root = json::parse(success->json, error);
    const auto* object = root.if_object();
    if (error || !object) {
        return std::unexpected{SmokeError::InvalidBlock};
    }
    const auto* number = object->if_contains("number");
    const auto* hash = object->if_contains("hash");
    if (!number || !number->is_string() || !hash || !hash->is_string()) {
        return std::unexpected{SmokeError::InvalidBlock};
    }
    const auto& numberString = number->as_string();
    const auto& hashString = hash->as_string();
    const auto height = UInt256::fromQuantity({numberString.data(), numberString.size()});
    const auto blockHash = Hash256::fromHex({hashString.data(), hashString.size()});
    if (!height || !blockHash) {
        return std::unexpected{SmokeError::InvalidBlock};
    }
    const auto bytes = height->bytes();
    if (std::ranges::any_of(std::span{bytes}.first<24>(), [](auto byte) {
            return byte != 0;
        })) {
        return std::unexpected{SmokeError::InvalidBlock};
    }
    std::uint64_t exactHeight{};
    for (const auto byte : std::span{bytes}.last<8>()) {
        exactHeight = (exactHeight << 8U) | byte;
    }
    return signing::BlockObservation{.chainId = chain, .number = exactHeight, .hash = *blockHash};
}

auto validateChain(const codec::Reply& reply, const UInt256& expected)
    -> std::expected<void, SmokeError>
{
    const auto* success = std::get_if<codec::Success>(&reply);
    if (!success) {
        return std::unexpected{SmokeError::Reply};
    }
    const std::string_view value{success->json};
    if (value.size() < 2 || value.front() != '"' || value.back() != '"') {
        return std::unexpected{SmokeError::WrongChain};
    }
    const auto chain = UInt256::fromQuantity(value.substr(1, value.size() - 2));
    if (!chain || *chain != expected) {
        return std::unexpected{SmokeError::WrongChain};
    }
    return {};
}

struct Observation final {
    std::optional<rpc::Result> reply;
};

auto query(
    rpc::Client& client,
    transport::HttpsTransport& backend,
    std::string_view method,
    std::string_view params,
    Clock::time_point deadline) -> std::expected<codec::Reply, SmokeError>
{
    auto observation = std::make_shared<Observation>();
    const auto accepted = client.submit(
        method, params, {.deadline = deadline}, [observation](rpc::Result result) noexcept {
            observation->reply.emplace(std::move(result));
        });
    if (!accepted) {
        return std::unexpected{SmokeError::Dispatch};
    }
    const auto drain = deadline + std::chrono::seconds{2};
    while (Clock::now() < drain && (!observation->reply || !backend.idle())) {
        backend.poll();
        std::this_thread::sleep_for(std::chrono::milliseconds{1});
    }
    if (!observation->reply || !backend.idle()) {
        backend.cancel();
        return std::unexpected{SmokeError::Drain};
    }
    if (!*observation->reply) {
        return std::unexpected{SmokeError::Reply};
    }
    return std::move(**observation->reply);
}

int live()
{
    const auto chain = UInt256::fromQuantity(chainId);
    const auto destination = Address::fromHex("0x0000000000000000000000000000000000000004");
    if (!chain || !destination) {
        return 1;
    }
    auto backend = transport::HttpsTransport::createResolved({.hostname = std::string{hostname}});
    if (!backend) {
        std::println(stderr, "HTTPS factory rejected: {}", static_cast<int>(backend.error()));
        return 2;
    }
    rpc::Client client{**backend};
    const auto deadline = Clock::now() + std::chrono::seconds{40};
    const auto chainReply = query(client, **backend, "eth_chainId", "[]", deadline);
    if (!chainReply || !validateChain(*chainReply, *chain)) {
        std::println(stderr, "Chain validation failed");
        return 3;
    }
    const auto blockReply =
        query(client, **backend, "eth_getBlockByNumber", R"(["finalized",false])", deadline);
    if (!blockReply) {
        std::println(stderr, "Block query failed: {}", static_cast<int>(blockReply.error()));
        return 4;
    }
    const auto block = blockObservation(*blockReply, *chain);
    if (!block) {
        std::println(stderr, "Block observation rejected: {}", static_cast<int>(block.error()));
        return 5;
    }
    // A public identity precompile, zero amount and no signer/key. eth_call
    // cannot write chain state. The zero address is a synthetic call sender.
    const onchain::crypto::EthashKeccak keccak;
    const tx::Fields fields{
        .chainId = *chain, .gasLimit = 100000, .destination = *destination, .calldata = input};
    const auto prepared =
        signing::PreparedTransaction::capture(*chain, fields, Address{Address::Bytes{}}, keccak);
    if (!prepared) {
        return 6;
    }
    const auto session =
        simulation::SimulationSession::create(client, *prepared, *block, {.deadline = deadline});
    if (!session) {
        return 7;
    }
    while (Clock::now() < deadline) {
        (*backend)->poll();
        if ((*backend)->idle()) {
            const auto result = (*session)->advance();
            if (!result) {
                std::println(stderr, "Simulation failed: category={}", result.error().index());
                if (const auto* remote = std::get_if<codec::RemoteError>(&result.error())) {
                    std::println(
                        stderr, "RPC error code={} message={}", remote->code, remote->message);
                }
                return 8;
            }
            if (*result) {
                if (!(**result).evidence.prepared().sameCapture(*prepared) ||
                    (**result).evidence.block() != *block ||
                    !std::ranges::equal((**result).output, input)) {
                    return 9;
                }
                std::println(
                    "endpoint=https://{} chainId={} block={} hash={} digest={} output=0x0012abff",
                    hostname,
                    chain->toQuantity(),
                    block->number,
                    block->hash.toHex(),
                    prepared->signingDigest().value.toHex());
                return 0;
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds{1});
    }
    (*backend)->cancel();
    std::println(stderr, "Simulation deadline expired");
    return 10;
}

int offline()
{
    const auto chain = UInt256::fromQuantity(chainId);
    if (!chain || !validateChain(codec::Success{R"("0x14a34")"}, *chain) ||
        validateChain(codec::Success{R"("0x2105")"}, *chain)) {
        return 11;
    }
    const auto observed = blockObservation(
        codec::Success{
            R"({"number":"0xffffffffffffffff","hash":"0xaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"})"},
        *chain);
    if (!observed || observed->number != std::numeric_limits<std::uint64_t>::max() ||
        observed->chainId != *chain) {
        return 12;
    }
    for (
        const std::string_view invalid :
        {"null",
         "{}",
         R"({"number":1,"hash":null})",
         R"({"number":"0x10000000000000000","hash":"0xaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"})",
         R"({"number":"0x01","hash":"0xaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"})",
         R"({"number":"0x1","hash":"0x00"})"}) {
        if (blockObservation(codec::Success{std::string{invalid}}, *chain)) {
            return 13;
        }
    }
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
    return 1;
}
