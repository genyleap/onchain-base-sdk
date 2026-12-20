#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <string>
#include <string_view>
#include <variant>

import onchain.core;
import onchain.crypto;
import onchain.crypto.keccak;
import onchain.crypto.secp256k1;
import onchain.identity.siwe;
import onchain.identity.siwe.verification;

namespace {

namespace core = onchain::core;
namespace crypto = onchain::crypto;
namespace siwe = onchain::identity::siwe;
namespace verification = siwe::verification;
namespace time = std::chrono;

#include "support/siwe_fixture.hpp"

int run(std::string_view scenario)
{
    const crypto::EthashKeccak keccak{};
    const crypto::Secp256k1Recovery recovery{};
    auto expected = policy();
    const auto signature = crypto::Signature::fromCompact(fixtureBytes<64>(fixtureCompact), fixtureParity);
    if (!signature) {
        return 1;
    }
    using verification::VerifiedMessage;
    using verification::Failure;
    const auto verified = VerifiedMessage::verify(fixture, expected, *signature, keccak, recovery);
    if (!verified || verified->digest().toHex() != fixtureDigest ||
        verified->message().account != expected.account || verified->message().text != fixture) {
        return 2;
    }
    if (scenario == "valid") {
        const auto address = fixtureLowerAddress.substr(2);
        const auto checksum = keccak.digest(std::as_bytes(std::span{address}));
        const auto key = recovery.recover(verified->digest(), *signature);
        if (!checksum || checksum->toHex() != fixtureChecksum || !key ||
            key->bytes() != fixtureBytes<65>(fixturePublicKey)) {
            return 6;
        }
        const auto bytes = key->bytes();
        const auto publicHash = keccak.digest(std::as_bytes(std::span{bytes}.subspan(1)));
        return publicHash && publicHash->toHex() == fixturePublicHash ? 0 : 7;
    }
    if (scenario == "mutation") {
        const auto other = crypto::Signature::fromCompact(fixtureBytes<64>(fixtureCompact), 0);
        if (!other) {
            return 3;
        }
        const auto parity = VerifiedMessage::verify(fixture, expected, *other, keccak, recovery);
        const auto spelling = VerifiedMessage::verify(
            changed(fixtureAddress, fixtureLowerAddress), expected, *signature, keccak, recovery);
        const auto scheme = VerifiedMessage::verify(
            "https://" + std::string{fixture}, expected, *signature, keccak, recovery);
        expected.nonce = "Fixture124";
        const auto nonce = VerifiedMessage::verify(
            changed("Fixture123", expected.nonce), expected, *signature, keccak, recovery);
        return !parity && parity.error() == Failure{verification::Error::AccountMismatch} && !spelling &&
                       spelling.error() == Failure{verification::Error::ChecksumMismatch} && !scheme &&
                       scheme.error() == Failure{verification::Error::AccountMismatch} && !nonce &&
                       nonce.error() == Failure{verification::Error::AccountMismatch}
                   ? 0
                   : 4;
    }
    return 5;
}

}

int main(int argc, char** argv)
{
    return argc == 2 ? run(argv[1]) : 1;
}
