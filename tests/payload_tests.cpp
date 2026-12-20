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
import onchain.payment.x402.verification;
import onchain.payment.x402.payload;
import onchain.payment.x402.json;

namespace {

namespace core = onchain::core;
namespace crypto = onchain::crypto;
namespace x402 = onchain::payment::x402;
namespace auth = x402::authorization;
namespace approval = x402::approval;
namespace verification = x402::verification;
namespace payload = x402::payload;
namespace wire = x402::json;

auto hash(std::uint8_t value) -> core::Hash256
{
    core::Hash256::Bytes bytes{};
    bytes.fill(value);
    return core::Hash256{bytes};
}

// Synthetic provider for testing the approval contract only.
class Provider final : public crypto::KeccakProvider {
public:
    auto digest(std::span<const std::byte>) const -> std::expected<core::Hash256, crypto::Error> override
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
    return {
        .authorization = {.requirement = {.chainId = *core::UInt256::fromDecimal("84532"),
                              .asset = *core::Address::fromHex("0x0000000000000000000000000000000000000011"),
                              .recipient =
                                  *core::Address::fromHex("0x0000000000000000000000000000000000000022"),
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
    return auth::PreparedAuthorization::capture({.chainId = r.chainId,
                                                    .asset = r.asset,
                                                    .recipient = r.recipient,
                                                    .amount = r.maximumAmount,
                                                    .maxTimeoutSeconds = r.maximumTimeoutSeconds,
                                                    .resource = std::string{r.resource},
                                                    .domainName = std::string{r.domainName},
                                                    .domainVersion = std::string{r.domainVersion}},
        {.payer = p.expectedPayer, .nonce = hash(1), .validAfter = 980, .validBefore = 1060}, p);
}

auto observation() -> approval::Observation
{
    const auto p = policy().authorization;
    return {.chainId = p.requirement.chainId,
        .blockNumber = 42,
        .blockHash = hash(2),
        .blockUnixSeconds = 998,
        .asset = p.requirement.asset,
        .payer = p.expectedPayer,
        .nonce = hash(1),
        .domainSeparator = hash(7),
        .nonceState = approval::NonceState::Unused};
}

class VerificationHash final : public crypto::KeccakProvider {
public:
    auto digest(std::span<const std::byte> bytes) const -> std::expected<core::Hash256, crypto::Error> override
    {
        ++calls;
        if (calls == failAt) {
            return std::unexpected{crypto::Error::ProviderFailure};
        }
        if (bytes.size() == 64) {
            core::Hash256::Bytes addressHash{};
            addressHash.back() = wrongPayer ? 0x34 : 0x33;
            return core::Hash256{addressHash};
        }
        return hash(wrongDigest ? 8 : 7);
    }

    mutable std::size_t calls{};
    std::size_t failAt{};
    bool wrongPayer{};
    bool wrongDigest{};
};

class Recovery final : public crypto::RecoveryProvider {
public:
    auto recover(const core::Hash256& value,
        const crypto::Signature& signature) const -> std::expected<crypto::PublicKey, crypto::Error> override
    {
        ++calls;
        if (fail || value != hash(7) || signature.parity() != 1 || signature.bytes()[31] != 1 ||
            signature.bytes()[63] != 2) {
            return std::unexpected{crypto::Error::InvalidSignature};
        }
        // Test double only; not a curve-validated key.
        crypto::PublicKey::Bytes key{};
        key.front() = 4;
        return crypto::PublicKey::fromUncompressed(key);
    }

    mutable std::size_t calls{};
    bool fail{};
};

std::string fixture()
{
    return R"({"x402Version":2,"resource":{"url":"https://example.invalid/fixture"},"accepted":{"scheme":"exact","network":"eip155:84532","amount":"100","asset":"0x0000000000000000000000000000000000000011","payTo":"0x0000000000000000000000000000000000000022","maxTimeoutSeconds":60,"extra":{"name":"Fixture","version":"1"}},"payload":{"signature":"0x000000000000000000000000000000000000000000000000000000000000000100000000000000000000000000000000000000000000000000000000000000021c","authorization":{"from":"0x0000000000000000000000000000000000000033","to":"0x0000000000000000000000000000000000000022","value":"100","validAfter":"980","validBefore":"1060","nonce":"0x0101010101010101010101010101010101010101010101010101010101010101"}}})";
}

int run(std::string_view scenario)
{
    const auto input = prepared();
    const auto constraints = policy();
    const auto observed = observation();
    const Provider provider;
    if (!input) {
        return 1;
    }
    const auto review = approval::Review::capture(*input, observed, constraints, provider);
    if (!review) {
        return 2;
    }
    const auto approved =
        approval::ApprovedAuthorization::approve(*review, observed, constraints, approval::Decision::Approve);
    crypto::Signature::Bytes compact{};
    compact[31] = 1;
    compact[63] = 2;
    const auto signature = crypto::Signature::fromCompact(compact, 1);
    if (!approved || !signature) {
        return 3;
    }
    const VerificationHash keccak;
    const Recovery recovery;
    const auto verified = verification::VerifiedAuthorization::verify(
        *approved, observed, constraints, *signature, keccak, recovery);
    if (!verified) {
        return 4;
    }
    const auto json = fixture();
    if (!payload::validate(json, *verified, observed, constraints)) {
        return 5;
    }
    if (scenario == "matching") {
        auto changed = json;
        const auto pos = changed.find("021c");
        if (pos == std::string::npos) {
            return 6;
        }
        changed.replace(pos, 4, "021b");
        const auto mismatch = payload::validate(changed, *verified, observed, constraints);
        if (mismatch || mismatch.error() !=
                            payload::Failure{wire::PayloadFailure{wire::PayloadError::SignatureMismatch}}) {
            return 7;
        }
        changed = json;
        const auto amount = changed.find(R"("amount":"100")");
        if (amount == std::string::npos) {
            return 8;
        }
        changed.replace(amount, std::string_view{R"("amount":"100")"}.size(), R"("amount":"99")");
        const auto different = payload::validate(changed, *verified, observed, constraints);
        return !different && different.error() == payload::Failure{wire::PayloadFailure{
                                                      wire::PayloadError::RequirementMismatch}}
                   ? 0
                   : 9;
    }
    if (scenario == "current") {
        auto changed = observed;
        ++changed.blockNumber;
        const auto rejected = payload::validate(json, *verified, changed, constraints);
        if (rejected ||
            rejected.error() != payload::Failure{approval::Failure{approval::Error::ObservationChanged}}) {
            return 10;
        }
        auto p = constraints;
        p.authorization.nowUnixSeconds = 1009;
        const auto stale = payload::validate(json, *verified, observed, p);
        if (stale || stale.error() != payload::Failure{approval::Failure{approval::Error::StaleObservation}}) {
            return 11;
        }
        p = constraints;
        p.authorization.requirement.maximumAmount = *core::UInt256::fromDecimal("101");
        const auto relaxed = payload::validate(json, *verified, observed, p);
        return !relaxed &&
                       relaxed.error() == payload::Failure{approval::Failure{approval::Error::PolicyChanged}}
                   ? 0
                   : 12;
    }
    return 13;
}

}

int main(int argc, char** argv)
{
    return argc == 2 ? run(argv[1]) : 2;
}
