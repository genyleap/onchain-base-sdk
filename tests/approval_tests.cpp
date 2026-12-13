#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <string>
#include <string_view>
#include <variant>

import onchain.core;
import onchain.crypto;
import onchain.payment.x402;
import onchain.payment.x402.authorization;
import onchain.payment.x402.digest;
import onchain.payment.x402.approval;

namespace {

namespace core = onchain::core;
namespace crypto = onchain::crypto;
namespace x402 = onchain::payment::x402;
namespace auth = x402::authorization;
namespace approval = x402::approval;

auto hash(std::uint8_t value) -> core::Hash256
{
    core::Hash256::Bytes bytes{};
    bytes.fill(value);
    return core::Hash256{bytes};
}

// Synthetic provider for testing the approval contract only.
class Provider final : public crypto::KeccakProvider {
public:
    auto digest(std::span<const std::byte>) const
        -> std::expected<core::Hash256, crypto::Error> override
    {
        ++calls;
        if (fail) {
            return std::unexpected{crypto::Error::ProviderFailure};
        }
        return hash(7);
    }

    mutable std::size_t calls{};
    bool fail{};
};

auto policy() -> approval::Policy
{
    return {.authorization = {
        .requirement = {
            .chainId = *core::UInt256::fromDecimal("84532"),
            .asset = *core::Address::fromHex("0x0000000000000000000000000000000000000011"),
            .recipient = *core::Address::fromHex("0x0000000000000000000000000000000000000022"),
            .maximumAmount = *core::UInt256::fromDecimal("100"),
            .maximumTimeoutSeconds = 60,
            .resource = "https://example.invalid/fixture",
            .domainName = "Fixture",
            .domainVersion = "1"},
        .expectedPayer = *core::Address::fromHex("0x0000000000000000000000000000000000000033"),
        .nowUnixSeconds = 1000,
        .maximumBackdateSeconds = 40},
        .maximumObservationAgeSeconds = 10};
}

auto prepared() -> std::expected<auth::PreparedAuthorization, auth::Failure>
{
    const auto p = policy().authorization;
    const auto& r = p.requirement;
    return auth::PreparedAuthorization::capture({
        .chainId = r.chainId, .asset = r.asset, .recipient = r.recipient,
        .amount = r.maximumAmount, .maxTimeoutSeconds = r.maximumTimeoutSeconds,
        .resource = std::string{r.resource}, .domainName = std::string{r.domainName},
        .domainVersion = std::string{r.domainVersion}}, {
        .payer = p.expectedPayer, .nonce = hash(1),
        .validAfter = 980, .validBefore = 1060}, p);
}

auto observation() -> approval::Observation
{
    const auto p = policy().authorization;
    return {.chainId = p.requirement.chainId,
            .blockNumber = 42, .blockHash = hash(2), .blockUnixSeconds = 998,
            .asset = p.requirement.asset, .payer = p.expectedPayer,
            .nonce = hash(1), .domainSeparator = hash(7),
            .nonceState = approval::NonceState::Unused};
}

int lifecycle()
{
    const auto input = prepared();
    if (!input) {
        return 1;
    }
    Provider provider;
    auto observed = observation();
    auto constraints = policy();
    const auto review = approval::Review::capture(*input, observed, constraints, provider);
    if (!review || provider.calls != 7 || review->hashes().value != hash(7) ||
        review->prepared().requirement().resource != constraints.authorization.requirement.resource ||
        review->limits().maximumAmount != constraints.authorization.requirement.maximumAmount) {
        return 2;
    }
    for (const auto decision : {approval::Decision::Undecided, approval::Decision::Reject}) {
        const auto rejected = approval::ApprovedAuthorization::approve(
            *review, observed, constraints, decision);
        if (rejected || rejected.error() != approval::Failure{approval::Error::NotApproved}) {
            return 3;
        }
    }
    constraints.authorization.nowUnixSeconds = 1001;
    const auto approved = approval::ApprovedAuthorization::approve(
        *review, observed, constraints, approval::Decision::Approve);
    if (!approved || !approved->checkCurrent(observed, constraints)) {
        return 4;
    }
    observed.blockHash = hash(3);
    return approved->review().observation() == observation() &&
                   approved->review().prepared().fields().nonce == hash(1) &&
                   provider.calls == 7 ? 0 : 5;
}

int observations()
{
    const auto input = prepared();
    if (!input) {
        return 1;
    }
    Provider provider;
    const auto constraints = policy();
    const auto rejects = [&](const approval::Observation& observed, approval::Error error) {
        const auto result = approval::Review::capture(*input, observed, constraints, provider);
        return !result && result.error() == approval::Failure{error};
    };
    auto observed = observation();
    observed.nonceState = approval::NonceState::Unknown;
    if (!rejects(observed, approval::Error::NonceUnavailable)) {
        return 2;
    }
    observed.nonceState = approval::NonceState::Used;
    if (!rejects(observed, approval::Error::NonceUnavailable)) {
        return 3;
    }
    observed = observation();
    observed.nonce = hash(3);
    if (!rejects(observed, approval::Error::ObservationMismatch)) {
        return 4;
    }
    observed = observation();
    observed.blockHash = hash(0);
    if (!rejects(observed, approval::Error::InvalidObservation)) {
        return 5;
    }
    observed = observation();
    observed.blockUnixSeconds = 989;
    if (!rejects(observed, approval::Error::StaleObservation)) {
        return 6;
    }
    observed.blockUnixSeconds = 1001;
    if (!rejects(observed, approval::Error::InvalidBlockTime) || provider.calls != 0) {
        return 7;
    }
    observed = observation();
    observed.domainSeparator = hash(8);
    if (!rejects(observed, approval::Error::DomainMismatch) || provider.calls != 7) {
        return 8;
    }
    provider.fail = true;
    const auto failure = approval::Review::capture(*input, observation(), constraints, provider);
    return !failure && failure.error() == approval::Failure{crypto::Error::ProviderFailure}
               ? 0 : 9;
}

int current()
{
    const auto input = prepared();
    if (!input) {
        return 1;
    }
    Provider provider;
    const auto review = approval::Review::capture(*input, observation(), policy(), provider);
    if (!review) {
        return 2;
    }
    const auto approved = approval::ApprovedAuthorization::approve(
        *review, observation(), policy(), approval::Decision::Approve);
    if (!approved) {
        return 3;
    }
    const auto rejects = [&](const approval::Observation& observed, const approval::Policy& p,
                             approval::Error error) {
        const auto result = approved->checkCurrent(observed, p);
        return !result && result.error() == approval::Failure{error};
    };
    auto observed = observation();
    ++observed.blockNumber;
    if (!rejects(observed, policy(), approval::Error::ObservationChanged)) {
        return 4;
    }
    observed = observation();
    auto p = policy();
    p.authorization.nowUnixSeconds = 999;
    if (!rejects(observed, p, approval::Error::ClockRollback)) {
        return 5;
    }
    p = policy();
    p.maximumObservationAgeSeconds = 100;
    if (!rejects(observed, p, approval::Error::PolicyChanged)) {
        return 6;
    }
    p = policy();
    p.authorization.nowUnixSeconds = 1008;
    if (!approved->checkCurrent(observed, p)) {
        return 7;
    }
    p.authorization.nowUnixSeconds = 1009;
    if (!rejects(observed, p, approval::Error::StaleObservation)) {
        return 8;
    }
    p = policy();
    p.authorization.requirement.resource = "https://example.invalid/different";
    const auto changed = approved->checkCurrent(observed, p);
    return !changed && changed.error() ==
        approval::Failure{auth::Failure{x402::Error::ResourceMismatch}} ? 0 : 9;
}

}

int main(int argc, char** argv)
{
    if (argc != 2) {
        return 2;
    }
    const std::string_view name{argv[1]};
    if (name == "lifecycle") {
        return lifecycle();
    }
    if (name == "observations") {
        return observations();
    }
    if (name == "current") {
        return current();
    }
    return 2;
}
