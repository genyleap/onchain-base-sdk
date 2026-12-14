#include <charconv>
#include <chrono>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <variant>

import onchain.core;
import onchain.identity.verify;
import onchain.identity.verify.rpc;
import onchain.base.finality;
import onchain.evm.contract;
import onchain.rpc.client;
import onchain.transport;

#include "../../support/local_evm_bridge.hpp"

namespace {

namespace core = onchain::core;

namespace verify = onchain::identity::verify;

namespace rpc = verify::rpc;

namespace finality = onchain::base::finality;

namespace transport = onchain::transport;

constexpr std::uint64_t expiration{1709165450};

auto address(std::uint8_t last) -> core::Address
{
    core::Address::Bytes bytes{};
    bytes.back() = last;
    return core::Address{bytes};
}

auto hash(std::uint8_t last) -> core::Hash256
{
    core::Hash256::Bytes bytes{};
    bytes.back() = last;
    return core::Hash256{bytes};
}

auto number(std::string_view value) -> std::optional<std::uint64_t>
{
    std::uint64_t result{};
    const auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), result);
    return error == std::errc{} && end == value.data() + value.size() ? std::optional{result}
                                                                      : std::nullopt;
}

int run(char** argv, std::string_view mode)
{
    const auto height = number(argv[2]);
    const auto blockHash = core::Hash256::fromHex(argv[3]);
    const auto timestamp = number(argv[4]);
    const auto safeHeight = number(argv[5]);
    const auto safeHash = core::Hash256::fromHex(argv[6]);
    const auto finalizedHeight = number(argv[7]);
    const auto finalizedHash = core::Hash256::fromHex(argv[8]);
    if (!height || !blockHash || !timestamp || !safeHeight || !safeHash || !finalizedHeight ||
        !finalizedHash || *timestamp >= expiration) {
        return 1;
    }
    const auto chain = core::UInt256::fromDecimal("84532").value();
    const finality::BlockPosition block{chain, *height, *blockHash};
    const finality::Heads heads{
        block, {chain, *safeHeight, *safeHash}, {chain, *finalizedHeight, *finalizedHash}};
    const auto registry =
        core::Address::fromHex("0x0000000000000000000000000000000000001001").value();
    const auto consumer = address(mode == "rejected" ? 0x34 : 0x33);
    const auto wallet = address(0x44);
    const verify::OnchainInspectionPolicy response{84532, *timestamp, 600};
    const verify::RegistryPolicy policy{
        response, {chain, registry}, consumer, wallet, block, *timestamp, 30};
    const rpc::CurrentRegistryPolicy current{response, policy.registry, consumer, wallet, 30};
    const auto body = R"({"identityHash":")" + hash(5).toHex() +
                      R"(","expiration":1709165450,"signature":"0x)" + std::string(63, '0') + "1" +
                      std::string(63, '0') + R"(11b"})";
    onchain::test::local_evm::Bridge bridge;
    onchain::rpc::client::Client client{bridge};
    const transport::Options options{
        .deadline = transport::Clock::now() + std::chrono::seconds{90}};
    auto session =
        mode == "selected"
            ? rpc::RegistryReadSession::create(client, 200, body, policy, heads, options)
            : rpc::RegistryReadSession::createCurrent(client, 200, body, current, options);
    if (!session) {
        return 2;
    }
    for (int step{}; step < 7; ++step) {
        auto result = (*session)->advance(*timestamp);
        if (!result) {
            const auto* registryError = std::get_if<verify::RegistryFailure>(&result.error());
            const auto* error = std::get_if<rpc::Error>(&result.error());
            const bool expected =
                (mode == "rejected" && registryError &&
                 *registryError == verify::RegistryFailure{verify::RegistryError::Rejected}) ||
                (mode == "changed" && error && *error == rpc::Error::ChangedHead);
            return expected && (*session)->phase() == rpc::Phase::Failed &&
                           !(*session)->advance(*timestamp)
                       ? 0
                       : 3;
        }
        if (*result) {
            const auto& value = **result;
            const auto status = finality::classify(heads, block);
            return (mode == "selected" || mode == "current") && status &&
                           value.registry.address == registry && value.registry.chainId == chain &&
                           value.consumer == consumer && value.wallet == wallet &&
                           value.identityHash == hash(5) && value.block == block &&
                           value.expiration == expiration && value.finality == *status &&
                           (*session)->phase() == rpc::Phase::Complete &&
                           !(*session)->advance(*timestamp)
                       ? 0
                       : 4;
        }
        bridge.poll();
    }
    return 5;
}

}

int main(int argc, char** argv)
{
    if (argc != 9) {
        return 99;
    }
    const std::string_view mode{argv[1]};
    return mode == "selected" || mode == "current" || mode == "rejected" || mode == "changed"
               ? run(argv, mode)
               : 98;
}
