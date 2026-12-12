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
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <variant>

import onchain.core;
import onchain.base.receipt.rpc;
import onchain.base.fees;
import onchain.base.gas_price_oracle;
import onchain.base.gas_price_oracle.rpc;
import onchain.evm.contract;
import onchain.rpc.client;
import onchain.rpc.codec;
import onchain.transport;
import onchain.transport.https;

namespace {

namespace receipt = onchain::base::receipt::rpc;
namespace fees = onchain::base::fees;
namespace oracle = onchain::base::gas_price_oracle;
namespace read = oracle::rpc;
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

// Narrow only after verifying the entire high-order prefix is zero.
auto quantity64(const UInt256& value) -> std::optional<std::uint64_t>
{
    const auto bytes = value.bytes();
    std::uint64_t result{};
    for (std::size_t index{}; index < bytes.size(); ++index) {
        if (index < bytes.size() - 8 && bytes[index] != 0) {
            return std::nullopt;
        }
        result = (result << 8u) | bytes[index];
    }
    return result;
}

auto abiWord64(const codec::Success& reply) -> std::optional<std::uint64_t>
{
    const std::string_view json{reply.json};
    if (json.size() != 68 || json.front() != '"' || json.back() != '"') {
        return std::nullopt;
    }
    const auto word = Hash256::fromHex(json.substr(1, 66));
    return word ? quantity64(UInt256{word->bytes()}) : std::nullopt;
}

auto observe(rpc::Client& client, transport::HttpsTransport& backend,
             const Block& block, const UInt256& gas, Clock::time_point deadline)
    -> std::optional<read::Observation>
{
    auto session = read::ReadSession::create(client, chain(), oracle::Profile::Isthmus,
        {block.number, block.hash}, read::OperatorFee{gas}, {.deadline = deadline});
    if (!session) {
        return std::nullopt;
    }
    while (Clock::now() < deadline) {
        backend.poll();
        if (backend.idle()) {
            auto result = (*session)->advance();
            if (!result) {
                std::println(stderr, "Operator oracle failure category={}", result.error().index());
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

auto readParameters(rpc::Client& client, transport::HttpsTransport& backend,
                    const Block& block, Clock::time_point deadline)
    -> std::optional<receipt::OperatorParameters>
{
    // L1Block getters; selectors are Keccak-256 of the canonical signatures.
    const auto getter = [&client, &backend, &block, deadline](std::string_view selector) -> std::optional<std::uint64_t> {
        const auto params = R"([{"to":"0x4200000000000000000000000000000000000015","data":")" +
            std::string{selector} + R"("},{"blockHash":")" + block.hash.toHex() +
            R"(","requireCanonical":true}])";
        const auto reply = query(client, backend, "eth_call", params, deadline);
        return reply ? abiWord64(*reply) : std::nullopt;
    };
    const auto scalar = getter("0x4d5d9a2a"); // operatorFeeScalar()
    const auto constant = scalar ? getter("0x16d3bc7f") : std::nullopt; // operatorFeeConstant()
    if (!scalar || !constant || *scalar > std::numeric_limits<std::uint32_t>::max()) {
        return std::nullopt;
    }
    return receipt::OperatorParameters{
        .scalar = static_cast<std::uint32_t>(*scalar), .constant = *constant};
}

auto compare(const receipt::ExtendedFeeObservation& sample,
             const receipt::OperatorParameters& state, fees::OperatorFormula formula,
             const read::Observation& observed) -> std::optional<fees::Breakdown>
{
    const auto& fee = sample.fees;
    const auto expected = oracle::getOperatorFee(fee.chainId, oracle::Profile::Isthmus, fee.gasUsed);
    if (!expected || observed.profile != oracle::Profile::Isthmus ||
        observed.block.number != fee.blockNumber || observed.block.hash != fee.blockHash ||
        observed.call.target.chainId != expected->target.chainId ||
        observed.call.target.address != expected->target.address ||
        observed.call.calldata != expected->calldata) {
        return std::nullopt;
    }
    if (sample.operatorParameters) {
        if (sample.operatorParameters->scalar != state.scalar ||
            sample.operatorParameters->constant != state.constant) {
            return std::nullopt;
        }
    } else if (state.scalar != 0 || state.constant != 0) {
        // The protocol requires the pair when either parameter is nonzero.
        return std::nullopt;
    }
    const auto gas = quantity64(fee.gasUsed);
    if (!gas) {
        return std::nullopt;
    }
    const auto calculated = fees::operatorFee(formula, {*gas, state.scalar, state.constant});
    if (!calculated || *calculated != observed.fee) {
        return std::nullopt;
    }
    const auto total = fees::compose({fee.gasUsed, fee.effectiveGasPrice, fee.l1Fee, *calculated});
    return total ? std::optional{*total} : std::nullopt;
}

int offline()
{
    Hash256::Bytes bytes{};
    bytes.back() = 1;
    const Hash256 hash{bytes};
    const auto absent = receipt::decodeFees(chain(), hash, {"null"});
    const auto missing = receipt::decodeFees(chain(), hash, {"{}"});
    if (!absent || *absent || missing) {
        return 1;
    }
    const auto gas = UInt256::fromQuantity("0x5208").value();
    const auto call = oracle::getOperatorFee(chain(), oracle::Profile::Isthmus, gas);
    if (!call) {
        return 12;
    }
    receipt::ExtendedFeeObservation sample{
        .fees = {chain(), hash, hash, gas, gas, UInt256{}, UInt256{}, true},
        .operatorParameters = receipt::OperatorParameters{2, 3}};
    const receipt::OperatorParameters state{2, 3};
    read::Observation observation{
        *call, oracle::Profile::Isthmus, {gas, hash}, UInt256::fromQuantity("0x401643").value()};
    // 21000 * 2 * 100 + 3 = 4200003 = 0x401643.
    const auto matched = compare(sample, state, fees::OperatorFormula::Jovian, observation);
    if (!matched || matched->operatorFee != observation.fee ||
        matched->totalFee != observation.fee ||
        compare(sample, state, fees::OperatorFormula::Isthmus, observation) ||
        compare(sample, {2, 4}, fees::OperatorFormula::Jovian, observation)) {
        return 13;
    }
    observation.block.number = UInt256{};
    if (compare(sample, state, fees::OperatorFormula::Jovian, observation)) {
        return 14;
    }
    observation.block.number = gas;
    observation.call.calldata.back() ^= 1u;
    if (compare(sample, state, fees::OperatorFormula::Jovian, observation)) {
        return 15;
    }
    observation.call = *call;
    observation.block.hash = Hash256{Hash256::Bytes{}};
    if (compare(sample, state, fees::OperatorFormula::Jovian, observation)) {
        return 19;
    }
    observation.block.hash = hash;
    observation.call.target.chainId = UInt256{};
    if (compare(sample, state, fees::OperatorFormula::Jovian, observation)) {
        return 20;
    }
    observation.call = *call;
    observation.call.target.address = onchain::core::Address{onchain::core::Address::Bytes{}};
    if (compare(sample, state, fees::OperatorFormula::Jovian, observation)) {
        return 21;
    }
    observation.call = *call;
    sample.operatorParameters.reset();
    if (compare(sample, state, fees::OperatorFormula::Jovian, observation)) {
        return 16;
    }
    observation.fee = UInt256{};
    if (!compare(sample, {}, fees::OperatorFormula::Jovian, observation)) {
        return 17;
    }
    const auto word = abiWord64({"\"" + hash.toHex() + "\""});
    if (!word || *word != 1 || abiWord64({R"("0x1")"}) ||
        abiWord64({R"("0x0000000000000000000000000000000000000000000000010000000000000000")"})) {
        return 18;
    }
    return 0;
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
    const auto result = response ? receipt::decodeFeesWithOperatorParameters(chain(), *transaction, *response)
                                 : std::unexpected{receipt::Failure{receipt::Error::InvalidIdentity}};
    if (!result || !*result) {
        std::println(stderr, "Receipt unavailable or outside qualified type-2 profile");
        return 8;
    }
    const auto& fee = (**result).fees;
    if (fee.blockHash != block->hash || fee.blockNumber != block->number) {
        return 9;
    }
    // Explicit test-fixture formula, not inferred by SDK from missing receipt fields.
    constexpr auto formula = fees::OperatorFormula::Jovian;
    const auto state = readParameters(client, **backend, *block, deadline);
    const auto observed = state ? observe(client, **backend, *block, fee.gasUsed, deadline)
                                : std::nullopt;
    const auto total = observed ? compare(**result, *state, formula, *observed) : std::nullopt;
    if (!total) {
        std::println(stderr, "Same-block operator parameter/oracle comparison failed");
        return 11;
    }
    const auto recheck = query(client, **backend, "eth_getBlockByNumber",
        "[\"" + block->number.toQuantity() + "\",false]", deadline);
    const auto confirmed = recheck ? header(*recheck) : std::nullopt;
    if (!confirmed || confirmed->hash != block->hash || confirmed->number != block->number) {
        return 10;
    }
    std::println("chain=84532 block={} blockHash={} transaction={} gasUsed={} effectiveGasPriceWei={} l1FeeWei={} scalar={} constant={} receiptPair={} formula=Jovian operatorWei={} computedTotalWei={} success={} comparison=matched",
        fee.blockNumber.toQuantity(), fee.blockHash.toHex(), fee.transactionHash.toHex(),
        fee.gasUsed.toQuantity(), fee.effectiveGasPrice.toQuantity(), fee.l1Fee.toQuantity(),
        state->scalar, state->constant, (**result).operatorParameters ? "present" : "absent",
        observed->fee.toQuantity(), total->totalFee.toQuantity(), fee.succeeded);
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
