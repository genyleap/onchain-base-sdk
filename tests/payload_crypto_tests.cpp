#include <array>
#include <cstdint>
#include <expected>
#include <string>
#include <string_view>
#include <variant>

import onchain.core;
import onchain.crypto;
import onchain.crypto.keccak;
import onchain.crypto.secp256k1;
import onchain.payment.x402;
import onchain.payment.x402.authorization;
import onchain.payment.x402.digest;
import onchain.payment.x402.approval;
import onchain.payment.x402.verification;
import onchain.payment.x402.json;
import onchain.payment.x402.payload;

namespace {

namespace core = onchain::core;
namespace crypto = onchain::crypto;
namespace x402 = onchain::payment::x402;
namespace auth = x402::authorization;
namespace approval = x402::approval;
namespace verification = x402::verification;
namespace payload = x402::payload;
namespace wire = x402::json;

#include "support/x402_crypto_fixture.hpp"

// Fixed expired, fictional fixture; only a passive comparison is performed.
constexpr std::string_view fixture{
    R"({"x402Version":2,"resource":{"url":"https://example.invalid/test"},"accepted":{"scheme":"exact","network":"eip155:84532","amount":"10000","asset":"0x0000000000000000000000000000000000000011","payTo":"0x0000000000000000000000000000000000000022","maxTimeoutSeconds":60,"extra":{"name":"Fixture Token","version":"1"}},"payload":{"signature":"0xd6e25b5a43767b3a10e35174857d1e148df2eba402bc580ba14702c61fbeea5509a08b2ed31f9585f8269b09e01d934168756ec66bb8aab4f5b6704e452243a91b","authorization":{"from":"0xc681fe3625bd62461e1140977ef9e0030920af1a","to":"0x0000000000000000000000000000000000000022","value":"10000","validAfter":"970","validBefore":"1060","nonce":"0x0000000000000000000000000000000000000000000000000000000000000001"}}})"};

int run(std::string_view scenario)
{
    const crypto::EthashKeccak keccak{};
    const crypto::Secp256k1Recovery recovery{};
    const auto constraints = policy();
    const auto observed = observation(constraints);
    const auto review =
        reviewed(constraints, observed, keccak, constraints.authorization.requirement.maximumAmount);
    if (!review || review->hashes().value.toHex() !=
                       "0x93be9b89d1de8b320e64cb9a40318991f0f6c18daf139586820f739305e6ab4d") {
        return 1;
    }
    const auto approved =
        approval::ApprovedAuthorization::approve(*review, observed, constraints, approval::Decision::Approve);
    const auto signature = crypto::Signature::fromCompact(compact, 0);
    if (!approved || !signature) {
        return 2;
    }
    const auto verified = verification::VerifiedAuthorization::verify(
        *approved, observed, constraints, *signature, keccak, recovery);
    if (!verified || !payload::validate(fixture, *verified, observed, constraints)) {
        return 3;
    }
    if (scenario == "matching") {
        auto changed = std::string{fixture};
        const auto pos = changed.find("a91b");
        if (pos == std::string::npos) {
            return 4;
        }
        changed.replace(pos, 4, "a91c");
        const auto rejected = payload::validate(changed, *verified, observed, constraints);
        return !rejected && rejected.error() ==
                                payload::Failure{wire::PayloadFailure{wire::PayloadError::SignatureMismatch}}
                   ? 0
                   : 5;
    }
    if (scenario == "current") {
        auto changed = observed;
        changed.nonceState = approval::NonceState::Used;
        const auto consumed = payload::validate(fixture, *verified, changed, constraints);
        if (consumed ||
            consumed.error() != payload::Failure{approval::Failure{approval::Error::ObservationChanged}}) {
            return 6;
        }
        auto p = constraints;
        p.authorization.nowUnixSeconds = 1009;
        const auto stale = payload::validate(fixture, *verified, observed, p);
        return !stale &&
                       stale.error() == payload::Failure{approval::Failure{approval::Error::StaleObservation}}
                   ? 0
                   : 7;
    }
    return 8;
}

}

int main(int argc, char** argv)
{
    return argc == 2 ? run(argv[1]) : 2;
}
