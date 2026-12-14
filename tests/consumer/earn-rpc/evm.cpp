#include <charconv>
#include <chrono>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <variant>

import onchain.core;
import onchain.base.earn;
import onchain.base.earn.rpc;
import onchain.base.finality;
import onchain.rpc.client;
import onchain.transport;

#include "../../support/local_evm_bridge.hpp"

namespace {

namespace core = onchain::core;

namespace earn = onchain::base::earn;

namespace rpc = earn::rpc;

namespace transport = onchain::transport;

constexpr std::string_view id{"11111111-2222-4333-8444-555555555555"};

auto number(std::string_view value) -> core::UInt256
{
    return core::UInt256::fromDecimal(value).value();
}

auto address(std::string_view value) -> core::Address
{
    return core::Address::fromHex(value).value();
}

auto positionBody(const core::Address& wallet) -> std::string
{
    return R"({"vaultId":"11111111-2222-4333-8444-555555555555","network":"base","address":")" +
           wallet.toHex() +
           R"(","asset":{"address":"0x0000000000000000000000000000000000001001","symbol":"ASSET","decimals":6},"share":{"address":"0x0000000000000000000000000000000000001002","symbol":"SHARE","decimals":18},"shares":"500000000000000000","assets":"500031"})";
}

bool vaultMatches(
    const earn::VaultChainObservation& value,
    const earn::VaultPolicy& policy,
    const onchain::base::finality::BlockPosition& block)
{
    return value.block == block && value.vault == policy.vault && value.asset == policy.asset &&
           value.assetDecimals == 6 && value.shareDecimals == 18 &&
           value.totalAssets == number("1000061") &&
           value.totalSupply == number("1000000000000000000") &&
           value.assetsPerWholeShare == number("1000061");
}

int run(std::string_view mode, std::string_view height, std::string_view hash)
{
    std::uint64_t blockNumber{};
    const auto [end, error] =
        std::from_chars(height.data(), height.data() + height.size(), blockNumber);
    const auto digest = core::Hash256::fromHex(hash);
    if (error != std::errc{} || end != height.data() + height.size() || !digest) {
        return 1;
    }
    const onchain::base::finality::BlockPosition block{number("8453"), blockNumber, *digest};
    const auto asset = address("0x0000000000000000000000000000000000001001");
    const auto vault = address("0x0000000000000000000000000000000000001002");
    const earn::VaultPolicy policy{id, earn::Provider::Morpho, vault, asset, vault, 6, 18};
    const auto wallet = address(
        mode == "zero" ? "0x0000000000000000000000000000000000000034"
                       : "0x0000000000000000000000000000000000000033");
    onchain::test::local_evm::Bridge bridge;
    onchain::rpc::client::Client client{bridge};
    const transport::Options options{
        .deadline = transport::Clock::now() + std::chrono::seconds{90}};
    auto session =
        mode == "vault" ? rpc::VaultReadSession::create(client, policy, block, options)
        : mode == "comparison"
            ? rpc::VaultReadSession::createPositionComparison(
                  client, 200, positionBody(wallet), wallet, policy, block, options)
            : rpc::VaultReadSession::createPosition(client, wallet, policy, block, options);
    if (!session) {
        return 2;
    }
    for (int step{}; step < 12; ++step) {
        auto result = (*session)->advance();
        if (!result) {
            const auto* error = std::get_if<rpc::Error>(&result.error());
            return mode == "changed" && error && *error == rpc::Error::ChangedBlock &&
                           (*session)->phase() == rpc::Phase::Failed && !(*session)->advance()
                       ? 0
                       : 3;
        }
        if (*result) {
            if ((*session)->phase() != rpc::Phase::Complete || (*session)->advance() ||
                mode == "changed") {
                return 4;
            }
            if (mode == "vault") {
                const auto* value = std::get_if<earn::VaultChainObservation>(&**result);
                return value && vaultMatches(*value, policy, block) ? 0 : 5;
            }
            const auto* comparison = std::get_if<rpc::PositionComparison>(&**result);
            if (mode == "comparison" &&
                (!comparison || comparison->shares != earn::ValueComparison::Equal ||
                 comparison->grossAssets != earn::ValueComparison::Different ||
                 comparison->reported.position.assets != number("500031"))) {
                return 6;
            }
            const auto* position = mode == "comparison"
                                       ? &comparison->chain
                                       : std::get_if<rpc::PositionChainObservation>(&**result);
            return position && vaultMatches(position->vault, policy, block) &&
                           position->wallet == wallet &&
                           position->shares ==
                               number(mode == "zero" ? "0" : "500000000000000000") &&
                           position->convertedAssets == number(mode == "zero" ? "0" : "500030")
                       ? 0
                       : 7;
        }
        bridge.poll();
    }
    return 8;
}

}

int main(int argc, char** argv)
{
    if (argc != 4) {
        return 99;
    }
    const std::string_view mode{argv[1]};
    if (mode != "vault" && mode != "position" && mode != "comparison" && mode != "zero" &&
        mode != "changed") {
        return 98;
    }
    return run(mode, argv[2], argv[3]);
}
