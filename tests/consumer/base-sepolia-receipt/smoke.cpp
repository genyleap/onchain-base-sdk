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

import onchain.core;
import onchain.base.receipt.rpc;
import onchain.base.fees;
import onchain.rpc.client;
import onchain.rpc.codec;
import onchain.transport;
import onchain.transport.https;

namespace {

namespace receipt = onchain::base::receipt::rpc;
namespace fees = onchain::base::fees;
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

auto query(rpc::Client& client, transport::HttpsTransport& backend,
           std::string_view method, std::string_view params, Clock::time_point deadline)
    -> std::optional<codec::Success>
{
    auto reply = std::make_shared<std::optional<rpc::Result>>();
    if (!client.submit(method, params, {.deadline = deadline},
            [reply](rpc::Result result) noexcept { reply->emplace(std::move(result)); })) {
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

struct Block final {
    UInt256 number;
    Hash256 hash;
};

auto header(const codec::Success& reply) -> std::optional<Block>
{
    constexpr std::array keys{std::string_view{"number"}, std::string_view{"hash"}};
    const auto values = codec::projectStrings(reply, keys);
    if (!values) {
        return std::nullopt;
    }
    const auto number = UInt256::fromQuantity((*values)[0]);
    const auto hash = Hash256::fromHex((*values)[1]);
    if (!number || !hash || *hash == Hash256{Hash256::Bytes{}}) {
        return std::nullopt;
    }
    return Block{*number, *hash};
}

int offline()
{
    Hash256::Bytes bytes{};
    bytes.back() = 1;
    const Hash256 hash{bytes};
    const auto absent = receipt::decodeFees(chain(), hash, {"null"});
    const auto missing = receipt::decodeFees(chain(), hash, {"{}"});
    return absent && !*absent && !missing ? 0 : 1;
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
    const auto block = reply ? header(*reply) : std::nullopt;
    if (!block) {
        return 4;
    }
    // Inspect at most eight explicitly bounded transaction indices of one block.
    std::optional<Hash256> transaction;
    constexpr std::array indices{"0x0", "0x1", "0x2", "0x3", "0x4", "0x5", "0x6", "0x7"};
    constexpr std::array keys{std::string_view{"hash"}, std::string_view{"type"},
                              std::string_view{"blockHash"}, std::string_view{"blockNumber"}};
    for (const auto index : indices) {
        const auto item = query(client, **backend, "eth_getTransactionByBlockHashAndIndex",
            "[\"" + block->hash.toHex() + "\",\"" + index + "\"]", deadline);
        if (!item) {
            return 5;
        }
        if (item->json == "null") {
            break;
        }
        const auto values = codec::projectStrings(*item, keys);
        if (!values || Hash256::fromHex((*values)[2]) != block->hash ||
            UInt256::fromQuantity((*values)[3]) != block->number) {
            return 6;
        }
        if ((*values)[1] == "0x2") {
            const auto hash = Hash256::fromHex((*values)[0]);
            if (!hash) {
                return 6;
            }
            transaction = *hash;
            break;
        }
    }
    if (!transaction) {
        std::println(stderr, "No type-2 transaction in bounded finalized block sample.");
        return 7;
    }
    const auto params = "[\"" + transaction->toHex() + "\"]";
    const auto response = query(client, **backend, "eth_getTransactionReceipt", params, deadline);
    const auto result = response ? receipt::decodeFees(chain(), *transaction, *response)
                                 : std::unexpected{receipt::Failure{receipt::Error::InvalidIdentity}};
    if (!result || !*result) {
        std::println(stderr, "Receipt unavailable or outside qualified type-2 profile");
        return 8;
    }
    const auto& fee = **result;
    if (fee.blockHash != block->hash || fee.blockNumber != block->number) {
        return 9;
    }
    const auto recheck = query(client, **backend, "eth_getBlockByNumber",
        "[\"" + block->number.toQuantity() + "\",false]", deadline);
    const auto confirmed = recheck ? header(*recheck) : std::nullopt;
    if (!confirmed || confirmed->hash != block->hash || confirmed->number != block->number) {
        return 10;
    }
    // Deliberately compute a subtotal only, not an observed zero operator fee.
    const auto subtotal = fees::compose({fee.gasUsed, fee.effectiveGasPrice, fee.l1Fee, UInt256{}});
    if (!subtotal) {
        return 11;
    }
    std::println("chain=84532 block={} blockHash={} transaction={} gasUsed={} effectiveGasPriceWei={} l1FeeWei={} executionPlusL1Wei={} success={} operatorFee=unobserved",
        fee.blockNumber.toQuantity(), fee.blockHash.toHex(), fee.transactionHash.toHex(),
        fee.gasUsed.toQuantity(), fee.effectiveGasPrice.toQuantity(), fee.l1Fee.toQuantity(),
        subtotal->totalFee.toQuantity(), fee.succeeded);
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
