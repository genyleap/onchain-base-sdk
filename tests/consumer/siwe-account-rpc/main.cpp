#include <sqlite3.h>

#include <array>
#include <charconv>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <expected>
#include <memory>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <variant>

import onchain.core;
import onchain.crypto;
import onchain.identity.siwe;
import onchain.identity.siwe.verification;
import onchain.identity.siwe.challenge;
import onchain.identity.siwe.account;
import onchain.identity.siwe.account.rpc;
import onchain.rpc.client;
import onchain.transport;
import onchain.base.finality;
import onchain.evm.events;
import onchain.evm.events.rpc;
import onchain.rpc.codec;
import onchain.encoding.json;

#include "../../support/local_evm_bridge.hpp"

namespace {

namespace core = onchain::core;

namespace crypto = onchain::crypto;

namespace siwe = onchain::identity::siwe;

namespace verification = siwe::verification;

namespace challenge = siwe::challenge;

namespace account = siwe::account;

namespace finality = onchain::base::finality;

namespace events = onchain::evm::events;

namespace codec = onchain::rpc::codec;

namespace json = onchain::encoding::json;

namespace time = std::chrono;

#include "../../support/siwe_fixture.hpp"
#include "../../support/siwe_challenge_fixture.hpp"
#include "../../support/siwe_challenge_sqlite_store.hpp"

auto success(std::uint64_t id, std::string_view envelope) -> std::optional<codec::Success>
{
    const auto result = codec::decodeResponse({id}, envelope);
    if (!result || !std::holds_alternative<codec::Success>(*result)) {
        return std::nullopt;
    }
    return std::get<codec::Success>(*result);
}

auto scalar(const codec::Success& value) -> std::optional<std::string>
{
    const auto parsed = json::parse(value.json);
    if (!parsed || parsed->kind != json::Kind::String) {
        return std::nullopt;
    }
    return parsed->text;
}

auto timestamp(const codec::Success& value) -> std::optional<time::sys_seconds>
{
    constexpr std::array<std::string_view, 1> keys{"timestamp"};
    const auto fields = codec::projectStrings(value, keys);
    if (!fields || !core::UInt256::fromQuantity((*fields)[0])) {
        return std::nullopt;
    }
    const auto digits = std::string_view{(*fields)[0]}.substr(2);
    std::int64_t seconds{};
    const auto [end, error] =
        std::from_chars(digits.data(), digits.data() + digits.size(), seconds, 16);
    if (error != std::errc{} || end != digits.data() + digits.size() || seconds <= 0) {
        return std::nullopt;
    }
    return time::sys_seconds{time::seconds{seconds}};
}

int runSession(const char* database, std::string_view mode)
{
    const auto current = policy();
    onchain::test::local_evm::Bridge bridge;
    onchain::rpc::client::Client client{bridge};
    const onchain::transport::Options options{
        .deadline = onchain::transport::Clock::now() + time::seconds{90}};
    account::rpc::ReadSession session{client, current.chainId, current.account, options};
    for (int step{}; step < 7; ++step) {
        auto read = session.advance();
        if (!read) {
            const auto* error = std::get_if<account::rpc::Error>(&read.error());
            return mode == "nonempty" && error && *error == account::rpc::Error::InvalidCode &&
                           session.phase() == account::rpc::Phase::Failed
                       ? 0
                       : 20;
        }
        if (!*read) {
            bridge.poll();
            continue;
        }
        if (mode == "nonempty" || session.phase() != account::rpc::Phase::Complete ||
            session.advance()) {
            return 21;
        }
        const auto signature =
            crypto::Signature::fromCompact(fixtureBytes<64>(fixtureCompact), fixtureParity);
        if (!signature) {
            return 22;
        }
        const Keccak keccak{};
        const Recovery recovery{};
        const auto verified =
            verification::VerifiedMessage::verify(fixture, current, *signature, keccak, recovery);
        if (!verified) {
            return 23;
        }
        const auto& evidence = **read;
        Store store{database, "consume"};
        const auto result = account::checkAndConsume(
            *verified,
            current,
            evidence.observation(),
            evidence.heads,
            time::seconds{10},
            expectedScope,
            store);
        if (mode == "replay") {
            const auto* error = result ? nullptr : std::get_if<challenge::Failure>(&result.error());
            return error && *error == challenge::Failure{challenge::Error::AlreadyConsumed} ? 0
                                                                                            : 24;
        }
        return mode == "consume" && result && result->account == current.account &&
                       result->block == evidence.heads.unsafe &&
                       result->blockTime == evidence.blockTime && result->checkedAt == current.now
                   ? 0
                   : 25;
    }
    return 26;
}

int run(std::string_view scenario, char** argv, const char* database)
{
    // The harness authenticates the isolated endpoint and binds request arguments.
    // Envelopes are reconstructed from actual result values, not raw wire captures.
    const auto chainReply = success(1, argv[2]);
    const auto latest = success(2, argv[3]);
    const auto safe = success(3, argv[4]);
    const auto finalized = success(4, argv[5]);
    const auto codeReply = success(5, argv[6]);
    const auto recheck = success(6, argv[7]);
    if (!chainReply || !latest || !safe || !finalized || !codeReply || !recheck) {
        return scenario == "correlation" ? 0 : 1;
    }
    const auto current = policy();
    const auto chain = scalar(*chainReply);
    if (!chain || *chain != current.chainId.toQuantity()) {
        return scenario == "chain" ? 0 : 2;
    }
    const auto head = events::rpc::decodeHeader(current.chainId, *latest);
    const auto safeHead = events::rpc::decodeHeader(current.chainId, *safe);
    const auto finalizedHead = events::rpc::decodeHeader(current.chainId, *finalized);
    const auto again = events::rpc::decodeHeader(current.chainId, *recheck);
    const auto blockTime = timestamp(*latest);
    const auto againTime = timestamp(*recheck);
    if (!head || !safeHead || !finalizedHead || !again || !blockTime || !againTime) {
        return scenario == "timestamp" ? 0 : 3;
    }
    if (*head != *again || *blockTime != *againTime) {
        return scenario == "changed-head" ? 0 : 4;
    }
    const auto code = scalar(*codeReply);
    const auto signature =
        crypto::Signature::fromCompact(fixtureBytes<64>(fixtureCompact), fixtureParity);
    if (!signature) {
        return 5;
    }
    const Keccak keccak{};
    const Recovery recovery{};
    const auto verified =
        verification::VerifiedMessage::verify(fixture, current, *signature, keccak, recovery);
    if (!verified) {
        return 6;
    }
    const finality::Heads heads{head->position, safeHead->position, finalizedHead->position};
    const account::Observation observation{
        current.account,
        head->position,
        *blockTime,
        code ? std::optional<std::string_view>{*code} : std::nullopt};
    if (database) {
        Store store{database, "consume"};
        const auto result = account::checkAndConsume(
            *verified, current, observation, heads, time::seconds{10}, expectedScope, store);
        if (scenario == "empty") {
            return result && result->block == head->position && result->blockTime == *blockTime &&
                           result->account == current.account && result->checkedAt == current.now
                       ? 0
                       : 12;
        }
        if (result) {
            return 13;
        }
        if (scenario == "replay") {
            const auto* error = std::get_if<challenge::Failure>(&result.error());
            return error && *error == challenge::Failure{challenge::Error::AlreadyConsumed} ? 0
                                                                                            : 14;
        }
        const auto* error = std::get_if<account::Failure>(&result.error());
        if (scenario == "nonempty") {
            return error && *error == account::Failure{account::Error::NonemptyOrInvalidCode} ? 0
                                                                                              : 15;
        }
        if (scenario == "missing") {
            return error && *error == account::Failure{account::Error::MissingCode} ? 0 : 16;
        }
        return 17;
    }
    const auto result = account::check(*verified, current, observation, heads, time::seconds{10});
    if (scenario == "empty") {
        return result && result->block == head->position && result->blockTime == *blockTime &&
                       result->account == current.account
                   ? 0
                   : 7;
    }
    if (scenario == "nonempty") {
        return !result && result.error() == account::Failure{account::Error::NonemptyOrInvalidCode}
                   ? 0
                   : 8;
    }
    if (scenario == "missing") {
        return !result && result.error() == account::Failure{account::Error::MissingCode} ? 0 : 9;
    }
    return 10;
}

}

int main(int argc, char** argv)
{
    if (argc == 4 && std::string_view{argv[1]} == "session") {
        return runSession(argv[2], argv[3]);
    }
    if (argc == 8 || argc == 9) {
        return run(argv[1], argv, argc == 9 ? argv[8] : nullptr);
    }
    return 11;
}
