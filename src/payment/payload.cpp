module;

#include <algorithm>
#include <expected>
#include <string>
#include <string_view>
#include <variant>

module onchain.payment.x402.payload;

import onchain.core;
import onchain.crypto;
import onchain.payment.x402;
import onchain.payment.x402.authorization;
import onchain.payment.x402.approval;
import onchain.payment.x402.verification;
import onchain.payment.x402.json;

namespace onchain::payment::x402::payload {

std::expected<void, Failure> validate(
    std::string_view input, const verification::VerifiedAuthorization& verified, const approval::Observation& current, const approval::Policy& policy)
{
    const auto approved = verified.approved();
    if (const auto checked = approved.checkCurrent(current, policy); !checked) {
        return std::unexpected{Failure{checked.error()}};
    }
    const auto prepared = approved.review().prepared();
    const auto requirement = prepared.requirement();
    const auto fields = prepared.fields();
    const auto signature = verified.signature();
    const auto compact = signature.bytes();
    core::Hash256::Bytes r{};
    core::Hash256::Bytes s{};
    std::ranges::copy_n(compact.begin(), r.size(), r.begin());
    std::ranges::copy_n(compact.begin() + 32, s.size(), s.begin());
    // Private temporary comparison representation, never returned or submitted.
    auto comparison = core::Hash256{r}.toHex();
    comparison += core::Hash256{s}.toHex().substr(2);
    comparison += signature.parity() == 0 ? "1b" : "1c";
    const auto result = json::validatePayload(input, {.requirement = {.chainId = requirement.chainId,
                                                          .asset = requirement.asset,
                                                          .recipient = requirement.recipient,
                                                          .maximumAmount = requirement.amount,
                                                          .maximumTimeoutSeconds = requirement.maxTimeoutSeconds,
                                                          .resource = requirement.resource,
                                                          .domainName = requirement.domainName,
                                                          .domainVersion = requirement.domainVersion},
                                                         .payer = fields.payer,
                                                         .nonce = fields.nonce,
                                                         .validAfter = fields.validAfter,
                                                         .validBefore = fields.validBefore,
                                                         .signature = comparison});
    if (!result) {
        return std::unexpected{Failure{result.error()}};
    }
    return {};
}

}
