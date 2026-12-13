#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

import onchain.core;
import onchain.crypto;
import onchain.identity.siwe;
import onchain.identity.siwe.verification;

namespace {

namespace core = onchain::core;

namespace crypto = onchain::crypto;

namespace siwe = onchain::identity::siwe;

namespace verification = siwe::verification;

namespace time = std::chrono;

#include "support/siwe_fixture.hpp"

class Keccak final : public crypto::KeccakProvider {
public:
    auto digest(std::span<const std::byte> bytes) const
        -> std::expected<core::Hash256, crypto::Error> override
    {
        inputs.emplace_back(bytes.begin(), bytes.end());
        if (inputs.size() == failAt || inputs.size() > 3) {
            return std::unexpected{crypto::Error::ProviderFailure};
        }
        if (inputs.size() == 1) {
            return *core::Hash256::fromHex(fixtureChecksum);
        }
        if (inputs.size() == 2) {
            return *core::Hash256::fromHex(fixtureDigest);
        }
        if (wrongAccount) {
            return core::Hash256{core::Hash256::Bytes{}};
        }
        return *core::Hash256::fromHex(fixturePublicHash);
    }

    mutable std::vector<std::vector<std::byte>> inputs;
    std::size_t failAt{};
    bool wrongAccount{};
};

class Recovery final : public crypto::RecoveryProvider {
public:
    auto recover(const core::Hash256& digest, const crypto::Signature& signature) const
        -> std::expected<crypto::PublicKey, crypto::Error> override
    {
        ++calls;
        if (fail || digest != *core::Hash256::fromHex(fixtureDigest) ||
            signature.bytes() != fixtureBytes<64>(fixtureCompact) ||
            signature.parity() != fixtureParity) {
            return std::unexpected{crypto::Error::InvalidSignature};
        }
        return crypto::PublicKey::fromUncompressed(fixtureBytes<65>(fixturePublicKey));
    }

    mutable std::size_t calls{};
    bool fail{};
};

bool equals(std::span<const std::byte> bytes, std::string_view text)
{
    return std::ranges::equal(bytes, std::as_bytes(std::span{text}));
}

int run(std::string_view scenario)
{
    const auto signature =
        crypto::Signature::fromCompact(fixtureBytes<64>(fixtureCompact), fixtureParity);
    if (!signature) {
        return 1;
    }
    auto expected = policy();
    Keccak keccak{};
    Recovery recovery{};
    using verification::Failure;
    using verification::VerifiedMessage;
    if (scenario == "extended-bytes") {
        const auto input =
            changed("\n\n\nURI", "\n\nAccept terms\n\nURI") + "\nRequest ID: request-1";
        siwe::ExtendedPolicy extended{expected, "Accept terms", {}, "request-1"};
        const auto result =
            VerifiedMessage::verifyExtended(input, extended, *signature, keccak, recovery);
        if (!result || result->message().text != input || keccak.inputs.size() != 3 ||
            recovery.calls != 1 ||
            !equals(
                keccak.inputs[1],
                "\x19"
                "Ethereum Signed Message:\n" +
                    std::to_string(input.size()) + input)) {
            return 11;
        }
        extended.requestId = "wrong";
        Keccak unused;
        Recovery untouched;
        const auto rejected =
            VerifiedMessage::verifyExtended(input, extended, *signature, unused, untouched);
        return !rejected && unused.inputs.empty() && untouched.calls == 0 ? 0 : 12;
    }
    if (scenario == "bytes") {
        auto input = std::string{fixture};
        const auto result = VerifiedMessage::verify(input, expected, *signature, keccak, recovery);
        input.clear();
        if (!result || result->message().text != fixture ||
            result->message().account != expected.account ||
            result->digest().toHex() != fixtureDigest || keccak.inputs.size() != 3 ||
            recovery.calls != 1) {
            return 2;
        }
        const auto key = fixtureBytes<65>(fixturePublicKey);
        return equals(keccak.inputs[0], fixtureLowerAddress.substr(2)) &&
                       equals(
                           keccak.inputs[1],
                           "\x19"
                           "Ethereum Signed Message:\n259" +
                               std::string{fixture}) &&
                       std::ranges::equal(
                           keccak.inputs[2], std::as_bytes(std::span{key}.subspan(1)))
                   ? 0
                   : 3;
    }
    if (scenario == "policy") {
        expected.now += time::minutes{5};
        const auto stale = VerifiedMessage::verify(fixture, expected, *signature, keccak, recovery);
        if (stale || stale.error() != Failure{siwe::Error::OutsideWindow}) {
            return 4;
        }
        expected = policy();
        expected.nonce = "OtherNonce";
        const auto nonce = VerifiedMessage::verify(fixture, expected, *signature, keccak, recovery);
        return !nonce && nonce.error() == Failure{siwe::Error::NonceMismatch} &&
                       keccak.inputs.empty() && recovery.calls == 0
                   ? 0
                   : 5;
    }
    if (scenario == "checksum") {
        const auto wrong = VerifiedMessage::verify(
            changed(fixtureAddress, fixtureLowerAddress), expected, *signature, keccak, recovery);
        return !wrong && wrong.error() == Failure{verification::Error::ChecksumMismatch} &&
                       keccak.inputs.size() == 1 && recovery.calls == 0
                   ? 0
                   : 6;
    }
    if (scenario == "providers") {
        for (std::size_t failAt{1}; failAt <= 3; ++failAt) {
            Keccak failing{};
            Recovery recovered{};
            failing.failAt = failAt;
            const auto result =
                VerifiedMessage::verify(fixture, expected, *signature, failing, recovered);
            if (result || result.error() != Failure{crypto::Error::ProviderFailure} ||
                failing.inputs.size() != failAt || recovered.calls != (failAt == 3 ? 1u : 0u)) {
                return 7;
            }
        }
        recovery.fail = true;
        const auto failed =
            VerifiedMessage::verify(fixture, expected, *signature, keccak, recovery);
        if (failed || failed.error() != Failure{crypto::Error::InvalidSignature} ||
            keccak.inputs.size() != 2) {
            return 8;
        }
        Keccak other{};
        other.wrongAccount = true;
        recovery.fail = false;
        const auto mismatch =
            VerifiedMessage::verify(fixture, expected, *signature, other, recovery);
        return !mismatch && mismatch.error() == Failure{verification::Error::AccountMismatch} ? 0
                                                                                              : 9;
    }
    return 10;
}

}

int main(int argc, char** argv)
{
    return argc == 2 ? run(argv[1]) : 1;
}
