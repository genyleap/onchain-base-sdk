#include <chrono>
#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>

import onchain.core;
import onchain.crypto;
import onchain.crypto.keccak;
import onchain.evm.contract;
import onchain.identity.basenames;
import onchain.identity.basenames.resolver;
import onchain.identity.basenames.resolver.rpc;
import onchain.rpc.client;
import onchain.transport;

#include "../../support/local_evm_bridge.hpp"

namespace {

namespace core = onchain::core;

namespace names = onchain::identity::basenames;

namespace rpc = names::resolver::rpc;

namespace contract = onchain::evm::contract;

namespace transport = onchain::transport;

auto observe(
    onchain::rpc::client::Client& client,
    onchain::test::local_evm::Bridge& bridge,
    contract::Target target,
    const core::Hash256& node,
    rpc::Method method,
    rpc::Block block,
    transport::Options options) -> std::optional<rpc::Observation>
{
    auto session = rpc::ReadSession::create(client, target, node, method, block, options);
    if (!session) {
        return std::nullopt;
    }
    for (int step{}; step < 4; ++step) {
        auto result = (*session)->advance();
        if (!result) {
            return std::nullopt;
        }
        if (*result) {
            return std::move(**result);
        }
        bridge.poll();
    }
    return std::nullopt;
}

int registrarRun(char** argv, std::string_view mode)
{
    const auto chain = core::UInt256::fromDecimal("84532").value();
    const auto registry = core::Address::fromHex(argv[1]);
    const auto account = core::Address::fromHex(argv[2]);
    const auto number = core::UInt256::fromQuantity(argv[3]);
    const auto hash = core::Hash256::fromHex(argv[4]);
    const auto registrar = core::Address::fromHex(argv[6]);
    if (!registry || !account || !number || !hash || !registrar) {
        return 17;
    }
    const onchain::crypto::EthashKeccak provider;
    onchain::test::local_evm::Bridge bridge;
    onchain::rpc::client::Client client{bridge};
    const transport::Options options{
        .deadline = transport::Clock::now() + std::chrono::seconds{90}};
    auto session = rpc::RegistrarPrimaryNameSession::create(
        client,
        {chain, *registrar},
        {chain, *registry},
        *account,
        {*number, *hash},
        options,
        rpc::AsciiNameProfile::Alphanumeric,
        provider);
    if (!session) {
        return 18;
    }
    for (int step{}; step < 12; ++step) {
        auto result = (*session)->advance();
        if (!result) {
            const auto* error = std::get_if<rpc::ConfirmationFailure>(&result.error());
            const auto expected = mode == "registrar-absent"
                                      ? rpc::ConfirmationError::MissingName
                                      : rpc::ConfirmationError::AddressMismatch;
            return mode != "registrar" && error && *error == rpc::ConfirmationFailure{expected} &&
                           (*session)->phase() == rpc::PrimaryReadPhase::Failed &&
                           !(*session)->advance()
                       ? 0
                       : 19;
        }
        if (*result) {
            const auto& confirmed = **result;
            const auto& primary = confirmed.primary;
            return mode == "registrar" && confirmed.registrar.chainId == chain &&
                           confirmed.registrar.address == *registrar &&
                           primary.name == "fixture.basetest.eth" && primary.account == *account &&
                           primary.registry.address == *registry &&
                           primary.registry.chainId == chain && primary.block.hash == *hash &&
                           primary.block.number == *number &&
                           (*session)->phase() == rpc::PrimaryReadPhase::Complete &&
                           !(*session)->advance()
                       ? 0
                       : 20;
        }
        bridge.poll();
    }
    return 21;
}

int run(char** argv, bool composed)
{
    const auto chain = core::UInt256::fromDecimal("84532").value();
    const auto registryAddress = core::Address::fromHex(argv[1]);
    const auto account = core::Address::fromHex(argv[2]);
    const auto number = core::UInt256::fromQuantity(argv[3]);
    const auto hash = core::Hash256::fromHex(argv[4]);
    if (!registryAddress || !account || !number || !hash) {
        return 1;
    }
    const contract::Target registry{chain, *registryAddress};
    const rpc::Block block{*number, *hash};
    const onchain::crypto::EthashKeccak provider;
    const auto reverse = names::reverseNode(*account, chain, provider);
    if (!reverse) {
        return 2;
    }
    onchain::test::local_evm::Bridge bridge;
    onchain::rpc::client::Client client{bridge};
    const transport::Options options{
        .deadline = transport::Clock::now() + std::chrono::seconds{90}};
    if (composed) {
        auto session = rpc::PrimaryNameSession::create(
            client,
            registry,
            *account,
            block,
            options,
            rpc::AsciiNameProfile::Alphanumeric,
            provider);
        if (!session) {
            return 13;
        }
        // Four children, each with three requests and one terminal advance.
        for (int step{}; step < 16; ++step) {
            auto result = (*session)->advance();
            if (!result) {
                return 14;
            }
            if (*result) {
                const auto& primary = **result;
                return primary.name == "fixture.basetest.eth" && primary.account == *account &&
                               primary.registry.address == registry.address &&
                               primary.registry.chainId == chain && primary.block.hash == *hash &&
                               primary.block.number == *number &&
                               (*session)->phase() == rpc::PrimaryReadPhase::Complete &&
                               !(*session)->advance()
                           ? 0
                           : 15;
            }
            bridge.poll();
        }
        return 16;
    }
    const auto reverseRegistry =
        observe(client, bridge, registry, *reverse, rpc::Method::RegistryResolver, block, options);
    if (!reverseRegistry) {
        return 3;
    }
    const auto* reverseRecord = std::get_if<rpc::RegistryRecord>(&reverseRegistry->record);
    if (!reverseRecord || !reverseRecord->address) {
        return 4;
    }
    const auto reverseName = observe(
        client,
        bridge,
        {chain, *reverseRecord->address},
        *reverse,
        rpc::Method::ReverseName,
        block,
        options);
    if (!reverseName) {
        return 5;
    }
    const auto* name = std::get_if<rpc::NameRecord>(&reverseName->record);
    if (!name || !name->name) {
        return 6;
    }
    const auto forward = names::nameHash(*name->name, provider);
    if (!forward) {
        return 7;
    }
    const auto forwardRegistry =
        observe(client, bridge, registry, *forward, rpc::Method::RegistryResolver, block, options);
    if (!forwardRegistry) {
        return 8;
    }
    const auto* forwardRecord = std::get_if<rpc::RegistryRecord>(&forwardRegistry->record);
    if (!forwardRecord || !forwardRecord->address) {
        return 9;
    }
    const auto forwardAddress = observe(
        client,
        bridge,
        {chain, *forwardRecord->address},
        *forward,
        rpc::Method::ForwardAddress,
        block,
        options);
    if (!forwardAddress) {
        return 10;
    }
    const auto result = rpc::confirmPrimaryName(
        registry,
        *account,
        block,
        *reverseRegistry,
        *reverseName,
        *forwardRegistry,
        *forwardAddress,
        provider);
    return result && result->name == "fixture.basetest.eth" && result->account == *account &&
                   result->block.hash == *hash && result->block.number == *number
               ? 0
               : 11;
}

}

int main(int argc, char** argv)
{
    if (argc == 5) {
        return run(argv, false);
    }
    if (argc == 6 && std::string_view{argv[5]} == "composed") {
        return run(argv, true);
    }
    if (argc == 7) {
        const std::string_view mode{argv[5]};
        if (mode == "registrar" || mode == "registrar-mismatch" || mode == "registrar-absent") {
            return registrarRun(argv, mode);
        }
    }
    return 12;
}
