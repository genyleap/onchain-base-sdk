#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <variant>

import onchain.core;
import onchain.crypto;
import onchain.identity.siwe;
import onchain.identity.siwe.verification;
import onchain.identity.siwe.challenge;
import onchain.identity.siwe.account;
import onchain.base.finality;

namespace {

namespace core = onchain::core;
namespace crypto = onchain::crypto;
namespace siwe = onchain::identity::siwe;
namespace verification = siwe::verification;
namespace challenge = siwe::challenge;
namespace account = siwe::account;
namespace finality = onchain::base::finality;
namespace time = std::chrono;

#include "support/siwe_fixture.hpp"
#include "support/siwe_challenge_fixture.hpp"

int run(std::string_view scenario)
{
    const auto signature = crypto::Signature::fromCompact(
        fixtureBytes<64>(fixtureCompact), fixtureParity);
    if (!signature) {
        return 1;
    }
    const Keccak keccak{};
    const Recovery recovery{};
    auto current = policy();
    const auto verified = verification::VerifiedMessage::verify(
        fixture, current, *signature, keccak, recovery);
    if (!verified) {
        return 2;
    }
    const auto original = finality::Heads{
        {current.chainId, 42, expectedScope.relyingParty},
        {current.chainId, 40, expectedScope.session},
        {current.chainId, 38, hash(3)}};
    auto heads = original;
    const auto initial = account::Observation{
        current.account, heads.unsafe, current.now - time::seconds{10}, "0x"};
    auto observation = initial;
    using account::Error;
    using account::Failure;
    const auto check = [&](time::seconds age = time::seconds{10}) {
        return account::check(*verified, current, observation, heads, age);
    };
    const auto rejects = [](const std::expected<account::Result, Failure>& result,
                            const Failure& error) {
        return !result && result.error() == error;
    };

    if (scenario == "current") {
        const auto result = check();
        if (!result || result->account != current.account ||
            result->block != initial.block || result->blockTime != initial.blockTime ||
            result->checkedAt != current.now || result->finality != finality::Status::Unsafe) {
            return 3;
        }
        heads.safe = heads.unsafe;
        const auto safe = check();
        if (!safe || safe->finality != finality::Status::Safe) {
            return 4;
        }
        heads.finalized = heads.safe;
        const auto finalized = check();
        return finalized && finalized->finality == finality::Status::Finalized ? 0 : 5;
    }
    if (scenario == "identity") {
        observation.account = *core::Address::fromHex(
            "0x0000000000000000000000000000000000000033");
        if (!rejects(check(), Failure{Error::AccountMismatch})) {
            return 6;
        }
        observation = initial;
        observation.block.chainId = *core::UInt256::fromDecimal("8453");
        if (!rejects(check(), Failure{Error::ChainMismatch})) {
            return 7;
        }
        observation = initial;
        observation.block.hash = hash(9);
        if (!rejects(check(), Failure{Error::NotCurrentHead})) {
            return 8;
        }
        observation.block = heads.safe;
        if (!rejects(check(), Failure{Error::NotCurrentHead})) {
            return 9;
        }
        observation = initial;
        observation.block.hash = hash(0);
        if (!rejects(check(), Failure{finality::Error::InvalidIdentity})) {
            return 10;
        }
        observation = initial;
        heads.safe.number = 43;
        if (!rejects(check(), Failure{finality::Error::InconsistentHeads})) {
            return 11;
        }
        heads = original;
        current.nonce = "Fixture124";
        return rejects(check(), Failure{siwe::Error::NonceMismatch}) ? 0 : 12;
    }
    if (scenario == "time") {
        if (!rejects(check(time::seconds{0}), Failure{Error::InvalidAgeLimit}) ||
            !rejects(check(time::hours{24} + time::seconds{1}), Failure{Error::InvalidAgeLimit}) ||
            !rejects(check(time::seconds{9}), Failure{Error::StaleObservation})) {
            return 13;
        }
        observation.blockTime = current.now + time::seconds{1};
        if (!rejects(check(), Failure{Error::InvalidBlockTime})) {
            return 14;
        }
        observation.blockTime = current.now - time::seconds{61};
        if (!rejects(check(time::minutes{5}), Failure{Error::InvalidBlockTime})) {
            return 15;
        }
        observation.blockTime = time::sys_seconds::min();
        if (!rejects(check(), Failure{Error::InvalidBlockTime})) {
            return 16;
        }
        observation = initial;
        current.now += time::minutes{4};
        return rejects(check(), Failure{siwe::Error::OutsideWindow}) ? 0 : 17;
    }
    if (scenario == "code") {
        observation.code = std::nullopt;
        if (!rejects(check(), Failure{Error::MissingCode})) {
            return 18;
        }
        for (const std::string_view code : {"", "0x0", "0x00", "0X", "0xgg", "null",
             "0xef01000000000000000000000000000000000000000022"}) {
            observation.code = code;
            if (!rejects(check(), Failure{Error::NonemptyOrInvalidCode})) {
                return 19;
            }
        }
        const std::string oversized(100000, '0');
        observation.code = oversized;
        if (!rejects(check(), Failure{Error::NonemptyOrInvalidCode})) {
            return 20;
        }
        observation.code = "0x";
        return check() ? 0 : 21;
    }
    return 22;
}

}

int main(int argc, char** argv)
{
    return argc == 2 ? run(argv[1]) : 1;
}
