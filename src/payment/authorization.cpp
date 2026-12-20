module;

#include <array>
#include <cstdint>
#include <expected>
#include <string>
#include <string_view>
#include <utility>
#include <variant>

module onchain.payment.x402.authorization;

import onchain.core;
import onchain.payment.x402;

namespace onchain::payment::x402::authorization {

namespace {

using core::Address;
using core::Hash256;
using core::UInt256;

constexpr Address zeroAddress{Address::Bytes{}};
constexpr Hash256 zeroNonce{Hash256::Bytes{}};

auto revalidate(
    const Requirement& requirement, const x402::Policy& policy) -> std::expected<Requirement, x402::Error>
{
    // Delegate all requirement constraints to the canonical validator.
    const auto asset = requirement.asset.toHex();
    const auto recipient = requirement.recipient.toHex();
    const auto amount = requirement.amount.toDecimal();
    const std::string_view network = requirement.chainId == *UInt256::fromDecimal("8453")    ? "eip155:8453"
                                     : requirement.chainId == *UInt256::fromDecimal("84532") ? "eip155:84532"
                                                                                             : "";
    return x402::validate({.version = 2,
                              .resource = requirement.resource,
                              .scheme = "exact",
                              .network = network,
                              .amount = amount,
                              .asset = asset,
                              .payTo = recipient,
                              .maxTimeoutSeconds = requirement.maxTimeoutSeconds,
                              .assetTransferMethod = "eip3009",
                              .paymentFlow = "authorization",
                              .domainName = requirement.domainName,
                              .domainVersion = requirement.domainVersion},
        policy);
}

}

PreparedAuthorization::PreparedAuthorization(Requirement requirement, Fields fields) noexcept
    : m_requirement(std::move(requirement)), m_fields(fields)
{
}

auto PreparedAuthorization::capture(const Requirement& requirement, const Fields& fields,
    const Policy& policy) -> std::expected<PreparedAuthorization, Failure>
{
    if (policy.expectedPayer == zeroAddress || policy.nowUnixSeconds == 0 ||
        policy.maximumBackdateSeconds == 0) {
        return std::unexpected{Failure{Error::InvalidPolicy}};
    }
    auto checked = revalidate(requirement, policy.requirement);
    if (!checked) {
        return std::unexpected{Failure{checked.error()}};
    }
    if (fields.payer != policy.expectedPayer) {
        return std::unexpected{Failure{Error::PayerMismatch}};
    }
    if (fields.nonce == zeroNonce) {
        return std::unexpected{Failure{Error::InvalidNonce}};
    }
    const auto now = policy.nowUnixSeconds;
    if (fields.validAfter >= now || fields.validBefore <= now) {
        return std::unexpected{Failure{Error::InvalidWindow}};
    }
    if (now - fields.validAfter > policy.maximumBackdateSeconds) {
        return std::unexpected{Failure{Error::BackdateExceedsLimit}};
    }
    if (fields.validBefore - now > checked->maxTimeoutSeconds) {
        return std::unexpected{Failure{Error::TimeoutExceedsLimit}};
    }
    return PreparedAuthorization{std::move(*checked), fields};
}

auto PreparedAuthorization::requirement() const -> Requirement
{
    return m_requirement;
}

Fields PreparedAuthorization::fields() const noexcept
{
    return m_fields;
}

}
