#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <format>
#include <optional>
#include <print>
#include <span>
#include <string>
#include <string_view>
#include <variant>

import onchain.core;
import onchain.crypto;
import onchain.crypto.keccak;
import onchain.crypto.secp256k1;
import onchain.encoding.abi;
import onchain.base.earn;
import onchain.base.stocks;
import onchain.identity.verify;
import onchain.rpc.codec;

namespace {

namespace core = onchain::core;

namespace abi = onchain::encoding::abi;

namespace crypto = onchain::crypto;

namespace earn = onchain::base::earn;

namespace stocks = onchain::base::stocks;

namespace verify = onchain::identity::verify;

namespace rpc = onchain::rpc::codec;

using Clock = std::chrono::steady_clock;

constexpr std::size_t sampleCount{15};

void require(bool condition)
{
    if (!condition) {
        std::abort();
    }
}

template <typename Input, typename Operation>
void measure(
    std::string_view name,
    const Input& input,
    std::size_t iterations,
    std::size_t expected,
    Operation operation)
{
    std::array<double, sampleCount> samples{};
    std::uint64_t checksum{};
    for (std::size_t sample{}; sample < sampleCount + 2; ++sample) {
        std::uint64_t total{};
        const auto start = Clock::now();
        for (std::size_t i{}; i < iterations; ++i) {
            total += operation(input);
        }
        const auto end = Clock::now();
        require(total == expected * iterations);
        checksum += total;
        if (sample >= 2) {
            samples[sample - 2] = std::chrono::duration<double, std::nano>{end - start}.count() /
                                  static_cast<double>(iterations);
        }
    }
    std::ranges::sort(samples);
    std::println(
        "{},{},{},{},{:.1f},{:.1f},{:.1f},{}",
        name,
        input.size(),
        iterations,
        sampleCount,
        samples.front(),
        samples[sampleCount / 2],
        samples.back(),
        checksum);
}

struct RecoveryInput final {
    core::Hash256 digest;
    crypto::Signature signature;

    [[nodiscard]] constexpr std::size_t size() const noexcept
    {
        return 32 + 64 + 1;
    }
};

void measureCrypto()
{
    const crypto::EthashKeccak keccak{};
    const crypto::Secp256k1Recovery recovery{};
    constexpr std::string_view abc{"abc"};
    std::string longText{"123456789"};
    for (int index{1}; index < 14; ++index) {
        longText += " 123456789";
    }
    require(longText.size() == 139);
    const auto hashWorkload =
        [&](std::string_view name, std::string_view input, std::string_view expectedHex) {
            const auto expected = core::Hash256::fromHex(expectedHex);
            require(expected.has_value());
            measure(name, input, 10000, 32, [&](std::string_view value) {
                const auto result = keccak.digest(std::as_bytes(std::span{value}));
                require(result && *result == *expected);
                return result->bytes().size();
            });
        };
    hashWorkload(
        "keccak_3", abc, "0x4e03657aea45a94fc7d47ba826c8d667c0d1e6e33a64a036ec44f58fa12d6c45");
    hashWorkload(
        "keccak_139",
        longText,
        "0x1dcaebdfd9d624671c1816da0d8aeba875712c0c89e02502e8b65e160555e440");

    // Reuse the public synthetic recovery vector from secp256k1_tests.cpp.
    // No private key, signature creation or signing path participates.
    const auto x = core::Hash256::fromHex(
        "0x79be667ef9dcbbac55a06295ce870b07029bfcdb2dce28d959f2815b16f81798");
    const auto y = core::Hash256::fromHex(
        "0x483ada7726a3c4655da4fbfc0e1108a8fd17b448a68554199c47d08ffb10d4b8");
    require(x && y);
    const auto xBytes = x->bytes();
    const auto yBytes = y->bytes();
    crypto::Signature::Bytes compact{};
    std::ranges::copy(xBytes, compact.begin());
    std::ranges::copy(xBytes, compact.begin() + 32);
    crypto::PublicKey::Bytes generator{};
    generator.front() = 4;
    std::ranges::copy(xBytes, generator.begin() + 1);
    std::ranges::copy(yBytes, generator.begin() + 33);
    const auto signature = crypto::Signature::fromCompact(compact, 0);
    const auto address = core::Address::fromHex("0x7e5f4552091a69125d5dfcb7b8c2659029395bdf");
    require(signature && address);
    const RecoveryInput input{core::Hash256{core::Hash256::Bytes{}}, *signature};

    // Initialize provider self-test before recording warm-operation batches.
    const auto initial = recovery.recover(input.digest, input.signature);
    require(initial && initial->bytes() == generator);
    measure(
        "secp256k1_recover_verify", input, 1000, generator.size(), [&](const RecoveryInput& value) {
            const auto result = recovery.recover(value.digest, value.signature);
            require(result && result->bytes() == generator);
            return result->bytes().size();
        });
    measure("evm_recover_address", input, 1000, 20, [&](const RecoveryInput& value) {
        const auto result = crypto::recoverAddress(recovery, keccak, value.digest, value.signature);
        require(result && *result == *address);
        return result->bytes().size();
    });
}

std::string stockPage(std::size_t count)
{
    std::string input{R"({"tokens":[)"};
    for (std::size_t i{}; i < count; ++i) {
        if (i != 0) {
            input += ',';
        }
        input += std::format(
            R"({{"contract_address":"0x{:040x}","symbol":"FIX{}","name":"Fixture Token","decimals":6,"total_supply":9007199254740993.123456,"multiplier":1.000000000000000001,"nav_price":1.234e-5}})",
            i + 1,
            i);
    }
    input += "]}";
    return input;
}

std::string prospectusPage(std::size_t count)
{
    std::string input{R"({"prospectuses":[)"};
    for (std::size_t i{}; i < count; ++i) {
        if (i != 0) {
            input += ',';
        }
        input += std::format(
            R"({{"ticker":"FIX{}","documents":[{{"type":"primary","approval_date":"2024-02-29","url":"https://www.adgm.com/globalassets/market-disclosure/content/prospectus/fixture.pdf"}}]}})",
            i);
    }
    input += "]}";
    return input;
}

constexpr std::string_view vault{
    R"({"vaultId":"11111111-2222-4333-8444-555555555555","network":"base","name":"Fixture","provider":"upshift","withdrawalMode":"queued","vaultAddress":"0x0000000000000000000000000000000000000022","asset":{"address":"0x0000000000000000000000000000000000000011","symbol":"ASSET","decimals":6},"share":{"address":"0x0000000000000000000000000000000000000022","symbol":"SHARE","decimals":18},"metrics":{"tvlUsd":"9007199254740993.123456"},"incentives":{"available":false,"stale":true,"campaigns":[]}})"};

std::string logReply(std::size_t count)
{
    std::string input{R"({"jsonrpc":"2.0","id":"7","result":[)"};
    for (std::size_t i{}; i < count; ++i) {
        if (i != 0) {
            input += ',';
        }
        input += std::format(
            R"({{"address":"0x0000000000000000000000000000000000000033","blockNumber":"0x123","blockHash":"0x{:064x}","transactionHash":"0x{:064x}","logIndex":"0x{:x}","removed":false,"data":"0x","topics":[]}})",
            1,
            i + 1,
            i);
    }
    input += "]}";
    return input;
}

std::string earnPage()
{
    std::string second{vault};
    constexpr std::string_view firstId{"11111111-2222-4333-8444-555555555555"};
    second.replace(second.find(firstId), firstId.size(), "11111111-2222-4333-8444-555555555556");
    return R"({"vaults":[)" + std::string{vault} + "," + second + "]}";
}

}

int main()
{
    const auto one = stockPage(1);
    const auto hundred = stockPage(100);
    const auto cache = prospectusPage(498);
    const auto vaults = earnPage();
    constexpr std::string_view token{
        R"({"token":"synthetic-token","action":"fixture_action","wallet":"0x0000000000000000000000000000000000000033"})"};
    const auto wallet =
        core::Address::fromHex("0x0000000000000000000000000000000000000033").value();
    const verify::Policy policy{wallet, "fixture_action"};

    // Validate representative values and identity before timing.
    const auto checked = stocks::decodeCatalog(200, hundred);
    require(
        checked && checked->tokens.size() == 100 &&
        checked->tokens.front().totalSupply == "9007199254740993.123456" &&
        checked->tokens.back().symbol == "FIX99");
    const auto checkedCache = stocks::decodeProspectuses(200, cache);
    require(
        checkedCache && checkedCache->entries.size() == 498 &&
        checkedCache->entries.back().ticker == "FIX497");
    const auto checkedVaults = earn::decodeCatalogObservation(200, vaults);
    require(
        checkedVaults && checkedVaults->vaults.size() == 2 &&
        checkedVaults->vaults.front().metrics &&
        checkedVaults->vaults.front().metrics->tvlUsd == "9007199254740993.123456");

    std::println(
        "workload,bytes,iterations,samples,min_ns_per_op,median_ns_per_op,max_ns_per_op,checksum");
    measureCrypto();
    constexpr std::string_view decimal{
        "115792089237316195423570985008687907853269984665640564039457584007913129639935"};
    const auto maximum = core::UInt256::fromDecimal(decimal);
    require(maximum && maximum->toDecimal() == decimal);
    const auto quantity = maximum->toQuantity();
    require(quantity == "0xffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff");
    measure(
        "uint256_decimal_max_roundtrip", decimal, 3000, decimal.size(), [](std::string_view input) {
            const auto value = core::UInt256::fromDecimal(input);
            require(value.has_value());
            const auto output = value->toDecimal();
            require(output == input);
            return output.size();
        });
    measure(
        "uint256_quantity_max_roundtrip",
        std::string_view{quantity},
        10000,
        quantity.size(),
        [](std::string_view input) {
            const auto value = core::UInt256::fromQuantity(input);
            require(value.has_value());
            const auto output = value->toQuantity();
            require(output == input);
            return output.size();
        });

    constexpr std::array types{
        abi::Type::UInt256, abi::Type::Address, abi::Type::Bool, abi::Type::DynamicBytes};
    for (const std::size_t payloadSize : {std::size_t{32}, std::size_t{4096}}) {
        const std::array<abi::Value, 4> values{
            *maximum, wallet, true, abi::Bytes(payloadSize, 0x5a)};
        const auto encoded = abi::encode(values);
        require(encoded && encoded->size() == 160 + payloadSize);
        const auto decoded = abi::decode(types, *encoded);
        require(decoded && std::ranges::equal(*decoded, values));
        measure(
            payloadSize == 32 ? "abi_decode_32" : "abi_decode_4096",
            std::span<const std::uint8_t>{*encoded},
            5000,
            payloadSize,
            [&](std::span<const std::uint8_t> input) {
                const auto result = abi::decode(types, input);
                require(result && result->size() == values.size());
                const auto* bytes = std::get_if<abi::Bytes>(&result->back());
                require(
                    bytes && !bytes->empty() && bytes->front() == 0x5a && bytes->back() == 0x5a);
                return bytes->size();
            });
    }

    constexpr rpc::RequestId rpcId{7};
    constexpr std::string_view scalar{R"({"jsonrpc":"2.0","id":"7","result":"0x14a34"})"};
    constexpr std::string_view errorReply{
        R"({"jsonrpc":"2.0","id":"7","error":{"code":-32601,"message":"Not found","data":{"n":18446744073709551616}}})"};
    measure("rpc_scalar_reply", scalar, 5000, 9, [&](std::string_view input) {
        const auto decoded = rpc::decodeResponse(rpcId, input);
        const auto* success = decoded ? std::get_if<rpc::Success>(&*decoded) : nullptr;
        require(success && success->json == R"("0x14a34")");
        return success->json.size();
    });
    constexpr std::string_view expectedData{R"({"n":18446744073709551616})"};
    measure("rpc_error_reply", errorReply, 5000, expectedData.size(), [&](std::string_view input) {
        const auto decoded = rpc::decodeResponse(rpcId, input);
        const auto* error = decoded ? std::get_if<rpc::RemoteError>(&*decoded) : nullptr;
        require(
            error && error->code == -32601 && error->message == "Not found" &&
            error->data == expectedData);
        return error->data->size();
    });
    constexpr std::array fields{
        rpc::ProjectionField{"logIndex", rpc::ProjectionKind::String},
        rpc::ProjectionField{"removed", rpc::ProjectionKind::Boolean},
        rpc::ProjectionField{"transactionHash", rpc::ProjectionKind::String}};
    const auto projectLogs = [&](std::string_view input) {
        const auto decoded = rpc::decodeResponse(rpcId, input);
        const auto* success = decoded ? std::get_if<rpc::Success>(&*decoded) : nullptr;
        require(success != nullptr);
        auto rows = rpc::projectRows(*success, fields);
        require(rows.has_value());
        return rows;
    };
    for (const std::size_t count : {std::size_t{1}, std::size_t{100}}) {
        const auto logs = logReply(count);
        const auto checkedRows = projectLogs(logs);
        require(checkedRows->size() == count);
        for (std::size_t i{}; i < count; ++i) {
            const auto& row = (*checkedRows)[i];
            require(
                row.size() == fields.size() &&
                std::get<std::string>(row[0]) == std::format("0x{:x}", i) &&
                !std::get<bool>(row[1]) &&
                std::get<std::string>(row[2]) == std::format("0x{:064x}", i + 1));
        }
        const auto expectedLast = std::format("0x{:x}", count - 1);
        measure(
            count == 1 ? "rpc_log_one" : "rpc_logs_hundred",
            logs,
            count == 1 ? 1000 : 80,
            count,
            [&](std::string_view input) {
                const auto rows = projectLogs(input);
                require(
                    rows->size() == count && std::get<std::string>(rows->front()[0]) == "0x0" &&
                    std::get<std::string>(rows->back()[0]) == expectedLast &&
                    !std::get<bool>(rows->back()[1]));
                return rows->size();
            });
    }

    const auto decodeStocks = [](std::string_view input) {
        const auto page = stocks::decodeCatalog(200, input);
        return page ? page->tokens.size() : std::size_t{};
    };
    measure("stocks_one", one, 3000, 1, decodeStocks);
    measure("stocks_hundred", hundred, 120, 100, decodeStocks);
    measure("prospectuses_498", cache, 40, 498, [](std::string_view input) {
        const auto page = stocks::decodeProspectuses(200, input);
        return page ? page->entries.size() : std::size_t{};
    });
    measure("earn_two", vaults, 1000, 2, [](std::string_view input) {
        const auto page = earn::decodeCatalogObservation(200, input);
        return page ? page->vaults.size() : std::size_t{};
    });
    measure("verify_report", token, 5000, 15, [&](std::string_view input) {
        const auto report = verify::decodeResponse(200, input, policy);
        const auto* value = report ? std::get_if<verify::TokenReport>(&*report) : nullptr;
        return value ? value->token.size() : std::size_t{};
    });
}
