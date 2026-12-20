#include <array>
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
#include <vector>

import onchain.core;
import onchain.base.fees;
import onchain.base.gas_price_oracle;
import onchain.base.gas_price_oracle.rpc;
import onchain.evm.contract;
import onchain.evm.transaction;
import onchain.rpc.client;
import onchain.rpc.codec;
import onchain.transport;
import onchain.transport.https;

namespace {

using onchain::core::UInt256;
using onchain::core::Hash256;
namespace oracle = onchain::base::gas_price_oracle;
namespace read = oracle::rpc;
namespace fees = onchain::base::fees;
namespace tx = onchain::evm::transaction;
namespace rpc = onchain::rpc::client;
namespace codec = onchain::rpc::codec;
namespace transport = onchain::transport;
using transport::Clock;

auto quantity(std::string_view text) -> UInt256
{
    return UInt256::fromQuantity(text).value();
}

auto wire() -> std::expected<tx::Preimage, tx::Error>
{
    const auto chain = quantity("0x14a34");
    return tx::prepare(chain, {.chainId = chain,
                                  .nonce = 0,
                                  .maxPriorityFeePerGas = quantity("0x1"),
                                  .maxFeePerGas = quantity("0x3b9aca00"),
                                  .gasLimit = 21000,
                                  .destination = onchain::core::Address{onchain::core::Address::Bytes{}},
                                  .value = {},
                                  .calldata = {}});
}

auto header(const codec::Success& reply) -> std::optional<read::Block>
{
    constexpr std::array fields{std::string_view{"number"}, std::string_view{"hash"}};
    const auto projected = codec::projectStrings(reply, fields);
    if (!projected) {
        return std::nullopt;
    }
    const auto number = UInt256::fromQuantity((*projected)[0]);
    const auto hash = Hash256::fromHex((*projected)[1]);
    if (!number || !hash) {
        return std::nullopt;
    }
    return read::Block{*number, *hash};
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

auto observe(rpc::Client& client, transport::HttpsTransport& backend, const read::Block& block,
    const read::Query& request, Clock::time_point deadline) -> std::optional<read::Observation>
{
    auto session = read::ReadSession::create(
        client, quantity("0x14a34"), oracle::Profile::Isthmus, block, request, {.deadline = deadline});
    if (!session) {
        std::println(stderr, "oracle preparation failed");
        return std::nullopt;
    }
    while (Clock::now() < deadline) {
        backend.poll();
        if (backend.idle()) {
            auto result = (*session)->advance();
            if (!result) {
                std::println(stderr, "oracle failure category={}", result.error().index());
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

int offline()
{
    const auto bytes = wire();
    if (!bytes || bytes->empty() || bytes->front() != 2) {
        return 1;
    }
    const auto block = header(
        {R"({"number":"0x1","hash":"0x0000000000000000000000000000000000000000000000000000000000000001"})"});
    const auto bad = header({R"({"number":"0x01","hash":"0x00"})"});
    const auto prepared = oracle::getL1Fee(quantity("0x14a34"), oracle::Profile::Isthmus, *bytes);
    return block && !bad && prepared && prepared->target.chainId == quantity("0x14a34") ? 0 : 2;
}

int live()
{
    const auto bytes = wire();
    if (!bytes) {
        return 3;
    }
    auto backend = transport::HttpsTransport::createResolved({.hostname = "sepolia.base.org"});
    if (!backend) {
        return 4;
    }
    rpc::Client client{**backend};
    const auto deadline = Clock::now() + std::chrono::seconds{85};
    const auto chain = query(client, **backend, "eth_chainId", "[]", deadline);
    if (!chain || chain->json != R"("0x14a34")") {
        return 5;
    }
    const auto reply = query(client, **backend, "eth_getBlockByNumber", R"(["finalized",false])", deadline);
    const auto block = reply ? header(*reply) : std::nullopt;
    if (!block) {
        return 6;
    }
    UInt256::Bytes sizeBytes{};
    auto size = bytes->size();
    for (auto it = sizeBytes.rbegin(); it != sizeBytes.rend() && size != 0; ++it) {
        *it = static_cast<std::uint8_t>(size & 0xffu);
        size >>= 8u;
    }
    const auto l1 = observe(client, **backend, *block, read::L1Fee{*bytes}, deadline);
    const auto bound =
        l1 ? observe(client, **backend, *block, read::L1UpperBound{UInt256{sizeBytes}}, deadline)
           : std::nullopt;
    const auto op = bound
                        ? observe(client, **backend, *block, read::OperatorFee{quantity("0x5208")}, deadline)
                        : std::nullopt;
    if (!l1 || !bound || !op) {
        return 7;
    }
    const auto repeated = observe(client, **backend, *block, read::L1Fee{*bytes}, deadline);
    if (!repeated || repeated->fee != l1->fee) {
        return 8;
    }
    // Execution price is a fixture input, not an observed gas price or a quote.
    const auto total = fees::compose({quantity("0x5208"), quantity("0x3b9aca00"), l1->fee, op->fee});
    if (!total) {
        return 9;
    }
    std::println(
        "chain=84532 block={} hash={} unsignedBytes={} l1Wei={} sizeEstimateWei={} operatorWei={} illustrativeTotalWei={} repeated=verified",
        block->number.toQuantity(), block->hash.toHex(), bytes->size(), l1->fee.toQuantity(),
        bound->fee.toQuantity(), op->fee.toQuantity(), total->totalFee.toQuantity());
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
