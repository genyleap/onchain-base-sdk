#include <array>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <latch>
#include <span>
#include <string>
#include <string_view>
#include <thread>
#include <variant>

import onchain.core;
import onchain.crypto;
import onchain.identity.siwe;
import onchain.identity.siwe.verification;
import onchain.identity.siwe.challenge;

namespace {

namespace core = onchain::core;
namespace crypto = onchain::crypto;
namespace siwe = onchain::identity::siwe;
namespace verification = siwe::verification;
namespace challenge = siwe::challenge;
namespace time = std::chrono;

#include "support/siwe_fixture.hpp"

class Keccak final : public crypto::KeccakProvider {
public:
    auto digest(std::span<const std::byte>) const
        -> std::expected<core::Hash256, crypto::Error> override
    {
        constexpr std::array values{fixtureChecksum, fixtureDigest, fixturePublicHash};
        if (m_calls >= values.size()) {
            return std::unexpected{crypto::Error::ProviderFailure};
        }
        return *core::Hash256::fromHex(values[m_calls++]);
    }

private:
    mutable std::size_t m_calls{};
};

class Recovery final : public crypto::RecoveryProvider {
public:
    auto recover(const core::Hash256& digest, const crypto::Signature& signature) const
        -> std::expected<crypto::PublicKey, crypto::Error> override
    {
        if (digest != *core::Hash256::fromHex(fixtureDigest) ||
            signature.bytes() != fixtureBytes<64>(fixtureCompact) ||
            signature.parity() != fixtureParity) {
            return std::unexpected{crypto::Error::InvalidSignature};
        }
        return crypto::PublicKey::fromUncompressed(fixtureBytes<65>(fixturePublicKey));
    }
};

auto hash(std::uint8_t value) -> core::Hash256
{
    core::Hash256::Bytes bytes{};
    bytes.fill(value);
    return core::Hash256{bytes};
}

const challenge::Scope expectedScope{hash(1), hash(2)};

// In-memory, test-only linearizable fixture. Not a durable store.
class Store final : public challenge::Store {
public:
    auto compareAndConsume(const challenge::Request& request) noexcept
        -> challenge::Outcome override
    {
        ++calls;
        if (request.scope != expectedScope || request.account != expected.account ||
            request.chainId != expected.chainId || request.domain != expected.domain ||
            request.uri != expected.uri || request.nonce != expected.nonce ||
            request.message != fixture || request.digest != *core::Hash256::fromHex(fixtureDigest) ||
            request.issuedAt != expected.now - time::minutes{1} ||
            request.expiresAt != expected.now + time::minutes{4}) {
            return challenge::Outcome::MissingOrMismatch;
        }
        if (commitTime < request.checkedAt || commitTime < request.issuedAt ||
            commitTime >= request.expiresAt) {
            return challenge::Outcome::Expired;
        }
        if (unavailable) {
            return challenge::Outcome::Unavailable;
        }
        if (unknownOutcome) {
            return static_cast<challenge::Outcome>(99);
        }
        bool unused = false;
        if (!consumed.compare_exchange_strong(unused, true)) {
            return challenge::Outcome::AlreadyConsumed;
        }
        return lostAcknowledgement ? challenge::Outcome::Indeterminate
                                   : challenge::Outcome::Consumed;
    }

    const siwe::Policy expected{policy()};
    time::sys_seconds commitTime{expected.now};
    std::atomic<unsigned> calls{};
    std::atomic<bool> consumed{};
    bool unavailable{};
    bool unknownOutcome{};
    bool lostAcknowledgement{};
};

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
    using challenge::Error;
    using challenge::Failure;
    Store store{};
    const auto consume = [&](const challenge::Scope& scope = expectedScope) {
        return challenge::consume(*verified, current, scope, store);
    };
    const auto rejects = [](const std::expected<void, Failure>& result, const Failure& error) {
        return !result && result.error() == error;
    };
    if (scenario == "policy") {
        if (!rejects(consume({hash(0), hash(2)}), Failure{Error::InvalidScope}) ||
            !rejects(consume({hash(1), hash(0)}), Failure{Error::InvalidScope})) {
            return 3;
        }
        current.now += time::minutes{4};
        if (!rejects(consume(), Failure{siwe::Error::OutsideWindow})) {
            return 4;
        }
        current = policy();
        current.nonce = "Fixture124";
        if (!rejects(consume(), Failure{siwe::Error::NonceMismatch})) {
            return 5;
        }
        current = policy();
        current.account = *core::Address::fromHex("0x0000000000000000000000000000000000000033");
        return rejects(consume(), Failure{siwe::Error::AccountMismatch}) &&
            store.calls == 0 && !store.consumed ? 0 : 6;
    }
    if (scenario == "binding") {
        if (!rejects(consume({hash(3), hash(2)}), Failure{Error::MissingOrMismatch}) ||
            !rejects(consume({hash(1), hash(3)}), Failure{Error::MissingOrMismatch}) ||
            store.consumed) {
            return 7;
        }
        store.commitTime += time::minutes{4};
        if (!rejects(consume(), Failure{Error::Expired}) || store.consumed) {
            return 8;
        }
        store.commitTime = current.now - time::seconds{1};
        if (!rejects(consume(), Failure{Error::Expired}) || store.consumed) {
            return 9;
        }
        store.commitTime = current.now;
        return consume() && rejects(consume(), Failure{Error::AlreadyConsumed}) &&
            store.calls == 6 && store.consumed ? 0 : 10;
    }
    if (scenario == "concurrent") {
        std::latch start{1};
        std::array<bool, 2> accepted{};
        std::array<bool, 2> alreadyConsumed{};
        {
            std::jthread first{[&] {
                start.wait();
                const auto result = consume();
                accepted[0] = result.has_value();
                alreadyConsumed[0] = rejects(result, Failure{Error::AlreadyConsumed});
            }};
            try {
                std::jthread second{[&] {
                    start.wait();
                    const auto result = consume();
                    accepted[1] = result.has_value();
                    alreadyConsumed[1] = rejects(result, Failure{Error::AlreadyConsumed});
                }};
                start.count_down();
            } catch (...) {
                // Unblock the first worker if creating the second worker fails.
                start.count_down();
                throw;
            }
        }
        return accepted[0] != accepted[1] && alreadyConsumed[0] != alreadyConsumed[1] &&
            store.calls == 2 && store.consumed ? 0 : 11;
    }
    if (scenario == "failures") {
        store.unavailable = true;
        if (!rejects(consume(), Failure{Error::Unavailable}) || store.calls != 1 ||
            store.consumed) {
            return 12;
        }
        store.unavailable = false;
        store.unknownOutcome = true;
        if (!rejects(consume(), Failure{Error::Indeterminate}) || store.calls != 2 ||
            store.consumed) {
            return 13;
        }
        store.unknownOutcome = false;
        store.lostAcknowledgement = true;
        if (!rejects(consume(), Failure{Error::Indeterminate}) || store.calls != 3 ||
            !store.consumed) {
            return 14;
        }
        // Independent explicit later attempt, not a retry by the SDK.
        return rejects(consume(), Failure{Error::AlreadyConsumed}) && store.calls == 4
            ? 0 : 15;
    }
    return 16;
}

}

int main(int argc, char** argv)
{
    return argc == 2 ? run(argv[1]) : 1;
}
