module;

#include <expected>
#include <string_view>
#include <variant>

export module onchain.payment.x402.payload;

import onchain.payment.x402.approval;
import onchain.payment.x402.verification;
import onchain.payment.x402.json;

export namespace onchain::payment::x402::payload {

/** @brief Preserve current approval and passive wire validation failures. */
using Failure = std::variant<approval::Failure, json::PayloadFailure>;

/** @brief Match supplied JSON to the exact previously verified authorization.
 * @note Rechecks current caller-attested evidence and policy before parsing.
 * The original verified record owns the expected values; callers cannot
 * substitute independent signature text or requirement ceilings. Inputs are
 * borrowed synchronously, no retained views. May allocate and throw.
 * No new cryptographic proof, signing, serialization of a payment payload,
 * network access, replay protection or settlement. Caller authenticates
 * observations and clock, and serializes access to borrowed inputs.
 */
[[nodiscard]] auto validate(std::string_view input,
                            const verification::VerifiedAuthorization& verified,
                            const approval::Observation& current,
                            const approval::Policy& policy)
    -> std::expected<void, Failure>;

}
